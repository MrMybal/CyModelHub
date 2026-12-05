<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="Documentation/Documentation.html#/en/overview">User manual</a><br>
      <a href="BUILD.md">Build</a><br>
      <a href="docs/API.md">Service operations</a><br>
      <a href="docs/INTEGRATION.md">Application integration</a><br>
      <a href="VERSION.md">Release notes</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <img src="assets/branding/cymodelhub-icon.png" width="112" alt="CyModelHub logo">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>License</sub><br><a href="LICENSE"><strong>GPL-3.0-only</strong></a><br><sub>client library: <a href="LICENSE-MIT">MIT</a></sub></p>
      <p><sub>Version</sub><br><a href="VERSION.md"><strong>0.1.5</strong></a><br><strong>IN DEVELOPMENT</strong></p>
      <p><sub>Verified platform</sub><br><a href="https://github.com/MrMybal/CyModelHub/releases/latest">Windows / Linux x64 downloads</a></p>
    </td>
  </tr>
</table>

<h1 align="center">CyModelHub</h1>

**One catalogue of the AI models installed on your computer, shared by every application.**
Install a model once; every program that asks CyModelHub finds it, instead of downloading
and storing its own copy.

> **IN DEVELOPMENT · 0.1.5** — built and tested on Windows x64 and Ubuntu 24.04 x64 under WSL.
> Linux desktop checks use Xvfb. macOS has not been built. See the [release notes](VERSION.md).

[![The model list with categories, and the record of the selected model](docs/screenshots/models.png)](docs/screenshots/models.png)

