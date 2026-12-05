<!-- SPDX-License-Identifier: GPL-3.0-only -->
# MCP integration

CyModelHub uses CyMCPSDK 0.8.0, pinned to `721df76c33e49d7d7b05bb55dc388e2b2207184b`
(the 0.8.0 release plus its upstream HTTP parallel-load fix). The old 0.7.2 patch is
no longer required. The MIT client remains self-contained and does not link the SDK.

## Connection and migration

Use the native MCP connection supported by your agent: launch `CyModelHubMcp`
over stdio, or use the service's `/mcp` endpoint with the access profile's credentials.
`CyModelHubMcp --config` prints the actual HTTP configuration; keep it private if
it contains a token. The relay uses `CyModelHub::Client` for every catalogue call.
The CyModelHub CLI remains a scripting client; it is not an AI CLI adapter.
No provider, dynamic-tools adapter or fallback to an unsupported CLI route is added.

```json
{"mcpServers":{"cymodelhub":{"command":"/path/to/CyModelHubMcp","args":["--data","/path/to/data"]}}}
```

HTTP and stdio now list five gateway tools, instead of eagerly publishing every
operation schema: `cy_tools_search`, `cy_tools_describe`, `cy_tools_call`,
`cy_resources_read`, `cy_resources_grep`. Code Mode optionally adds `cy_tools_execute`.
MCP names use a dot at the first underscore: `models_list` → `models.list`,
`install_start` → `install.start`, `models_link_remove` → `models.link_remove`.
Service operations, schemas, descriptions, idempotency and CLI/C++ names remain unchanged.
The authenticated application-only operations `mcp_access_get`, `mcp_access_set`
and `hub_shutdown` remain unavailable to assistants.

## Discovery and native result grep

Call these gateway tools with the following argument objects:

```json
{"view":"categories"}
{"category":"models","query":"installed"}
{"name":"models.list"}
{"name":"models.list","arguments":{"limit":100},"grep":{"text":"ready","ignore_case":true,"limit":2,"context_lines":1}}
```

The first two use `cy_tools_search`; the third uses `cy_tools_describe`; the last
uses `cy_tools_call`. Categories report function counts and totals for the filtered
catalogue. Descriptions remain searchable in full; summaries omit schemas. Follow
`nextCursor` with the original search options for pages of 20 tools/categories.

Grep is literal, implemented in the SDK without an external executable. It runs the
operation once, retaining the full result privately and returning only matching lines.
Strings are searched as text; other results use indented JSON. ASCII case folding,
1–100 matches and 0–5 context lines are supported. Continue using `cy_resources_grep`:

```json
{"uri":"RETURNED_RESOURCE_URI","text":"ready","ignore_case":true,"limit":2,"context_lines":1,"cursor":"RETURNED_NEXT_CURSOR"}
```

Copy every grep option unchanged. A final empty page is possible. Handles belong to
the transport principal and expire after five minutes; cursors expire after 60 seconds.
Storage is in memory, bounded to 64 MiB/128 results, with 32 KiB chunks. Use
`cy_resources_read` for manifests/chunks. `ResultFilterFailed` means the operation
already completed: do not repeat a mutation to recover its output.

## Runtime configuration

Both transports read `<data>/mcp-gateway.json` before starting. Missing file means
Code Mode and the documentation index are enabled. A binary built without the
Code Mode module defaults to ToolGateway while keeping documentation enabled. Restart the service and relays
after a change. Invalid configuration fails explicitly. For example:

```json
{"codeMode":true,"documentation":{"enabled":true}}
```

Set `codeMode:false` and/or `documentation.enabled:false` to opt out. Existing
explicit choices are retained when updating; no configuration file is rewritten.

`codeMode:true` (the default) requires a binary built with `CYMODELHUB_CODE_MODE=ON`
(the build default), which sets
`CYMCP_BUILD_CODE_MODE=ON` and links `CyMCP::CodeMode`. With `false`, the same binary
uses ToolGateway; a build without the module also works and rejects `true` explicitly.
QuickJS-NG 0.18.0 is linked statically. Execution is in the host process, with a fresh
VM per call, no Node.js, shell, helper process or implicit environment/files/network.

