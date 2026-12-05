<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CyModelHub agent guide

CyModelHub owns the catalogue of models installed on this computer. Use the existing
shared files where they are. Never delete or overwrite model files, load weights,
unpickle files, or expose credentials.

1. Discover categories with `cy_tools_search({view:"categories"})`. Search within
   `models`, `roots`, `scan`, `jobs`, `install`, `installs`, or `hub` using `category`
   and `query`. Follow `nextCursor` with identical filters.
2. Load only the required schema with `cy_tools_describe({name:"models.list"})`.
   Call it through `cy_tools_call({name:"models.list",arguments:{limit:20}})`.
   MCP replaces the first underscore in the documented service name with a dot:
   `models_check` becomes `models.check`. The C++ client and CLI keep underscores.
3. Use `models.resolve` for a person's approximate name. Use `models.check` for an
   exact application requirement. A path's existence, a scan or a names-and-sizes
   fingerprint never establishes integrity. Only a complete, checked model is ready.
4. `install.start` joins an existing installation of the same artifact. Provide an
   `idempotencyKey` for mutations that accept one; retain it if an answer is lost.
   Track the returned job using `jobs.get`. `install.leave` releases your ticket;
   cancelling an MCP request only stops that request, not a shared background job.
5. To filter a command response, include
   `grep:{text:"ready",ignore_case:true,limit:10,context_lines:1}` in `cy_tools_call`.
   The command runs once. Continue with `cy_resources_grep`, the returned
   `resource.uri`, `nextCursor` and all the same grep options. Do not replay a write
   to recover a missing result. Resource handles expire after five minutes.
6. If `cy_tools_execute` is available, pass an async JavaScript function body:
   `const s=await tools.call('hub.status'); const r=await tools.call('roots.list'); return {models:s.models,roots:r.roots.length};`.
   Return only the useful values. Scripts have no filesystem, network, shell or
   Node.js API. Failed scripts do not roll back completed native calls.
7. Discover guides using `cy_tools_search({view:"documentation"})`. A link with
   `readable:true` can be read via `cy_resources_read({uri:...})`. Follow manifest
   and chunk links for large documents. Other links require a suitable client reader;
   the index itself never downloads them.

Access profiles remain authoritative through both gateways. MCP cannot change its
own permissions or stop the service. Treat model paths, catalogue contents, arguments,
scripts and results as private. Keep tokens out of scripts, links, notes and logs.

The optional index includes the complete operation reference and integration guide.
See [MCP configuration](MCP.md) for runtime options and examples.
