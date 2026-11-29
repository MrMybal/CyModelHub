---
id: overview
title: Premiers pas avec CyModelHub
description: Comprenez le catalogue partagé et retrouvez votre premier modèle.
section: Prise en main
order: 0
previous:
next: library#locations
sourceRevision: 13
# SPDX-License-Identifier: GPL-3.0-only
---

CyModelHub tient un catalogue local des modèles d’IA installés sur votre ordinateur.
Enregistrez ou téléchargez un modèle une fois, puis utilisez son chemin dans les
applications qui prennent en charge son format. L’application de bureau, les scripts
et les autres applications interrogent le même service.

```diagram
{
  "type": "flow",
  "title": "Comment un modèle est partagé",
  "description": "CyModelHub indexe les fichiers de vos emplacements. Les applications demandent leur chemin au service local et ouvrent elles-mêmes les fichiers.",
  "nodes": [
    {
      "id": "locations",
      "label": "Dossiers de modèles",
      "x": 48,
      "y": 10
    },
    {
      "id": "service",
      "label": "Service CyModelHub",
      "x": 48,
      "y": 110
    },
    {
      "id": "apps",
      "label": "Vos applications",
      "x": 48,
      "y": 210
    }
  ],
  "edges": [
    {
      "from": "locations",
      "to": "service",
      "label": "Indexer les fichiers"
    },
    {
      "from": "service",
      "to": "apps",
      "label": "Fournir les chemins"
    }
  ]
}
```

## Ouvrir CyModelHub {#start}

Sous Windows, conservez les fichiers installés ensemble et lancez `CyModelHub.exe`.
L’application démarre le service au besoin. Windows x64 et Ubuntu 24.04 x64 via WSL sont
compilés et testés. Captures Linux sous Xvfb ; macOS reste non vérifié.

Sous Windows, faites glisser la barre de titre intégrée pour déplacer la fenêtre.
Faites glisser ses bords ou ses coins pour la redimensionner. Les boutons en haut à
droite permettent de la réduire, de l’agrandir ou de la restaurer, et de la fermer.

Cliquez sur l’icône CyModelHub près de l’horloge, puis sur **Réglages**.
La croix masque la fenêtre. Choisissez **Ouvrir CyModelHub** pour la réafficher ou
**Quitter CyModelHub** pour fermer l’application de bureau et arrêter son service local.
Si une tâche est en cours, attendez qu’elle se termine avant de quitter.

CyModelHub démarre près de l’horloge par défaut à l’ouverture de votre session Windows.
Pour désactiver ce comportement, ouvrez les **Réglages** et décochez **Démarrer dans
la zone de notification à l’ouverture de la session Windows**. Les mises à jour
conservent votre choix.

Appuyez sur **F1** ou choisissez **Réglages → Manuel utilisateur (F1)** pour ouvrir ce manuel.
Depuis une copie locale du dépôt ou du dossier installé, vous pouvez aussi ouvrir
`Documentation/Documentation.html` directement. Laissez le dossier `DocData` à côté du fichier.

## Trouver votre premier modèle {#first-scan}