Pass the following to `cy_tools_execute`:

```json
{"code":"const s = await tools.call('hub.status'); const r = await tools.call('roots.list'); return {models:s.models, roots:r.roots.length};"}
```

The response contains only `result` and the completed native `calls` count, or a
private resource envelope for large output. `tools.search`, `tools.describe`,
`tools.call`, `resources.read` and `resources.grep` use the same registries/policies.
`tools.call(name,args,{grep:{...}})` filters natively before transfer into the VM.
Defaults: 64 MiB VM memory, 256 KiB stack, five seconds active JavaScript time,
1 MiB source, 16 MiB JSON transfer, 64 pending calls and one native worker.
Completed effects are never rolled back or automatically replayed after a failure.
Cancellation is cooperative; background jobs keep their own explicit cancellation API.

## Optional documentation

`documentation.enabled:true` (the default) without `entries` registers the bundled AI guide,
operation reference and integration guide as readable Markdown resources, plus a
link to the complete local CyDoc reader. No document body is read at startup or
by `view:"documentation"`; only file metadata is inspected for registered resources.

Custom `entries` replace the defaults. Each entry requires `id`, `title`, `uri`;
optional fields are `kind` (`ai`/`app`), `format`, `mimeType`, `description`,
`language`, `version`, and host-only `resourcePath`. Relative paths are resolved
against the configuration directory; absolute paths are accepted only from this
host configuration. Files are bounded to 4 MiB and snapshotted on the first read.
Keep configured files stable until that read; the captured bytes remain immutable.

```json
{"documentation":{"enabled":true,"entries":[
  {"id":"ai","title":"Agent guide","uri":"cymodelhub://documentation/ai","kind":"ai","format":"markdown","mimeType":"text/markdown","resourcePath":"guide.md"},
  {"id":"manual","title":"Full manual","uri":"https://docs.example/manual.html#/en/overview","format":"cydoc"},
  {"id":"api","title":"API specification","uri":"https://docs.example/openapi.json","format":"openapi"}
]}}
```

CyDoc, Markdown, HTML, PDF, OpenAPI and custom format labels are supported as index
metadata. The SDK neither parses these document formats nor fetches links. Only an
explicit `resourcePath` registers readable content. Use a client reader for binary
formats such as PDF; mapped text resources must contain valid UTF-8. Never put
credentials in published documentation links.

```json
{"view":"documentation","kind":"ai"}
{"uri":"cymodelhub://documentation/ai"}
```

Use `cy_tools_search` for the first object and `cy_resources_read` for the second.
Resource access and retained-result ownership are enforced in the shared store.

## Optional CyInsight and platforms

`CYMODELHUB_INSIGHT=ON` enables `CYMCP_ENABLE_INSIGHT` and the common
`CyMCP::Insight` policy. The SDK pins the published CyInsightLib 0.1.1 revision
`bc844721f2c1be0d037cc506be4f7d0d921329a4`; it accepts a shared host target,
installed package or explicit local FetchContent override. The service and relay
each own one process-wide session. To capture, set `CYMODELHUB_SERVICE_TRACE_FILE`
and/or `CYMODELHUB_MCP_TRACE_FILE` to distinct writable `.cytrace` paths; their
parent directories must exist. Separate variables also prevent a relay and its
automatically started service from opening the same capture file.
The session outlives all SDK objects and workers. With the variable absent no
capture starts. Scopes have static names; arguments, scripts, links, results,
credentials and dynamic errors are never copied into trace events. Deploy the
single shared runtime and its MIT notice with an instrumented application.

Version 0.1.5 is built and tested locally on Windows x64 (MSVC 19.40) and Ubuntu
24.04 x64 under WSL (GCC 13.3). Linux desktop startup is checked under Xvfb.
macOS remains unverified. Linux/macOS require libcurl development files.
SDK Core/CodeMode support Android,
but CyModelHub's desktop/service and native MCP transport are not Android targets;
enabling the embedded interpreter does not port those components to Android.
