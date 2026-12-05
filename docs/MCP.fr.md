<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Intégration MCP

CyModelHub utilise CyMCPSDK 0.8.0, épinglé à la révision
`721df76c33e49d7d7b05bb55dc388e2b2207184b` : la version 0.8.0 et son correctif
amont des délais HTTP sous charge parallèle. Le correctif local 0.7.2 est retiré.
Le client MIT reste autonome et ne dépend pas du SDK.

## Connexion et migration

Configurez la connexion MCP native de votre agent : lancement de `CyModelHubMcp`
en stdio, ou adresse `/mcp` du service avec les identifiants du profil choisi.
`CyModelHubMcp --config` affiche la configuration HTTP réelle ; gardez-la privée
si elle contient un jeton. Le relais utilise `CyModelHub::Client` pour chaque appel
au catalogue. Le CLI CyModelHub reste un client pour les scripts. Aucun adaptateur
de fournisseur IA ni basculement automatique vers une connexion non prise en charge
n'est ajouté.

```json
{"mcpServers":{"cymodelhub":{"command":"/chemin/CyModelHubMcp","args":["--data","/chemin/donnees"]}}}
```

HTTP et stdio exposent cinq outils : `cy_tools_search`, `cy_tools_describe`,
`cy_tools_call`, `cy_resources_read`, `cy_resources_grep`. Code Mode ajoute
facultativement `cy_tools_execute`. Le premier souligné du nom de service devient
un point en MCP : `models_list` → `models.list`, `install_start` → `install.start`,
`models_link_remove` → `models.link_remove`. L'API du service, les noms CLI/C++,
les schémas, descriptions et règles d'idempotence sont conservés.
Les opérations réservées à l'application authentifiée `mcp_access_get`,
`mcp_access_set` et `hub_shutdown` restent inaccessibles aux assistants.

## Découverte et grep natif

Arguments des outils de découverte, de description et d'appel :

```json
{"view":"categories"}
{"category":"models","query":"installed"}
{"name":"models.list"}
{"name":"models.list","arguments":{"limit":100},"grep":{"text":"ready","ignore_case":true,"limit":2,"context_lines":1}}
```

Les deux premiers objets vont à `cy_tools_search`, le troisième à
`cy_tools_describe`, le dernier à `cy_tools_call`. Les catégories contiennent
leurs comptes de fonctions et les totaux filtrés. Les descriptions complètes sont
recherchables ; les résumés n'incluent pas les schémas. Pour les pages de 20
fonctions ou catégories, recopiez les filtres et ajoutez `cursor:nextCursor`.

Le grep littéral appartient au SDK et ne lance aucun exécutable. La commande est
exécutée une fois ; son résultat complet est conservé comme ressource privée.
Seules les lignes correspondantes sont transmises. Les chaînes sont du texte brut ;
les autres résultats deviennent du JSON indenté. La casse est repliée en ASCII.
La limite va de 1 à 100 correspondances et le contexte de 0 à 5 lignes.
Continuez avec `cy_resources_grep` sans rappeler la commande :

```json
{"uri":"URI_RETOURNE","text":"ready","ignore_case":true,"limit":2,"context_lines":1,"cursor":"CURSEUR_RETOURNE"}
```

Conservez toutes les options. Une dernière page vide est possible. Les résultats
appartiennent au principal du transport et expirent après cinq minutes ; les
curseurs après 60 secondes. Le stockage mémoire est limité à 64 Mio/128 résultats,
avec des morceaux de 32 Kio. `cy_resources_read` donne accès aux manifestes et
morceaux. `ResultFilterFailed` signifie que la commande est déjà terminée : ne
rejouez pas une écriture pour récupérer sa sortie.

## Configuration

Les deux transports lisent `<data>/mcp-gateway.json` au démarrage. Sans ce fichier,
Code Mode et l'index documentaire sont activés. Un binaire compilé sans le module
Code Mode utilise ToolGateway par défaut et conserve la documentation activée. Après modification, redémarrez
le service et les relais. Une configuration invalide produit une erreur explicite.

```json
{"codeMode":true,"documentation":{"enabled":true}}
```

Pour désactiver une capacité, utilisez `codeMode:false` et/ou
`documentation.enabled:false`. Les choix explicites existants sont conservés lors
de la mise à jour ; aucun fichier de configuration n’est réécrit.

`codeMode:true` (par défaut) nécessite `CYMODELHUB_CODE_MODE=ON` (également par
défaut à la compilation), qui active
`CYMCP_BUILD_CODE_MODE=ON` et lie `CyMCP::CodeMode`. Avec `false`, ce même binaire
utilise ToolGateway. Un binaire sans le module fonctionne aussi et refuse
explicitement l'activation de Code Mode. QuickJS-NG 0.18.0 est lié statiquement,
dans le processus hôte. Chaque appel crée sa VM, sans Node.js, shell, processus
auxiliaire ni accès implicite aux fichiers, au réseau ou à l'environnement.

