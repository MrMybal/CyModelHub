---
id: install
title: Télécharger un modèle
description: Téléchargez depuis Hugging Face ou une adresse HTTPS directe et suivez la tâche dans Activité.
section: Catalogue
parent: library
order: 30
previous: organize#classification
next: integrate#cli
sourceRevision: 2
# SPDX-License-Identifier: GPL-3.0-only
---

## Lancer un téléchargement {#download}

Suivez ce parcours pour télécharger un fichier de modèle. Préparez les informations
sur sa source et vérifiez l’espace libre sur le disque de destination.

```steps
{
  "items": [
    {
      "title": "Choisir la source",
      "body": "Ouvrez **Installer…**. Pour **Hugging Face**, indiquez le dépôt au format `propriétaire/nom` et le chemin exact du fichier dans le dépôt. Pour **Adresse**, indiquez l’URL HTTPS directe.",
      "troubleshooting": "Pour un dépôt Hugging Face à accès restreint, acceptez ses conditions sur le site et saisissez un jeton Hugging Face autorisé."
    },
    {
      "title": "Choisir la destination du fichier",
      "body": "Choisissez le dossier de stockage de CyModelHub ou un autre [emplacement enregistré](doc:library#locations). Pour une URL directe, saisissez le SHA-256 de l’éditeur s’il est disponible afin que CyModelHub vérifie le fichier téléchargé."
    },
    {
      "title": "Lancer le téléchargement",
      "body": "Cliquez sur **Télécharger**, puis ouvrez **Activité**.",
      "result": "Le téléchargement apparaît comme une tâche. Une fois terminé, le modèle devient disponible dans le catalogue.",
      "troubleshooting": "Lisez l’erreur dans **Activité** et suivez les [vérifications de téléchargement](doc:troubleshoot#download-error)."
    }
  ]
}
```

## Suivre le téléchargement {#progress}

Ouvrez **Activité** pour suivre la progression et consulter les erreurs. Utilisez le bouton
d’annulation pour arrêter un téléchargement en cours. CyModelHub peut reprendre depuis
un fichier partiel lorsque le serveur le permet. Sélectionnez la nouvelle entrée du
catalogue, puis choisissez **Fichier → Copier le chemin** pour utiliser le modèle
téléchargé dans votre moteur.
