<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="Documentation/Documentation.html#/fr/overview">Manuel utilisateur</a><br>
      <a href="BUILD.md">Compilation</a><br>
      <a href="docs/API.md">Opérations du service</a><br>
      <a href="docs/INTEGRATION.fr.md">Intégration d'une application</a><br>
      <a href="VERSION.fr.md">Notes de version</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <img src="assets/branding/cymodelhub-icon.png" width="112" alt="Logo de CyModelHub">
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Licence</sub><br><a href="LICENSE"><strong>GPL-3.0-only</strong></a><br><sub>bibliothèque cliente : <a href="LICENSE-MIT">MIT</a></sub></p>
      <p><sub>Version</sub><br><a href="VERSION.fr.md"><strong>0.1.5</strong></a><br><strong>EN DÉVELOPPEMENT</strong></p>
      <p><sub>Plateforme vérifiée</sub><br><a href="https://github.com/MrMybal/CyModelHub/releases/latest">Téléchargements Windows / Linux x64</a></p>
    </td>
  </tr>
</table>

<h1 align="center">CyModelHub</h1>

**Un seul catalogue des modèles d'IA installés sur votre ordinateur, partagé par toutes les
applications.** Installez un modèle une fois ; chaque programme qui interroge CyModelHub le
retrouve, au lieu de télécharger et de stocker sa propre copie.

> **EN DÉVELOPPEMENT · 0.1.5** — compilé et testé sous Windows x64 et Ubuntu 24.04 x64 via WSL.
> Vérifications graphiques Linux sous Xvfb ; macOS non compilé. Voir les
> [notes de version](VERSION.fr.md).

[![La liste des modèles par catégorie et la fiche du modèle sélectionné](docs/screenshots/models.fr.png)](docs/screenshots/models.fr.png)

