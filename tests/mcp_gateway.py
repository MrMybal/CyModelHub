# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the installed HTTP/stdio gateways in both runtime modes, using isolated data."""
import json
import os
from pathlib import Path
import queue
import subprocess
import sys
import tempfile
import threading
import time
import urllib.request

MARKER = "private-gateway-fixture-7462"


def verify(service, relay, code_mode, insight):
    with tempfile.TemporaryDirectory(prefix="cymodelhub-gateway-") as scratch:
        root = Path(scratch)
        home, data = root / "home", root / "data"
        home.mkdir()
        data.mkdir()
        (data / "guide.md").write_text(MARKER + " agent guide", encoding="utf-8")
        (data / "mcp-gateway.json").write_text(json.dumps({
            "codeMode": code_mode, "documentation": {"enabled": True, "entries": [
                {"id": "ai", "title": MARKER, "uri": "cymodelhub://documentation/ai", "kind": "ai",
                 "format": "markdown", "resourcePath": "guide.md"},
                {"id": "manual", "title": "Manual", "uri": "https://example.invalid/" + MARKER,
                 "format": "cydoc"}]}}), encoding="utf-8")
        env = dict(os.environ, USERPROFILE=str(home), HOME=str(home), CYMODELHUB_DATA=str(data),
                   HF_HUB_CACHE=str(home / "hf"), OLLAMA_MODELS=str(home / "ollama"), HF_TOKEN="",
                   CYMODELHUB_SERVICE_TRACE_FILE=str(root / "service.cytrace"))
        log = open(root / "service.log", "wb")
        process = subprocess.Popen([service, "--data", str(data), "--port", "0", "--no-scan"],
                                   env=env, stdout=subprocess.DEVNULL, stderr=log)
        stdio = None
        try:
            until = time.monotonic() + 20
            while time.monotonic() < until and process.poll() is None:
                try:
                    descriptor = json.loads((data / "service.json").read_bytes())
                    if descriptor["port"]:
                        break
                except (FileNotFoundError, ValueError):
                    pass
                time.sleep(0.05)
            else:
                raise RuntimeError("Gateway fixture failed to start")
            owner = {"Authorization": "Bearer " + descriptor["token"]}
            session = {}
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
            serial = 0

            def post(path, value):
                req = urllib.request.Request("http://127.0.0.1:" + str(descriptor["port"]) + path,
                    json.dumps(value).encode(), {**owner, **session, "Content-Type": "application/json",
                                                "Accept": "application/json, text/event-stream"})
                with opener.open(req, timeout=15) as response:
                    if response.headers.get("Mcp-Session-Id"):
                        session["Mcp-Session-Id"] = response.headers["Mcp-Session-Id"]
                        session["MCP-Protocol-Version"] = "2025-11-25"
                    body = response.read()
                    return json.loads(body) if body else {}

            def http(method, params):
                nonlocal serial
                serial += 1
                return post("/mcp", {"jsonrpc": "2.0", "id": serial, "method": method, "params": params})

            hello = {"protocolVersion": "2025-11-25", "capabilities": {},
                     "clientInfo": {"name": "gateway fixture", "version": "1"}}
            http("initialize", hello)
            post("/mcp", {"jsonrpc": "2.0", "method": "notifications/initialized"})
            for index in range(3):
                location = root / ("models-" + str(index))
                location.mkdir()
                post("/v1", {"method": "invoke", "name": "roots_add", "arguments": {"path": str(location)}})
            relay_env = dict(env, CYMODELHUB_MCP_TRACE_FILE=str(root / "relay.cytrace"))
            stdio = subprocess.Popen([relay, "--data", str(data)], env=relay_env, stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
            messages = queue.Queue()

            def read_lines():
                for line in stdio.stdout:
                    messages.put(json.loads(line))
            threading.Thread(target=read_lines, daemon=True).start()

            def pipe(method, params):
                nonlocal serial
                serial += 1
                stdio.stdin.write((json.dumps({"jsonrpc": "2.0", "id": serial, "method": method,
                                               "params": params}) + "\n").encode())
                stdio.stdin.flush()
                while True:
                    value = messages.get(timeout=20)
                    if value.get("id") == serial:
                        return value

            pipe("initialize", hello)
            for rpc in (http, pipe):
                def tool(name, args):
                    value = rpc("tools/call", {"name": name, "arguments": args})
                    assert "error" not in value, value
                    result = value["result"]
                    assert not result.get("isError"), result
                    return result.get("structuredContent", json.loads(result["content"][0]["text"]))

                bootstrap = rpc("tools/list", {})["result"]["tools"]
                assert len(bootstrap) == (6 if code_mode else 5)
                assert MARKER not in json.dumps(bootstrap)
                groups = tool("cy_tools_search", {"view": "categories"})
                assert sum(group["functions"] for group in groups["categories"]) == groups["total_functions"]
                assert any(group["name"] == "models" for group in groups["categories"])
                found = tool("cy_tools_search", {"category": "models", "query": "list"})
                assert any(item["name"] == "models.list" for item in found["tools"])
                schema = tool("cy_tools_describe", {"name": "models.list"})
                assert schema["inputSchema"]["type"] == "object"
                assert tool("cy_tools_call", {"name": "hub.status"})["name"] == "CyModelHub"
                query = {"text": '"id":', "limit": 1, "context_lines": 1}
                page = tool("cy_tools_call", {"name": "roots.list", "grep": query})
                uri = page["resource"]["uri"]
                lines = list(page["matches"])
                while "nextCursor" in page:
                    page = tool("cy_resources_grep", {**query, "uri": uri, "cursor": page["nextCursor"]})
                    lines.extend(page["matches"])
                assert len(lines) >= 2 and len({line["line"] for line in lines}) == len(lines)
                docs = tool("cy_tools_search", {"view": "documentation"})["documentation"]
                assert {item["id"]: item["readable"] for item in docs} == {"ai": True, "manual": False}
                assert MARKER in json.dumps(tool("cy_resources_read", {"uri": "cymodelhub://documentation/ai"}))
                assert MARKER in json.dumps(rpc("resources/read", {"uri": "cymodelhub://documentation/ai"}))
                if code_mode:
                    code = "const marker='" + MARKER + "'; const s=await tools.call('hub.status'); const r=await tools.call('roots.list'); return {name:s.name,roots:r.roots.length};"
                    result = tool("cy_tools_execute", {"code": code})
                    assert result["calls"] == 2 and result["result"]["name"] == "CyModelHub"
                    post("/v1", {"method": "invoke", "name": "mcp_access_set", "arguments": {"profile": "protected"}})
                    denied = tool("cy_tools_execute", {"code": "try { await tools.call('scan.start'); } catch(e) { return e.code; }"})
                    assert denied["result"] == "AccessDenied"
                    post("/v1", {"method": "invoke", "name": "mcp_access_set", "arguments": {"profile": "token_only"}})
            stdio.stdin.close()
            assert stdio.wait(timeout=15) == 0
            post("/v1", {"method": "invoke", "name": "hub_shutdown", "arguments": {}})
            assert process.wait(timeout=15) == 0
            if insight:
                for capture in ("service.cytrace", "relay.cytrace"):
                    trace = (root / capture).read_bytes()
                    assert len(trace) > 100 and b"CyModelHub/" in trace
                    assert MARKER.encode() not in trace and descriptor["token"].encode() not in trace
        finally:
            if stdio is not None and stdio.poll() is None:
                stdio.kill()
                stdio.wait(timeout=10)
            if process.poll() is None:
                process.kill()
                process.wait(timeout=10)
            log.close()


if __name__ == "__main__":
    service, relay, compiled, insight = sys.argv[1:]
    for mode in ([False, True] if compiled == "ON" else [False]):
        verify(service, relay, mode, insight == "ON")
    print("MCP gateway HTTP/stdio: all checks passed")
