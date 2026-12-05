# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only
"""Check that local discovery, the MCP profile and the private application API stay independent."""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request


def verify(service, code_mode):
    with tempfile.TemporaryDirectory(prefix="cymodelhub-mcp-") as scratch:
        root = Path(scratch)
        home, data = root / "home", root / "data"
        home.mkdir()
        environment = dict(os.environ, USERPROFILE=str(home), HOME=str(home), CYMODELHUB_DATA=str(data),
                           HF_HUB_CACHE=str(home / "hf"), OLLAMA_MODELS=str(home / "ollama"), HF_TOKEN="")
        process = subprocess.Popen([service, "--data", str(data), "--port", "0"], env=environment,
                                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            until = time.monotonic() + 12
            while time.monotonic() < until and process.poll() is None:
                try:
                    descriptor = json.loads((data / "service.json").read_bytes())
                    if descriptor["port"]:
                        break
                except FileNotFoundError:
                    pass
                time.sleep(0.1)
            else:
                raise RuntimeError("CyModelHub test service did not start")
            base = f"http://127.0.0.1:{descriptor['port']}"
            owner = {"Authorization": "Bearer " + descriptor["token"]}
            protocol = "2025-11-25"
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

            def send(path, body=None, headers=None, method=None):
                args = {"Accept": "application/json, text/event-stream", **(headers or {})}
                data = None
                if body is not None:
                    args["Content-Type"] = "application/json"
                    data = json.dumps(body).encode()
                request = urllib.request.Request(base + path, data, args, method=method)
                try:
                    with opener.open(request, timeout=5) as response:
                        payload = response.read()
                        return response.status, json.loads(payload) if payload else {}, response.headers
                except urllib.error.HTTPError as error:
                    return error.code, {}, error.headers

            def invoke(name, arguments, headers=owner, path="/v1"):
                return send(path, {"method": "invoke", "name": name, "arguments": arguments}, headers)

            initial = {"jsonrpc": "2.0", "id": 1, "method": "initialize",
                       "params": {"protocolVersion": protocol, "capabilities": {},
                                  "clientInfo": {"name": "access fixture", "version": "1"}}}

            for profile, requires_token, read_only in (
                ("token_only", True, False), ("local_controlled", False, True),
                ("free", False, False), ("protected", True, True),
            ):
                assert invoke("mcp_access_set", {"profile": profile})[0] == 200
                status, public, _ = send("/.well-known/cymcp")
                assert status == 200 and set(public) == {"protocol", "path", "name", "version", "requiresToken"}
                assert public["name"] == "CyModelHub" and public["requiresToken"] == requires_token
                assert send("/.well-known/cymcp", headers={"Origin": "https://example.invalid"})[0] == 403
                assert invoke("mcp_access_set", {"profile": "free"}, {})[0] == 401
                assert invoke("mcp_access_set", {"profile": "free"}, owner, "/mcp")[0] == 400
                status, _, _ = send("/mcp", initial)
                assert status == (401 if requires_token else 200)
                credentials = owner if requires_token else {}
                status, hello, response = send("/mcp", initial, credentials)
                assert status == 200 and hello["result"]["serverInfo"]["name"] == "CyModelHub"
                session = {**credentials, "Mcp-Session-Id": response["Mcp-Session-Id"],
                           "MCP-Protocol-Version": protocol}
                send("/mcp", {"jsonrpc": "2.0", "method": "notifications/initialized"}, session)
                _, available, _ = send("/mcp", {"jsonrpc": "2.0", "id": 2, "method": "tools/list"}, session)
                names = {tool["name"] for tool in available["result"]["tools"]}
                assert "cy_tools_call" in names and len(names) == (6 if code_mode else 5)
                call = {"jsonrpc": "2.0", "id": 3, "method": "tools/call",
                        "params": {"name": "cy_tools_call", "arguments": {"name": "scan.start", "arguments": {}}}}
                _, scanned, _ = send("/mcp", call, session)
                denied = "error" in scanned or scanned["result"].get("isError", False)
                assert denied == read_only, profile
                send("/mcp", headers=session, method="DELETE")
            assert invoke("mcp_access_set", {"enabled": False})[0] == 200
            assert send("/mcp", initial, owner)[0] == 404 and send("/.well-known/cymcp")[0] == 404
            assert invoke("hub_status", {})[0] == 200
            assert invoke("mcp_access_set", {"enabled": True})[0] == 200
            assert send("/.well-known/cymcp")[0] == 200
            assert json.loads((data / "mcp-access.json").read_bytes())["profile"] == "protected"
        finally:
            if process.poll() is None:
                process.terminate()
                process.wait(8)


if __name__ == "__main__":
    verify(sys.argv[1], sys.argv[2] == "ON")