Open the offline manual with **F1** or **Settings → User manual (F1)**. From a local
copy, open the HTML in a browser and keep the `DocData` folder beside it.
[Find your first model](Documentation/Documentation.html#/en/overview/first-scan) ·
[Troubleshoot](Documentation/Documentation.html#/en/troubleshoot/missing)

## What it does

- **Finds the models you already have.** The Hugging Face cache, Ollama and LM Studio stores
  are read automatically; add any other folder (ComfyUI, a models drive) to watch it too.
- **Understands what each file is.** Language models, image and video diffusion, audio,
  embeddings, LoRA, VAE, ControlNet, text encoders, upscalers. GGUF and safetensors headers
  are read (architecture, quantization, context length, base model); Diffusers, Transformers
  and MLX folders count as one model. Weights are never loaded and pickle files are never
  opened. Detection is a best effort: correct it by hand and your choice is kept.
- **Answers applications.** "Where is `sd_xl_base_1.0`?" returns the path of the installed
  file, by name, file name, repository, SHA-256 or ID.
- **Manages the files.** Tags, notes and favourites; duplicates and the space they waste;
  move a model to another drive; make it visible in another application's folder with a hard
  or symbolic link, without copying it.
- **Installs models.** From a Hugging Face repository or an HTTPS address, with progress,
  resume and SHA-256 verification.
- **Shares one installation between applications.** Several programs that ask for the same
  model at the same moment get one download and one copy; a request sent twice has one effect.
- **Knows complete models.** A model made of several files (weights, shards, configuration,
  tokenizer, manifest) is announced ready only when every required file is there and checked.
  An application can also register, where it is, a model it downloaded itself.
- **Works with AI assistants.** Every operation is also an MCP tool.

CyModelHub never deletes a model file. It only writes inside the locations you registered.

## The parts

| Program | Role |
| --- | --- |
| `CyModelHubService` | The local service that owns the catalogue. One per user, started on demand, reachable on the loopback interface only, with an access token. |
| `CyModelHub` | The desktop application ([CyUI](https://github.com/MrMybal/CyUI)), in English and French. It uses the same client library as any other program. |
| `CyModelHub::Client` | The C++ library an application links to find and manage models. |
| `CyModelHubMcp` | MCP stdio server for AI clients that launch a command. The service also serves MCP over HTTP. |
| `CyModelHubCli` | Command line access for scripts and quick checks. |

## Use it from your application (C++)

```cmake
add_subdirectory(external/CyModelHub)   # builds only the client library when embedded
target_link_libraries(my_app PRIVATE CyModelHub::Client)
```

```cpp
#include <cymodelhub/client.hpp>

cymodelhub::Client hub;                                   // starts the service when needed
if (auto model = hub.resolve("sd_xl_base_1.0", "model", "image"))
    load(model->path);                                    // already installed: use it
else
    hub.invoke("install_start", {{"repository", "stabilityai/stable-diffusion-xl-base-1.0"},
                                 {"file", "sd_xl_base_1.0.safetensors"}});

cymodelhub::Query loras;                                  // LoRAs made for SDXL
loras.type = "lora";
loras.architecture = "sdxl";
for (const auto& lora : hub.list(loras)) show(lora.name, lora.path);
```

The library is MIT-licensed, needs C++20 and is self-contained: it uses the C++ standard
library, the operating system and the copy of [nlohmann/json](https://github.com/nlohmann/json)
(MIT) in `third_party`. Adding it to your project downloads nothing. If your project already
defines the `nlohmann_json::nlohmann_json` target before it adds CyModelHub, that copy is used
instead. A complete example is in [examples/client](examples/client). The service is found
through `CYMODELHUB_SERVICE`, next to your program, or where it last ran.

### One exact model

`resolve()` finds the closest name, which suits a person. An application that needs one exact
model uses the strict path: it says which model, what it must be and which files it opens, and
gets an explicit answer instead of a look-alike.

```cpp
cymodelhub::Requirement need;
need.repository = "org/name";
need.revision   = "<commit>";
need.files      = {{"model.gguf", 4368439584, "<sha256>"}};

auto found = hub.check(need);
if (found.ready())
    load(found.entry);                          // the shared file: never copy it
else if (found.status == cymodelhub::Availability::absent ||
         found.status == cymodelhub::Availability::installing)
    load(hub.wait(hub.install(request)).path);  // joins an installation already in progress
else
    report(found.status_name, found.reasons);   // incomplete, invalid, incompatible, ambiguous...
```

[Application integration](docs/INTEGRATION.md) describes the whole path: strict resolution,
complete models, joining an installation, registering a model the application downloaded,
requests that may be sent twice, and what each answer means.
[examples/client/ensure_model.cpp](examples/client/ensure_model.cpp) is that path as a program.

Any language can talk to the service directly: read `service.json` in the CyModelHub data
folder (`url`, `token`), then `POST <url>/v1` with `Authorization: Bearer <token>` and
`{"method":"invoke","name":"models_resolve","arguments":{"query":"..."}}`.
[All operations](docs/API.md).

## Use it from an AI assistant (MCP)

**Settings → MCP access profile** controls authentication and whether assistants can
change the catalogue. **Copy the MCP configuration** includes a token when the profile
requires one. For a client that launches a command, point it at `CyModelHubMcp`:

```json
{ "mcpServers": { "cymodelhub": { "command": "/path/to/CyModelHubMcp" } } }
```

The assistant discovers categories and functions with `cy_tools_search`, loads selected
schemas with `cy_tools_describe`, then invokes `models.list`, `models.resolve`,
`install.start` and the other [operations](docs/API.md) through `cy_tools_call`.
Native result grep, optional embedded Code Mode and documentation are described in
[MCP integration](docs/MCP.md). CLI/C++ operation names retain underscores.

## Command line

```sh
CyModelHubCli list --type lora          # installed LoRAs
CyModelHubCli where sd_xl_base_1.0      # path of the best installed match
CyModelHubCli add-root /data/models     # watch a folder
CyModelHubCli install TheOrg/Model-GGUF model.Q4_K_M.gguf
```

## Languages

The interface text is English in the source and translated by plain JSON files in
[locales](locales). To add a language, copy `fr.json`, translate the values and drop the
file next to the others: it appears in **Settings → Language**.
`python scripts/check_locales.py` lists missing entries.

---

## Install on Windows

Download the Windows x64 offline setup from the [latest release](https://github.com/MrMybal/CyModelHub/releases/latest).

The proposed per-user folder is `%LOCALAPPDATA%\Programs\CyModelHub` on Windows
and `~/.local/opt/CyModelHub` for the Linux .run. You can choose another writable
folder in setup. The Debian package keeps its package-managed `/opt/com.cyberalien.cymodelhub` path.

For an older Inno Setup installation, finish jobs, quit the app and stop its service.
Back up `%LOCALAPPDATA%\CyModelHub` and any custom `--data` folder outside the
program folder. If the chosen destination is occupied, use the old installation's
verified uninstaller with data retained and confirm the destination is available
before running the offline setup. Never remove unidentified user files to clear it.
Reuse the same data folder and verify the catalogue after installation.

An existing managed installation in `CyModelHub-CyInstaller` stays in that folder;
updates do not relocate it, and repackaging the same 0.1.4 does not trigger an automatic
version upgrade. To change its location, turn off Windows sign-in launch, finish jobs,
quit the app, run the bundled `CyModelHubCli stop-for-update`, and back up the data
outside both program folders. Record the update channel and any `--data` argument.
Use the standard CyInstaller uninstaller **without clean/purge options**, then run
the corrected offline setup into the available `CyModelHub` folder or a custom
destination. Reuse the same data, restore the update channel through CyInstaller
Settings, verify the catalogue and preferences, then re-enable sign-in launch if wanted.
Keep the same user scope, application identity and GitHub trust mode. Do not rename an
installed folder or edit its receipts/registry. Managed portable copies retain their
separate supported move behavior.

For subsequent releases, open **Settings → Application updates → Check for updates**.
CyInstaller shows the release notes, checks HTTPS downloads against SHA-256 and restarts CyModelHub.
Pause or close the update window to keep using the current version. If the engine is missing,
use a trusted offline setup to repair the installation.

Starting with 0.1.2, CyModelHub launches beside the clock by default when you sign in
to Windows. You can turn this off in **Settings**.

## Linux and portable downloads

All distributions are available in [release 0.1.5](https://github.com/MrMybal/CyModelHub/releases/tag/v0.1.5):

| Platform | Installer | Portable archive |
| --- | --- | --- |
| Windows x64 | [Offline .exe](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-win-x64-setup.exe) | [Portable ZIP](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-win-x64-portable.zip) |
| Linux x64 (Ubuntu 24.04+) | [.run](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-linux-x64-setup.run) · [.deb](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-linux-x64.deb) | [Portable ZIP](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-linux-x64-portable.zip) |

Install the Debian package with `sudo apt install ./CyModelHub-0.1.5-linux-x64.deb`.
No publisher APT repository is added. Linux builds require glibc 2.39+, libstdc++ from GCC 13+,
libcurl and a desktop display; other distributions are unverified.

Extract a complete `*-portable.zip`, then launch CyModelHub. Its catalogue, preferences and
model store stay in `UserData/data`. Keep `UserData` and `_cyinstall` with the copy when moving it.
Use Settings or the included `CyInstallerUpdate` to update that copy. The `*-portable-payload.zip`
files are updater inputs. Older ZIP copies used the normal user data folder; back it up and
copy its useful data explicitly into `UserData/data` with the old service stopped. Model
paths are retained; models outside the portable folder stay at their original locations.
Portable copies do not register Windows sign-in startup automatically.
Models in `UserData/data/models` follow the copy with their catalogue IDs, tags and notes;
model locations outside that data directory keep their original paths.

Updates use the public GitHub repository, HTTPS and SHA-256, without a cryptographic release
signature. An internal 0.1.3 installation that adopted Ed25519 needs the manual offline setup
migration described in [release notes](VERSION.md); its updater rejects a trust downgrade.


For an internal Ed25519 **installed** copy, use its standard uninstaller with data retained
before running the new offline setup; this retires its old registration. Do not edit or
remove trust files by hand. For a managed portable copy, extract the new complete archive
into a separate folder and explicitly transfer the backed-up user data.

Before moving a copy, finish its jobs, quit the desktop, then stop its service with
`.\CyModelHubCli.exe stop-for-update` (Windows) or `./CyModelHubCli stop-for-update` (Linux).

## Build

```powershell
./scripts/build.ps1        # Windows: service, client, CLI, MCP relay, application, tests
```

[Build instructions for Windows, Linux and macOS](BUILD.md) explain how to use the CMake
shipped with Visual Studio when it is outside your `PATH`.

---

## License

Copyright (c) 2026 Cyberalien.

- **The service, the desktop application, the command line tool and the MCP relay** are
  licensed under [GPL-3.0-only](LICENSE).
- **The client library** — `include/cymodelhub/client.hpp`, `src/client.cpp`, `src/platform.*`,
  the root `CMakeLists.txt` and `examples/client` — is licensed under [MIT](LICENSE-MIT). Any
  application, open or closed, may link it under the MIT terms; it reaches the service as a
  separate program, over local HTTP. It includes nlohmann/json (`third_party/nlohmann`, MIT).
  Keep both copyright and permission notices with your distribution.

### Third-party components

The desktop build copies its dependency notices into `licenses/`. The offline reader ships
its own notice in `Documentation/DocData/`.

| Component | License | Use |
| --- | --- | --- |
| [CyUI](https://github.com/MrMybal/CyUI) | [MIT](https://github.com/MrMybal/CyUI/blob/1e9ed1f5fb6981fb54644184766c44a3cb93691e/LICENSE) | Desktop UI components |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT](https://github.com/ocornut/imgui/blob/master/LICENSE.txt) | Immediate-mode UI and SDL3 backends |
| [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) | [OFL-1.1](https://github.com/JetBrains/JetBrainsMono/blob/master/OFL.txt) | Monospaced font supplied by CyUI |
| [SDL3](https://github.com/libsdl-org/SDL) | [Zlib](https://github.com/libsdl-org/SDL/blob/683181b47cfabd293e3ea409f838915b8297a4fd/LICENSE.txt) | Desktop window, input and rendering |
| [CyMCPSDK 0.8.0](https://github.com/MrMybal/CyMCPSDK) | [MIT](https://github.com/MrMybal/CyMCPSDK/blob/721df76c33e49d7d7b05bb55dc388e2b2207184b/LICENSE) | Local HTTP, downloads, MCP discovery, native grep and optional Code Mode |
| [QuickJS-NG 0.18.0](https://github.com/quickjs-ng/quickjs) | MIT | Optional embedded Code Mode interpreter |
| [CyInsightLib 0.1.1](https://github.com/MrMybal/CyInsightLib) | MIT | Optional shared tracing runtime |
| [nlohmann/json](https://github.com/nlohmann/json) | [MIT](third_party/nlohmann/LICENSE.MIT) | JSON types and serialization; copy in `third_party/nlohmann` |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | [MIT](https://github.com/yhirose/cpp-httplib/blob/master/LICENSE) | Local HTTP server of the service, via CyMCPSDK |
| [libcurl](https://curl.se/) | curl | SDK HTTP client and downloads |
| [PicoSHA2](https://github.com/okdshin/PicoSHA2) | [MIT](https://github.com/okdshin/PicoSHA2/blob/master/LICENSE) | SHA-256 verification |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f81) | [MIT](Documentation/DocData/CyDoc.LICENSE.txt) | Offline documentation generator and reader |
| [CyInstaller](https://github.com/MrMybal/CyInstaller) | [MIT](.cyinstaller/CyInstaller-MIT.txt) | Windows/Linux setup and GitHub updates |
| Microsoft Visual C++ Runtime | [Microsoft redistribution terms](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files?view=msvc-170) | x64 runtime DLLs shipped with the Windows installer |
