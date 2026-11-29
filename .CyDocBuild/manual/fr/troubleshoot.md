---
id: troubleshoot
title: Dépanner CyModelHub
description: Retrouvez les modèles manquants, rétablissez l’accès au service ou corrigez un échec de téléchargement.
section: Aide
parent: overview
order: 50
previous: integrate#cli
next:
sourceRevision: 2
# SPDX-License-Identifier: GPL-3.0-only
---

## Un modèle manque {#missing}

1. Effacez la recherche et les filtres de catégories, puis cherchez le nom du fichier.
2. Vérifiez que le disque est monté et le dossier activé dans **Emplacements**.
   Appuyez sur **F5** et attendez la fin de l’analyse dans **Activité**.
3. Si vous aviez enregistré le fichier manuellement avant de le déplacer, ajoutez son
   nouveau chemin et oubliez l’ancienne fiche. Une analyse peut le retrouver dans un dossier surveillé.

Sélectionnez le résultat et vérifiez son chemin sous **Fichier**.

## L’application ne joint pas le service {#service}

1. Lancez `CyModelHubCli status` depuis le dossier d’installation. Si vous utilisez
   `--data`, indiquez le même dossier à l’outil en ligne de commande et à l’application.
2. Vérifiez que l’exécutable du service se trouve à côté du client ou que
   `CYMODELHUB_SERVICE` pointe vers cet exécutable.
3. Lorsque les tâches actives sont terminées, lancez `CyModelHubCli stop` pour le
   même dossier de données, puis rouvrez l’application. Relancez `status` pour
   vérifier que l’accès au service est rétabli.

## Un téléchargement échoue {#download-error}

Ouvrez **Activité** et lisez l’erreur avant de relancer le téléchargement.

| Symptôme | À vérifier |
| --- | --- |
| Accès refusé ou `ProviderAccessRequired` | Pour un fichier Hugging Face à accès restreint, vérifiez les droits du compte et le jeton utilisé pour le téléchargement. |
| Fichier introuvable ou erreur de destination | Vérifiez le chemin exact dans le dépôt ou l’URL HTTPS directe, l’espace libre et les droits d’écriture dans la destination enregistrée. |
| SHA-256 différent | Comparez le SHA-256 saisi avec la valeur publiée pour ce fichier précis. |

Après correction, relancez le téléchargement depuis [**Installer…**](doc:install#download).
La tâche doit se terminer dans **Activité** et le modèle doit apparaître dans le catalogue.

## Le manuel hors ligne ne s’ouvre pas {#offline}

Gardez `Documentation.html` et le dossier `DocData` complet dans le même dossier
`Documentation`. Ouvrez le fichier HTML depuis le disque dans un navigateur
où JavaScript est activé. Le contenu et le choix de la langue doivent apparaître
sans connexion réseau.