Ouvrez le manuel hors ligne avec **F1** ou **Réglages → Manuel utilisateur (F1)**.
Depuis une copie locale, ouvrez le fichier HTML dans un navigateur et gardez le
dossier `DocData` à côté.
[Trouver votre premier modèle](Documentation/Documentation.html#/fr/overview/first-scan) ·
[Résoudre un problème](Documentation/Documentation.html#/fr/troubleshoot/missing)

## Ce qu'il fait

- **Il retrouve les modèles déjà présents.** Le cache Hugging Face et les dépôts locaux
  d'Ollama et de LM Studio sont lus automatiquement ; ajoutez n'importe quel autre dossier
  (ComfyUI, un disque de modèles) pour le surveiller aussi.
- **Il comprend ce qu'est chaque fichier.** Modèles de langage, diffusion d'images et de
  vidéos, audio, embeddings, LoRA, VAE, ControlNet, encodeurs de texte, upscalers. Les
  en-têtes GGUF et safetensors sont lus (architecture, quantification, longueur de contexte,
  modèle de base) ; un dossier Diffusers, Transformers ou MLX compte pour un modèle. Les
  poids ne sont jamais chargés et les fichiers pickle ne sont jamais ouverts. La détection
  fait au mieux : corrigez-la à la main et votre choix est conservé.
- **Il répond aux applications.** « Où est `sd_xl_base_1.0` ? » renvoie le chemin du fichier
  installé, à partir d'un nom, d'un nom de fichier, d'un dépôt, d'un SHA-256 ou d'un
  identifiant.
- **Il gère les fichiers.** Étiquettes, notes et favoris ; doublons et place qu'ils
  gaspillent ; déplacement d'un modèle vers un autre disque ; lien physique ou symbolique
  pour le rendre visible dans le dossier d'une autre application, sans le copier.
- **Il installe des modèles.** Depuis un dépôt Hugging Face ou une adresse HTTPS, avec
  progression, reprise et vérification du SHA-256.
- **Il partage une seule installation entre les applications.** Plusieurs programmes qui
  demandent le même modèle au même moment obtiennent un seul téléchargement et une seule
  copie ; une demande envoyée deux fois n'a qu'un effet.
- **Il connaît les modèles complets.** Un modèle fait de plusieurs fichiers (poids, fragments,
  configuration, tokenizer, manifeste) n'est annoncé prêt que lorsque chaque fichier
  obligatoire est présent et contrôlé. Une application peut aussi enregistrer, là où il se
  trouve, un modèle qu'elle a téléchargé elle-même.
- **Il fonctionne avec les assistants IA.** Chaque opération est aussi un outil MCP.

CyModelHub ne supprime jamais un fichier de modèle. Il n'écrit que dans les emplacements que
vous avez enregistrés.

## Les composants

| Programme | Rôle |
| --- | --- |
| `CyModelHubService` | Le service local qui possède le catalogue. Un par utilisateur, démarré à la demande, joignable uniquement sur la boucle locale, avec un jeton d'accès. |
| `CyModelHub` | L'application de bureau ([CyUI](https://github.com/MrMybal/CyUI)), en français et en anglais. Elle utilise la même bibliothèque cliente que tout autre programme. |
| `CyModelHub::Client` | La bibliothèque C++ qu'une application lie pour retrouver et gérer les modèles. |
| `CyModelHubMcp` | Serveur MCP stdio pour les clients IA qui lancent une commande. Le service expose aussi MCP en HTTP. |
| `CyModelHubCli` | Accès en ligne de commande pour les scripts et les vérifications rapides. |

## L'utiliser depuis votre application (C++)

```cmake
add_subdirectory(external/CyModelHub)   # intégré, seul le client est compilé
target_link_libraries(my_app PRIVATE CyModelHub::Client)
```

```cpp
#include <cymodelhub/client.hpp>

cymodelhub::Client hub;                                   // démarre le service au besoin
if (auto model = hub.resolve("sd_xl_base_1.0", "model", "image"))
    load(model->path);                                    // déjà installé : on l'utilise
else
    hub.invoke("install_start", {{"repository", "stabilityai/stable-diffusion-xl-base-1.0"},
                                 {"file", "sd_xl_base_1.0.safetensors"}});

cymodelhub::Query loras;                                  // les LoRA faits pour SDXL
loras.type = "lora";
loras.architecture = "sdxl";
for (const auto& lora : hub.list(loras)) show(lora.name, lora.path);
```

La bibliothèque est sous licence MIT, demande C++20 et est autonome : elle utilise la
bibliothèque standard C++, le système d'exploitation et la copie de
[nlohmann/json](https://github.com/nlohmann/json) (MIT) rangée dans `third_party`. L'ajouter à
votre projet ne télécharge rien. Si votre projet définit déjà la cible
`nlohmann_json::nlohmann_json` avant d'ajouter CyModelHub, c'est cette copie qui est utilisée.
Un exemple complet se trouve dans [examples/client](examples/client). Le service est cherché
via `CYMODELHUB_SERVICE`, à côté de votre programme, ou là où il a tourné la dernière fois.

### Un modèle précis

`resolve()` trouve le nom le plus proche, ce qui convient à une personne. Une application qui a
besoin d'un modèle précis utilise le parcours strict : elle dit quel modèle, ce qu'il doit être
et quels fichiers elle ouvre, et reçoit une réponse explicite au lieu d'un modèle ressemblant.

```cpp
cymodelhub::Requirement need;
need.repository = "org/name";
need.revision   = "<commit>";
need.files      = {{"model.gguf", 4368439584, "<sha256>"}};

auto found = hub.check(need);
if (found.ready())
    load(found.entry);                          // le fichier partagé : ne jamais le copier
else if (found.status == cymodelhub::Availability::absent ||
         found.status == cymodelhub::Availability::installing)
    load(hub.wait(hub.install(request)).path);  // rejoint une installation déjà en cours
else
    report(found.status_name, found.reasons);   // incomplet, invalide, incompatible, ambigu...
```

Le guide [Intégration d'une application](docs/INTEGRATION.fr.md) décrit tout le parcours :
résolution stricte, modèles complets, rejoindre une installation, enregistrer un modèle que
l'application a téléchargé, demandes qui peuvent être envoyées deux fois, et le sens de chaque
réponse. [examples/client/ensure_model.cpp](examples/client/ensure_model.cpp) est ce parcours
sous forme de programme.

N'importe quel langage peut parler directement au service : lisez `service.json` dans le
dossier de données de CyModelHub (`url`, `token`), puis `POST <url>/v1` avec
`Authorization: Bearer <token>` et
`{"method":"invoke","name":"models_resolve","arguments":{"query":"..."}}`.
[Toutes les opérations](docs/API.md) (en anglais).

## L'utiliser depuis un assistant IA (MCP)

**Réglages → Profil d’accès MCP** contrôle l’authentification et le droit des assistants
de modifier le catalogue. **Copier la configuration MCP** inclut le jeton si le profil
l’exige. Pour un client qui lance une commande, indiquez-lui `CyModelHubMcp` :

```json
{ "mcpServers": { "cymodelhub": { "command": "/chemin/vers/CyModelHubMcp" } } }
```

L'assistant découvre les catégories et fonctions avec `cy_tools_search`, charge les
schémas choisis avec `cy_tools_describe`, puis appelle `models.list`, `models.resolve`,
`install.start` et les autres [opérations](docs/API.md) via `cy_tools_call`.
Le [guide MCP](docs/MCP.fr.md) décrit le grep natif, Code Mode embarqué facultatif
et la documentation à la demande. Les noms CLI/C++ gardent leurs soulignés.

## Ligne de commande

```sh
CyModelHubCli list --type lora          # les LoRA installés
CyModelHubCli where sd_xl_base_1.0      # chemin de la meilleure correspondance installée
CyModelHubCli add-root /data/models     # surveiller un dossier
CyModelHubCli install TheOrg/Model-GGUF model.Q4_K_M.gguf
```

## Langues

Le texte de l'interface est en anglais dans le code et traduit par de simples fichiers JSON
dans [locales](locales). Pour ajouter une langue, copiez `fr.json`, traduisez les valeurs et
déposez le fichier à côté des autres : il apparaît dans **Réglages → Langue**.
`python scripts/check_locales.py` liste les entrées manquantes.

---

## Installer sous Windows

Téléchargez le setup Windows x64 hors ligne de la [dernière version](https://github.com/MrMybal/CyModelHub/releases/latest).

Le dossier personnel proposé est `%LOCALAPPDATA%\Programs\CyModelHub` sous Windows
et `~/.local/opt/CyModelHub` pour le .run Linux. Le setup permet de choisir un autre
dossier accessible en écriture. Le paquet Debian conserve son chemin géré `/opt/com.cyberalien.cymodelhub`.

Pour une ancienne installation Inno Setup, terminez les tâches, quittez l’application
et arrêtez son service. Sauvegardez `%LOCALAPPDATA%\CyModelHub` et tout dossier `--data`
personnalisé hors du dossier du programme. Si la destination choisie est occupée,
utilisez la désinstallation vérifiée de l’ancienne installation en conservant les données,
puis vérifiez que la destination est disponible avant le setup hors ligne. Ne supprimez
pas de fichiers utilisateur non identifiés pour la libérer. Réutilisez le même dossier
de données et vérifiez le catalogue après installation.

Une installation gérée dans `CyModelHub-CyInstaller` conserve son emplacement ;
les mises à jour ne la déplacent pas et le repaquetage de la même 0.1.4 ne déclenche pas
de montée de version automatique. Pour changer son emplacement, désactivez le lancement
à l’ouverture de session Windows, terminez les tâches, quittez l’application, lancez
`CyModelHubCli stop-for-update` fourni avec elle et sauvegardez les données hors des deux
dossiers de programme. Notez le canal de mise à jour et tout argument `--data`.
Utilisez la désinstallation standard CyInstaller **sans option clean/purge**, puis le
setup corrigé dans le dossier `CyModelHub` disponible ou une destination personnalisée.
Réutilisez les mêmes données, rétablissez le canal via les réglages CyInstaller,
vérifiez catalogue et préférences, puis réactivez le lancement à l’ouverture de session
si souhaité. Conservez le périmètre personnel, l’identité et le mode de confiance GitHub.
Ne renommez pas un dossier installé et ne modifiez pas ses reçus ou son registre.
Les copies portables gérées conservent leur déplacement pris en charge distinct.

Pour les versions suivantes, ouvrez **Réglages → Mises à jour de l’application → Vérifier
les mises à jour**. CyInstaller affiche les notes, vérifie les téléchargements HTTPS par SHA-256, puis relance
CyModelHub. Vous pouvez fermer cette fenêtre et reprendre la mise à jour plus tard. Si le
moteur manque, utilisez un setup hors ligne de confiance pour réparer l’installation.

À partir de la 0.1.2, CyModelHub démarre par défaut près de l’horloge à l’ouverture
de votre session Windows. Vous pouvez désactiver ce comportement dans les **Réglages**.

## Linux et téléchargements portables

Toutes les distributions figurent dans la [release 0.1.5](https://github.com/MrMybal/CyModelHub/releases/tag/v0.1.5) :

| Plateforme | Installateur | Archive portable |
| --- | --- | --- |
| Windows x64 | [.exe hors ligne](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-win-x64-setup.exe) | [ZIP portable](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-win-x64-portable.zip) |
| Linux x64 (Ubuntu 24.04+) | [.run](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-linux-x64-setup.run) · [.deb](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-linux-x64.deb) | [ZIP portable](https://github.com/MrMybal/CyModelHub/releases/download/v0.1.5/CyModelHub-0.1.5-linux-x64-portable.zip) |

Installer le paquet avec `sudo apt install ./CyModelHub-0.1.5-linux-x64.deb`.
Aucun dépôt APT éditeur n’est ajouté. Les binaires Linux nécessitent glibc 2.39+,
libstdc++ GCC 13+, libcurl et un affichage de bureau ; les autres distributions ne sont pas vérifiées.

Extraire le `*-portable.zip` complet et lancer CyModelHub. Catalogue, réglages et stockage
local des modèles restent dans `UserData/data`. Conserver `UserData` et `_cyinstall` avec la
copie lors d’un déplacement. Les Réglages ou `CyInstallerUpdate` mettent à jour cette copie.
Les `*-portable-payload.zip` servent au moteur de mise à jour. Les anciens ZIP utilisaient
le dossier utilisateur normal : sauvegarder puis transférer explicitement les données utiles
vers `UserData/data`, ancien service arrêté. Les chemins des modèles sont conservés ; les
modèles extérieurs restent à leur emplacement. Le mode portable n’inscrit pas automatiquement
l’application au démarrage Windows. Les modèles dans `UserData/data/models` suivent la copie
avec leurs identifiants, tags et notes ; les emplacements extérieurs conservent leurs chemins.

Les mises à jour utilisent GitHub public, HTTPS et SHA-256, sans signature cryptographique de
release. Une copie interne 0.1.3 ayant adopté Ed25519 nécessite la migration manuelle hors
ligne décrite dans les [notes de version](VERSION.fr.md) : son updater refuse le recul de confiance.


Pour une copie interne Ed25519 **installée**, utilisez d’abord sa désinstallation standard
en conservant les données, puis le nouveau setup hors ligne : l’ancien enregistrement est
ainsi retiré proprement. Ne modifiez pas les fichiers de confiance à la main. Pour une
copie portable gérée, extrayez la nouvelle archive complète dans un dossier distinct et
transférez explicitement les données sauvegardées.

Avant de déplacer une copie, terminez ses tâches, quittez l’application, puis arrêtez son
service avec `.\CyModelHubCli.exe stop-for-update` (Windows) ou `./CyModelHubCli stop-for-update` (Linux).

## Compilation

```powershell
./scripts/build.ps1        # Windows : service, client, CLI, relais MCP, application, tests
```

Les [instructions pour Windows, Linux et macOS](BUILD.md) expliquent comment utiliser le
CMake livré avec Visual Studio s’il est absent de votre `PATH`.

---

## Licence

Copyright (c) 2026 Cyberalien.

- **Le service, l'application de bureau, l'outil en ligne de commande et le relais MCP** sont
  distribués sous licence [GPL-3.0-only](LICENSE).
- **La bibliothèque cliente** — `include/cymodelhub/client.hpp`, `src/client.cpp`,
  `src/platform.*`, le fichier `CMakeLists.txt` à la racine et `examples/client` — est distribuée sous licence
  [MIT](LICENSE-MIT). Toute application, libre ou propriétaire, peut la lier selon les
  termes de la licence MIT ; elle joint le service comme un programme distinct, en HTTP local.
  Elle inclut nlohmann/json (`third_party/nlohmann`, MIT). Conservez les deux mentions de
  copyright et de permission dans votre distribution.

### Composants tiers

La compilation de l’application de bureau copie les notices de ses dépendances dans `licenses/`.
La notice du lecteur hors ligne se trouve dans `Documentation/DocData/`.

| Composant | Licence | Utilisation |
| --- | --- | --- |
| [CyUI](https://github.com/MrMybal/CyUI) | [MIT](https://github.com/MrMybal/CyUI/blob/1e9ed1f5fb6981fb54644184766c44a3cb93691e/LICENSE) | Composants de l’interface de bureau |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT](https://github.com/ocornut/imgui/blob/master/LICENSE.txt) | Interface en mode immédiat et intégration SDL3 |
| [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) | [OFL-1.1](https://github.com/JetBrains/JetBrainsMono/blob/master/OFL.txt) | Police à chasse fixe fournie par CyUI |
| [SDL3](https://github.com/libsdl-org/SDL) | [Zlib](https://github.com/libsdl-org/SDL/blob/683181b47cfabd293e3ea409f838915b8297a4fd/LICENSE.txt) | Fenêtre, entrées et rendu de l’application |
| [CyMCPSDK 0.8.0](https://github.com/MrMybal/CyMCPSDK) | [MIT](https://github.com/MrMybal/CyMCPSDK/blob/721df76c33e49d7d7b05bb55dc388e2b2207184b/LICENSE) | HTTP local, téléchargements, découverte MCP, grep natif et Code Mode facultatif |
| [QuickJS-NG 0.18.0](https://github.com/quickjs-ng/quickjs) | MIT | Interpréteur embarqué facultatif pour Code Mode |
| [libcurl](https://curl.se/) | curl | Client HTTP et téléchargements du SDK |
| [CyInsightLib 0.1.1](https://github.com/MrMybal/CyInsightLib) | MIT | Runtime partagé facultatif de traces |
| [nlohmann/json](https://github.com/nlohmann/json) | [MIT](third_party/nlohmann/LICENSE.MIT) | Types JSON et sérialisation ; copie dans `third_party/nlohmann` |
| [cpp-httplib](https://github.com/yhirose/cpp-httplib) | [MIT](https://github.com/yhirose/cpp-httplib/blob/master/LICENSE) | Serveur HTTP local du service, via CyMCPSDK |
| [PicoSHA2](https://github.com/okdshin/PicoSHA2) | [MIT](https://github.com/okdshin/PicoSHA2/blob/master/LICENSE) | Vérification SHA-256 |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f81) | [MIT](Documentation/DocData/CyDoc.LICENSE.txt) | Génération et lecture du manuel hors ligne |
| [CyInstaller](https://github.com/MrMybal/CyInstaller) | [MIT](.cyinstaller/CyInstaller-MIT.txt) | Installation Windows/Linux et mises à jour GitHub |
| Bibliothèques d’exécution Microsoft Visual C++ | [Conditions de redistribution Microsoft](https://learn.microsoft.com/fr-fr/cpp/windows/redistributing-visual-cpp-files?view=msvc-170) | DLL x64 fournies avec l’installateur Windows |
