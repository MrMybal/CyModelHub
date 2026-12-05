# Compiler CyModelHub / Build CyModelHub

Git, CMake 3.24 ou plus récent et un compilateur C++20 sont nécessaires ; Python 3 pour
les tests d’intégration et les scripts. CMake récupère les versions épinglées de CyMCPSDK, de
CyUI et de SDL3.

Git, CMake 3.24 or newer and a C++20 compiler are required; Python 3 for the integration tests
and the scripts. CMake fetches the pinned versions of CyMCPSDK, CyUI and SDL3.

Pour compiler sans réseau, indiquez des copies locales / To build offline, point at local
checkouts: `-DFETCHCONTENT_SOURCE_DIR_CYMCPSDK=...`, `-DFETCHCONTENT_SOURCE_DIR_CYUI=...`,
`-DFETCHCONTENT_SOURCE_DIR_SDL3=...`.

CyMCPSDK 0.8.0 est épinglé à `721df76` (version publiée et correctif HTTP sous
charge parallèle), sans correctif local. Depuis 0.7.4, le SDK demande les fichiers
de développement libcurl : fournissez `CURL_ROOT`/`CMAKE_PREFIX_PATH`, ou
`-CurlRoot` au script Windows. La copie de nlohmann/json reste compatible.
CyMCPSDK 0.8.0 is pinned at `721df76` (release plus upstream HTTP parallel-load
fix), without a local patch. The SDK now requires libcurl development files:
provide `CURL_ROOT`/`CMAKE_PREFIX_PATH`, or `-CurlRoot` to the Windows script.
The bundled nlohmann/json remains compatible.

| Option | Défaut / Default | |
| --- | --- | --- |
| `CYMODELHUB_BUILD_SERVICE` | ON | Service, relais MCP, CLI / service, MCP relay, CLI |
| `CYMODELHUB_BUILD_APP` | ON | Application de bureau / desktop application (CyUI, SDL3) |
| `CYMODELHUB_BUILD_TESTS` | ON | Tests |
| `CYMODELHUB_CODE_MODE` | ON | QuickJS-NG embarqué / embedded; active `CYMCP_BUILD_CODE_MODE=ON` |
| `CYMODELHUB_INSIGHT` | OFF | Traces partagées CyInsightLib 0.1.1 / shared tracing |

Intégré par `add_subdirectory`, seul le client `CyModelHub::Client` est compilé : il ne
télécharge rien et ne dépend d'aucun autre projet (bibliothèque standard, système, et la copie
de nlohmann/json dans `third_party`).

Embedded with `add_subdirectory`, only the `CyModelHub::Client` library is built: it downloads
nothing and depends on no other project (standard library, operating system, and the copy of
nlohmann/json in `third_party`).

### Windows

Visual Studio 2022 avec les outils C++ et le SDK Windows. Le script trouve Visual Studio, son
CMake et son Ninja. Il utilise les copies voisines de CyMCPSDK et SDL3 quand elles
sont disponibles. Pour CyUI, il utilise la révision CMake épinglée `1e9ed1f`
(1.3.0). Pour un build hors ligne, indiquez une copie de cette révision avec `-CyUIRoot`.

Visual Studio 2022 with the C++ tools and the Windows SDK. The script finds Visual Studio,
its CMake and its Ninja. It uses sibling CyMCPSDK and SDL3 checkouts when available.
For CyUI, it uses the CMake pin `1e9ed1f` (1.3.0). For an offline build,
pass a local copy of that revision with `-CyUIRoot`.

```powershell
./scripts/build.ps1            # build/release, puis les tests / then the tests
./scripts/build.ps1 -NoApp     # sans l'application / without the desktop application
./scripts/build.ps1 -NoApp -CodeMode -Insight -BuildDir build/code-mode -CurlRoot C:/deps/curl
```