Exemple pour `cy_tools_execute` :

```json
{"code":"const s = await tools.call('hub.status'); const r = await tools.call('roots.list'); return {models:s.models, roots:r.roots.length};"}
```

La réponse contient `result` et le nombre d'appels natifs terminés `calls`, ou une
ressource privée si elle est volumineuse. `tools.search`, `tools.describe`,
`tools.call`, `resources.read` et `resources.grep` utilisent les registres et droits
d'origine. `tools.call(nom,args,{grep:{...}})` filtre avant le transfert dans la VM.
Limites par défaut : 64 Mio de mémoire, 256 Kio de pile, cinq secondes de temps
JavaScript actif, 1 Mio de source, 16 Mio par transfert JSON, 64 appels en attente
et un worker natif. Un échec ne revient pas sur les effets déjà réalisés et ne
les rejoue pas. L'annulation est coopérative ; les tâches en arrière-plan gardent
leur propre opération d'annulation.

## Documentation facultative

`documentation.enabled:true` (par défaut) sans `entries` expose le guide IA fourni, la référence
des opérations et le guide d'intégration comme ressources Markdown lisibles, ainsi
qu'un lien vers le lecteur CyDoc local complet. Aucun contenu n'est lu au démarrage
ou par `view:"documentation"` ; seuls les attributs des fichiers enregistrés sont lus.

Une liste `entries` remplace les valeurs par défaut. Chaque entrée demande `id`,
`title`, `uri`. Les champs facultatifs sont `kind` (`ai`/`app`), `format`,
`mimeType`, `description`, `language`, `version` et `resourcePath`, réservé à la
configuration de l'hôte. Un chemin relatif part du dossier du fichier de
configuration. Un chemin absolu est accepté dans cette configuration uniquement.
Les fichiers font au plus 4 Mio ; leur instantané est chargé à la première lecture.
Gardez-les stables avant celle-ci ; les octets capturés restent ensuite immuables.

```json
{"documentation":{"enabled":true,"entries":[
  {"id":"ai","title":"Guide IA","uri":"cymodelhub://documentation/ai","kind":"ai","format":"markdown","mimeType":"text/markdown","resourcePath":"guide.md"},
  {"id":"manuel","title":"Manuel complet","uri":"https://docs.example/manual.html#/fr/overview","format":"cydoc"},
  {"id":"api","title":"Spécification API","uri":"https://docs.example/openapi.json","format":"openapi"}
]}}
```

L'index accepte CyDoc, Markdown, HTML, PDF, OpenAPI et les étiquettes de formats
personnalisées. Il ne convertit aucun format et ne télécharge aucun lien.
Seul `resourcePath` enregistre explicitement une ressource lisible. Les formats
binaires, comme PDF, demandent un lecteur adapté ; les ressources textuelles
enregistrées doivent être en UTF-8. N'incluez aucun identifiant dans les liens.

```json
{"view":"documentation","kind":"ai"}
{"uri":"cymodelhub://documentation/ai"}
```

Le premier objet va à `cy_tools_search`, le second à `cy_resources_read`.
Les droits de lecture et la propriété des résultats sont contrôlés par le registre
de ressources commun au gateway et au serveur MCP.

## CyInsight et plateformes

`CYMODELHUB_INSIGHT=ON` active `CYMCP_ENABLE_INSIGHT` et la politique commune
`CyMCP::Insight`. Le SDK épingle CyInsightLib 0.1.1 à sa révision publiée
`bc844721f2c1be0d037cc506be4f7d0d921329a4`. Il accepte une cible partagée fournie
par l'hôte, un package installé ou une copie locale explicite via FetchContent.
Le service et le relais possèdent chacun une session commune à leur processus.
Pour capturer, donnez à `CYMODELHUB_SERVICE_TRACE_FILE` et/ou
`CYMODELHUB_MCP_TRACE_FILE` des chemins `.cytrace` distincts, dans des dossiers
existants et accessibles en écriture. Ces variables séparées évitent aussi que le
relais et son service démarré automatiquement ouvrent le même fichier. La session survit
aux objets SDK et aux workers. Sans cette variable, aucune capture ne démarre.
Les noms de traces sont statiques ; arguments, scripts, liens, résultats,
identifiants et erreurs dynamiques ne sont jamais copiés dans les événements.
Déployez le runtime partagé unique et sa notice MIT avec les binaires instrumentés.

La version 0.1.5 est compilée et testée localement sous Windows x64 (MSVC 19.40)
et Ubuntu 24.04 x64 via WSL (GCC 13.3). Le démarrage de l’application Linux est
vérifié sous Xvfb. macOS reste non vérifié. Linux/macOS demandent les fichiers
de développement libcurl.
Core et CodeMode du SDK prennent en charge Android, mais le service, l'application
de bureau et le transport MCP natif de CyModelHub ne ciblent pas Android.
Activer l'interpréteur ne réalise pas ce portage.
