---
id: integrate
title: Connect scripts, applications and assistants
description: Look up model paths through the CLI, the C++ client, local HTTP or MCP.
section: Integration
parent: overview
order: 40
previous: install#progress
next: troubleshoot#service
revision: 6
# SPDX-License-Identifier: GPL-3.0-only
---

## Choose a connection {#connection}

Use the [command line](doc:integrate#cli) for scripts, the [C++ client](doc:integrate#cpp)
for a native application, or [MCP and local HTTP](doc:integrate#mcp) for assistants and
other languages. Expand **Text view** below for the same choices with descriptions
and links.

```graph
{
  "id": "integration-paths",
  "title": "Ways to use the shared catalogue",
  "nodes": [
    {
      "id": "catalogue",
      "title": "Shared catalogue",
      "x": 0,
      "y": 130,
      "description": "Choose the interface that matches how you use the catalogue.",
      "outputs": [
        {
          "id": "next",
          "label": "Interfaces",
          "type": "exec"
        }
      ]
    },
    {
      "id": "cli",
      "title": "Command line",
      "description": "Find paths in a shell or script.",
      "x": 340,
      "y": 0,
      "inputs": [
        {
          "id": "in",
          "label": "Catalogue",
          "type": "exec"
        }
      ],
      "link": "doc:integrate#cli"
    },
    {
      "id": "cpp",
      "title": "C++ client",
      "description": "Resolve a model or check exact files in an application.",
      "x": 340,
      "y": 135,
      "inputs": [
        {
          "id": "in",
          "label": "Catalogue",
          "type": "exec"
        }
      ],
      "link": "doc:integrate#cpp"
    },
    {
      "id": "mcp",
      "title": "MCP and HTTP",
      "description": "Connect an assistant or call the local JSON API.",
      "x": 340,
      "y": 270,
      "inputs": [
        {
          "id": "in",
          "label": "Catalogue",
          "type": "exec"
        }
      ],
      "link": "doc:integrate#mcp"
    }
  ],
  "links": [
    {
      "from": [
        "catalogue",
        "next"
      ],
      "to": [
        "cli",
        "in"
      ]
    },
    {
      "from": [
        "catalogue",
        "next"
      ],
      "to": [
        "cpp",
        "in"
      ]
    },
    {
      "from": [
        "catalogue",
        "next"
      ],
      "to": [
        "mcp",
        "in"
      ]
    }
  ]
}
```

## Command line {#cli}

Run the CLI from the installation directory or add it to your shell's command path.
The CLI and the desktop application use the same catalogue when they use the same data
directory.

```text
CyModelHubCli status
CyModelHubCli list --type lora
CyModelHubCli where sd_xl_base_1.0
CyModelHubCli operations
```

`where` prints the file or folder path of the best installed match. Use `list --json` for
structured output. `operations` lists the complete operation catalogue and parameter schemas.

## C++ client {#cpp}

The client is MIT-licensed and requires C++20. Add the CyModelHub source checkout to your
CMake project with `add_subdirectory` and link `CyModelHub::Client`.

```cpp
#include <cymodelhub/client.hpp>

cymodelhub::Client hub;
auto model = hub.resolve("sd_xl_base_1.0", "model", "image");
if (model) {
    const auto& installed_path = model->path;
    // Pass installed_path to your application's runtime.
}
```

`resolve()` returns an empty value when there is no match. Service errors can be caught as
`cymodelhub::Error`. `Client::invoke()` accepts a service operation and JSON arguments.
If the service executable is installed elsewhere, set `CYMODELHUB_SERVICE` to its path
or pass it in `cymodelhub::Options`.

## One exact model for an application {#strict}

`resolve()` returns the closest name. An application that needs one exact model asks the
strict question instead: which model, what it must be, and which files it opens.

```cpp
cymodelhub::Requirement need;
need.repository = "org/name";
need.revision = "<commit>";
need.files = {{"model.gguf", 4368439584, "<sha256>"}};

auto found = hub.check(need);
if (found.ready()) {
    // found.entry is the shared file or folder. Use it where it is.
}
```

The answer is never a look-alike. Its status is one of the following.

| Status | Meaning |
| --- | --- |
| `ready` | The model is installed and checked. Use `path` or `entry`. |
| `absent` | It is not installed. |
| `installing` | Another application is installing it. `install()` joins that installation. |
| `incomplete` | Required files are missing. |
| `invalid` | A size or a SHA-256 does not match. |
| `unverified` | It is on disk, but was never checked. Run `verify()`. |
| `incompatible` | It is installed in another format, quantization, revision or variant. |
| `ambiguous` | Several different models match. None is chosen. |

A model made of several files is described by a `Package` that lists each file. It is
announced `ready` only when every required file is present and checked.

- `install()` downloads the model, or joins the installation another application started.
  The model is downloaded once and stored once.
- `register_model()` catalogues a model your application already downloaded, where it is.
  Nothing is copied or moved.
- `leave()` stops waiting. The installation continues for the other applications.

Shared models are persistent. Do not install or register one inside a temporary task
folder, and do not delete or rewrite a shared model: other applications use the same files.

## Assistants and local HTTP {#mcp}

Use **Settings → MCP access profile** to select the access policy for AI clients.

| Profile | HTTP access | Catalogue |
| --- | --- | --- |
| Local controlled | Local address | Read only |
| Free local access | Local address | Read and modify |
| Token only (default) | Local address and token | Read and modify |
| Protected | Local address and token | Read only |

With **Expose local MCP over HTTP** enabled, the service publishes its discovery
record at `/.well-known/cymcp`. The record points to `/mcp` and tells clients
whether a token is required. For manual setup, use **Copy the MCP configuration**.
Keep the copied configuration private when it includes a token. A stdio client
can launch the installed `CyModelHubMcp` executable. Its commands respect the
selected catalogue permissions.

Assistants discover functions with `cy_tools_search`, load a selected schema with
`cy_tools_describe`, then call it through `cy_tools_call`. Search with
`{"view":"categories"}` to see category counts, or
`{"category":"models","query":"list"}` to narrow the results. MCP names use
dots, such as `models.list`; the CLI and C++ API keep `models_list`.

For large command results, pass `grep` with literal text, a match limit and context
lines. Continue reading the retained result with `cy_resources_grep` and the returned
URI/cursor. The command runs once, even when several pages are read.

The documentation index and embedded Code Mode are enabled by default. Advanced
integrations can configure or disable them in
`mcp-gateway.json` in the data folder. The index is discovered with
`cy_tools_search` and `view:"documentation"`; only entries marked `readable` can
be read through MCP. Code Mode requires a build that includes the optional module,
then exposes `cy_tools_execute` to compose calls and return selected values.
Both features retain the selected access profile. A build without the optional
Code Mode module retains discovery, grep and the documentation index.

Other languages can send JSON to `POST <url>/v1` with `Content-Type: application/json`
and `Authorization: Bearer <token>`. The loopback URL and token are in your data folder's
`service.json`. The following request lists installed LoRA adapters.

```json
{"method":"invoke","name":"models_list","arguments":{"type":"lora"}}
```

Long-running operations such as `install_start` return a job ID. Use `jobs_get` to poll
that ID or `Client::wait_job()` in C++. A job that failed has a `code` that says why, for
example `ProviderAccessRequired` when the source wants an access token.

An operation that changes something accepts an `idempotencyKey`. If you send the request
again with the same key and the same arguments, you get the first answer and nothing happens
twice. Use a new random key for each new request.