Le script lance CTest avec quatre tâches parallèles (`-TestJobs N`).
`-SkipTestRun` compile les tests sans les lancer ; `-NoTests` ne les compile pas.
`-QuickJSRoot` fournit QuickJS-NG 0.18.0 hors ligne ; `-CyInsightRoot` fournit
CyInsightLib. Les surcharges CMake correspondantes sont
`CYMCP_QUICKJS_SOURCE_DIR` et `FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB`.
QuickJS requiert aussi C11. Code Mode est activé par défaut ; pour compiler sans,
passez `-CodeMode:$false`.
Les options à l'exécution et les exemples sont dans [MCP.fr.md](docs/MCP.fr.md).

The script runs CTest with four parallel jobs (`-TestJobs N`). `-SkipTestRun`
builds tests without running them; `-NoTests` omits their build. `-QuickJSRoot`
supplies offline QuickJS-NG 0.18.0; `-CyInsightRoot` supplies CyInsightLib.
The corresponding CMake overrides are `CYMCP_QUICKJS_SOURCE_DIR` and
`FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB`. QuickJS also needs C11. Code Mode is enabled by default; pass `-CodeMode:$false`
to build without that module. See [MCP.md](docs/MCP.md) for runtime configuration.

CyMCPSDK Core/CodeMode sont portables sur Android ; le service et l'application
de bureau CyModelHub ne sont pas portés sur Android. Aucun moteur JavaScript
externe n'est ajouté aux plateformes existantes.
CyMCPSDK Core/CodeMode are portable to Android; the CyModelHub service and
desktop application are not Android targets. No external JavaScript runtime is added.

Pour installer la version de bureau dans `stage`, utilisez le CMake livré avec Visual Studio.
To install the desktop build in `stage`, use the CMake shipped with Visual Studio.

```powershell
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$cyModelHubVS = & $vswhere -latest -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$cyModelHubCMake = Join-Path $cyModelHubVS 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
& $cyModelHubCMake --install build/release --component Hub --prefix stage
```

Lancez `stage/CyModelHub.exe` et ouvrez le manuel avec **F1**.
Run `stage/CyModelHub.exe` and press **F1** to open the manual.