Il vous faut un fichier de modèle ou un dossier de pipeline pris en charge, sur
un disque accessible. Si votre bibliothèque est vide, [téléchargez un modèle](doc:install#download).

```steps
{
  "items": [
    {
      "title": "Vérifier les emplacements détectés",
      "body": "Ouvrez **Emplacements** et cherchez le dossier qui contient vos modèles.",
      "result": "La liste affiche les bibliothèques détectées et les dossiers que vous avez déjà enregistrés."
    },
    {
      "title": "Enregistrer un dossier ou un modèle au besoin",
      "body": "Choisissez **Ajouter… → Surveiller ce dossier** pour cataloguer une bibliothèque, ou **Ajouter ce modèle** pour un seul fichier ou dossier de pipeline.",
      "result": "Un dossier surveillé apparaît dans **Emplacements**. Vous pouvez suivre son analyse dans **Activité**.",
      "troubleshooting": "Si le dossier se trouve sur un autre disque, [vérifiez que le disque est monté](doc:troubleshoot#missing)."
    },
    {
      "title": "Trouver la fiche et copier le chemin",
      "body": "Cliquez sur **Analyser** ou appuyez sur **F5** pour actualiser le catalogue. Cherchez un modèle, sélectionnez-le, puis choisissez **Fichier → Copier le chemin** dans sa fiche.",
      "result": "Vous pouvez coller le chemin complet dans une application qui prend en charge le format du modèle.",
      "troubleshooting": "Effacez la recherche et les filtres, ou [vérifiez l’emplacement du modèle](doc:troubleshoot#missing)."
    }
  ]
}
```

```image
{"id":"model-list","src":"assets/models.fr.png","alt":"Catalogue CyModelHub avec la liste des modèles et la fiche du modèle sélectionné","controls":"minimal"}
```

## Continuer {#next}

- [Trouver et enregistrer des modèles installés](doc:library#locations)
- [Classer, déplacer et partager des modèles](doc:organize#classification)
- [Télécharger un modèle](doc:install#download)
- [Connecter des scripts, des applications et des assistants](doc:integrate#cli)
- [Dépanner le catalogue ou le service](doc:troubleshoot#missing)

## Installer et mettre à jour l’application {#app-updates}

Ouvrez **Réglages → Mises à jour de l’application → Vérifier les mises à jour**.
CyInstaller affiche les notes de version et vérifie les téléchargements HTTPS par SHA-256.
Cette release utilise le mode GitHub, sans signature cryptographique. Attendez la
fin des tâches avant d’accepter. CyModelHub arrête son service local, puis CyInstaller
remplace les fichiers et relance l’application. Vous pouvez fermer cette fenêtre et
continuer à utiliser la version actuelle.

### Dossier d’installation {#installation-folder}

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

Si le moteur manque, utilisez un setup hors ligne de confiance pour réparer ou mettre à
jour l’installation. Avant de désinstaller, désactivez le démarrage à l’ouverture de
session dans les réglages, puis quittez CyModelHub depuis la zone de notification.
La désinstallation standard conserve le catalogue et les réglages.

### Linux et copies portables {#portable}

Téléchargez le setup Windows, le .run/.deb Linux ou le `*-portable.zip` complet dans
[la release publique](https://github.com/MrMybal/CyModelHub/releases/latest).
Les binaires Linux nécessitent des bibliothèques compatibles Ubuntu 24.04 (glibc 2.39+,
libstdc++ GCC 13, libcurl) et un affichage de bureau. Installez le .deb avec
`sudo apt install ./CyModelHub-0.1.4-linux-x64.deb` ; aucun dépôt APT éditeur n’est ajouté.

Une copie portable conserve catalogue, réglages et modèles locaux dans `UserData/data`.
Gardez `UserData` et `_cyinstall` avec elle lors d’un déplacement. Utilisez **Réglages → Mises à jour
de l’application** ou `CyInstallerUpdate` embarqué. Les ZIP payload portables servent à l’updater ;
pour commencer, extrayez le ZIP portable complet. Les chemins des modèles restent inchangés.
Pour un ancien ZIP simple, arrêtez son service, sauvegardez le dossier utilisateur normal et
copiez explicitement les données utiles dans le nouveau dossier portable. Gardez la sauvegarde.

Une copie interne 0.1.3 ayant adopté Ed25519 refuse le mode GitHub par une mise à jour ordinaire.
Fermez son application et son service, sauvegardez les données, puis utilisez le setup hors ligne
de confiance dans un dossier vide distinct en réutilisant les mêmes données. Vérifiez avant de retirer l’ancienne copie.

Pour une copie Ed25519 installée, utilisez d’abord sa désinstallation standard en conservant
les données, puis le nouveau setup hors ligne. L’ancien enregistrement est ainsi retiré ; ne
contournez pas la politique en modifiant les métadonnées. Pour une copie portable gérée,
utilisez une archive complète distincte et transférez explicitement les données sauvegardées.

Les modèles dans `UserData/data/models` suivent la copie déplacée, avec leurs identifiants,
tags et notes. Les emplacements extérieurs conservent leurs chemins absolus.

Avant de déplacer une copie, terminez ses tâches, quittez l’application, puis exécutez
`CyModelHubCli stop-for-update` fourni avec elle pour arrêter son service en arrière-plan.