Le lecteur et ses ressources sont fournis dans `stage/Documentation/`.
The reader and its assets ship together in `stage/Documentation/`.
[Ouvrir le manuel](Documentation/Documentation.html#/fr/overview) ·
[Open the manual](Documentation/Documentation.html#/en/overview) ·
[Build the manual](.CyDocBuild/README.md)

Les moteurs CyInstaller 0.1.1 officiels et leurs SHA-256 sont épinglés dans
`.cyinstaller/engine.json`. Téléchargez et vérifiez avant de les exécuter :
The official CyInstaller 0.1.1 engines and SHA-256 values are pinned in
`.cyinstaller/engine.json`. Download and verify before execution:

```powershell
./scripts/fetch_cyinstaller.ps1 -Platform win-x64
./scripts/fetch_cyinstaller.ps1 -Platform linux-x64
./scripts/build_installer.ps1 -SkipBuild
```

Le dossier personnel proposé est `{programs}/{app.name}` (`CyModelHub`) ; le choix d’un autre
dossier reste autorisé. Pour un repaquetage, réutilisez les exécutables validés avec `-SkipBuild`
ou un payload extrait vérifié et `cyinstall release --app-dir`, sans recompiler l’application.
The proposed user folder is `{programs}/{app.name}` (`CyModelHub`); custom locations remain
allowed. Repackage with validated executables using `-SkipBuild`, or an extracted verified
payload and `cyinstall release --app-dir`, without rebuilding the application.

`-Engine` peut désigner une autre CLI de confiance avec son interface correspondante.
`-Engine` can select another trusted CLI with its matching UI beside it.
Le mode `signing.mode = github` utilise HTTPS et SHA-256 sans clé ni signature de release.
`signing.mode = github` uses HTTPS and SHA-256 without a key or release signature.
Ne fournissez aucun `--key`. Le passage depuis une copie interne Ed25519 nécessite le
setup hors ligne de confiance, dans un dossier vide distinct, avec conservation du dossier
de données ; une mise à jour ordinaire refuse cette baisse de confiance.
For an installed Ed25519 copy, first run the standard uninstaller with data retained to retire
its registration. Do not edit trust files by hand.
Pour une copie Ed25519 installée, désinstallez d’abord en mode standard en gardant les données
pour retirer son enregistrement. Ne modifiez pas les fichiers de confiance.
Do not supply `--key`. Internal Ed25519 copies need a trusted offline setup into a separate
empty directory, retaining their data folder; an ordinary update refuses that trust downgrade.

`dist/vX.Y.Z` contient les setups Windows hors ligne/web, ZIP portable complet,
payloads normal/portable, moteur, manifeste, `update.json` et `SHA256SUMS.txt`.
`dist/vX.Y.Z` contains Windows offline/web setups, complete portable ZIP,
normal/portable payloads, engine, application manifest, `update.json` and `SHA256SUMS.txt`.

Ou à la main / Or by hand:

```powershell
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --no-tests=error
cmake --install build --config Release --component Hub --prefix stage
```

Compilé et testé avec MSVC 19.40 sous Windows 10 x64.
Built and tested with MSVC 19.40 on Windows 10 x64.

### Linux

Compilé et testé sous Ubuntu 24.04 x64 via WSL, avec GCC 13.3 et CMake 3.28.
Les captures graphiques sont vérifiées sous Xvfb ; autres distributions non vérifiées.
Built and tested on Ubuntu 24.04 x64 under WSL, with GCC 13.3 and CMake 3.28.
Desktop captures are checked under Xvfb; other distributions are unverified.
The local 0.1.5 Linux build reuses the compatible SDL 3.4.16 static build supplied by the
local CyInstaller build, through `SDL3_DIR`. The Windows build uses the pinned SDL source.

```bash
sudo apt-get install build-essential ninja-build libcurl4-openssl-dev libx11-dev libxext-dev libxrandr-dev \
  libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev wayland-protocols libxkbcommon-dev \
  libegl1-mesa-dev libgl1-mesa-dev libdbus-1-dev libdecor-0-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
cmake --install build --component Hub --prefix stage
```

Le moteur Linux et son interface doivent provenir de l’archive vérifiée ci-dessus.
Sous WSL, utilisez un dossier de compilation Linux, jamais le build Windows :
The Linux CLI and UI must come from the verified archive above. Under WSL use
a Linux build directory, never the Windows build:

```bash
unzip build/release-tools/cyinstaller/cyinstall-linux-x64.zip -d /tmp/cymodelhub-cyinstaller
chmod +x /tmp/cymodelhub-cyinstaller/cyinstall /tmp/cymodelhub-cyinstaller/cyinstall-ui
bash scripts/build_installer.sh /path/to/linux-build /tmp/cymodelhub-cyinstaller/cyinstall
```

Le script crée `dist/vX.Y.Z-linux` avec .run hors ligne/web, .deb, ZIP portable complet,
payloads et métadonnées. Le .deb déclare ses dépendances natives ; aucun dépôt APT éditeur
n’est ajouté. Les mises à jour Debian installent le fichier GitHub vérifié via APT.
The script creates `dist/vX.Y.Z-linux` with offline/web .run, .deb, complete portable ZIP,
payloads and metadata. The .deb declares native dependencies and adds no publisher APT
repository. Debian updates install the verified GitHub asset through APT.

Après les deux plateformes, fusionnez leurs fichiers dans un dossier vide :
After both platforms, merge their assets into an empty directory:

```powershell
python scripts/merge_releases.py dist/vX.Y.Z dist/vX.Y.Z-linux --out dist/vX.Y.Z-release
```

Le manifeste applicatif doit être identique. Le script vérifie tailles et SHA-256, fusionne
les plateformes de `update.json` et recalcule `SHA256SUMS.txt` (mode GitHub seulement).
Publiez tous les fichiers ensemble, sans les journaux ni rapports de contrôle.
The application manifests must be identical. The script verifies sizes and SHA-256, merges
the `update.json` platforms and regenerates `SHA256SUMS.txt` (GitHub mode only).
Publish all files together, without logs or validation reports.

### macOS

Non compilé à ce jour. Xcode ou ses outils en ligne de commande, avec une libc++ qui prend en
charge `std::jthread`.

Not built yet. Xcode or its command line tools, with a libc++ that supports `std::jthread`.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
```

## Tests

| Test | |
| --- | --- |
| `core` | Détection des formats, analyse, catalogue et opérations, dans un seul processus. / Format detection, scanning, catalogue and operations, in one process. |
| `complete` | Modèles complets, format `.fermion` (valide, tronqué, incohérent), résolution stricte, clés d'idempotence et réservations, dans un seul processus. / Complete models, the `.fermion` format (valid, truncated, inconsistent), strict resolution, idempotency keys and reservations, in one process. |
| `client` | Bout en bout : la bibliothèque démarre le vrai service ; API, MCP HTTP et relais MCP stdio. / End to end: the library starts the real service; API, MCP over HTTP and the MCP stdio relay. |
| `http` | L'échange HTTP du client contre un serveur local : longueur annoncée, réponse découpée, tronquée ou lente, limite de taille. / The client's HTTP exchange against a local server: announced length, chunked, truncated or slow answers, size limit. |
| `installs` | Installations partagées avec le vrai service et un serveur local : demandes simultanées, annulation d'un seul demandeur, réponse perdue, redémarrage, service tué en plein téléchargement, modèles complets interrompus, endommagés et complétés. / Shared installations with the real service and a local server: simultaneous requests, one requester giving up, a lost answer, a restart, a service killed mid-download, complete models interrupted, damaged and completed. |
| `retry` | Ce que le client renvoie quand une réponse est perdue : les lectures et les demandes à clé, jamais une écriture sans clé. / What the client sends again when an answer is lost: reads and keyed requests, never a write without a key. |
| `download` | Installation contre un serveur HTTP local (redirection, reprise, SHA-256). Aucun accès Internet. / Installation against a local HTTP server (redirect, resume, SHA-256). No Internet access. |
| `gateway` | Catégories, schémas, droits, annulation, grep paginé sans rejeu, ressources privées, documentation différée et chaînes Code Mode optionnelles. / Categories, schemas, policies, cancellation, retained grep pages, private resources, lazy documents and optional Code Mode chains. |
| `mcp_gateway` | Vérification HTTP/stdio des modes disponibles, documentation et confidentialité des captures CyInsight. / HTTP/stdio runtime modes, documentation and CyInsight capture privacy. |

Les tests redirigent tous les dépôts de modèles connus vers un dossier temporaire : ils ne
lisent jamais vos modèles. / The tests redirect every well-known model store to a temporary
folder: they never read your models.

## Essayer sans modèles / Try it without models

```sh
python scripts/make_demo_library.py build/demo-library
CyModelHubCli --data build/demo-data add-root build/demo-library
CyModelHub --data build/demo-data
```

`--data` (ou la variable `CYMODELHUB_DATA`) isole le catalogue dans un dossier.
`--data` (or the `CYMODELHUB_DATA` variable) keeps the catalogue in a folder of its own.

## Scripts

| Script | |
| --- | --- |
| `scripts/build.ps1` | Compilation Windows / Windows build |
| `scripts/check_locales.py` | Traductions manquantes ou inutilisées / Missing or unused translations |
| `scripts/make_api_doc.py` | Régénère `docs/API.md` depuis un service isolé, sans lire votre catalogue / Regenerates `docs/API.md` from an isolated service, without reading your catalogue |
| `scripts/make_demo_library.py` | Faux modèles aux en-têtes réels / Fake models with real headers |
