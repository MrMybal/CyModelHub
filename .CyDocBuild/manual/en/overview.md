---
id: overview
title: Get started with CyModelHub
description: Understand the shared catalogue and find your first model.
section: Start here
order: 0
previous:
next: library#locations
revision: 13
# SPDX-License-Identifier: GPL-3.0-only
---

CyModelHub keeps one local catalogue of your installed AI models. Register or
download a model once and use its path in applications that support its format.
The desktop app, scripts and other applications all query the same service.

```diagram
{
  "type": "flow",
  "title": "How a model is shared",
  "description": "CyModelHub indexes the files in your locations. Applications ask the local service for the path and open the files themselves.",
  "nodes": [
    {
      "id": "locations",
      "label": "Model folders",
      "x": 48,
      "y": 10
    },
    {
      "id": "service",
      "label": "CyModelHub service",
      "x": 48,
      "y": 110
    },
    {
      "id": "apps",
      "label": "Your applications",
      "x": 48,
      "y": 210
    }
  ],
  "edges": [
    {
      "from": "locations",
      "to": "service",
      "label": "Index files"
    },
    {
      "from": "service",
      "to": "apps",
      "label": "Return paths"
    }
  ]
}
```

## Open CyModelHub {#start}

With a Windows build, keep the installed files together and launch `CyModelHub.exe`.
The desktop app starts the service as needed. Windows x64 and Ubuntu 24.04 x64 under WSL are built and tested.
Linux desktop checks use Xvfb; macOS remains unverified.

On Windows, drag the integrated title bar to move the window and drag its edges or
corners to resize it. The buttons at the top right minimize, maximize or restore, and
close the window.

On Windows, select the CyModelHub icon near the clock and choose **Settings** to open
the settings directly. The window’s close button hides it. Select **Open CyModelHub**
to bring it back, or **Quit CyModelHub** to close the desktop app and stop its local
service. If a job is running, wait for it to finish before quitting.

CyModelHub starts beside the clock by default when you sign in to Windows. To turn this
off, open **Settings** and disable **Start in the notification area at Windows sign-in**.
Updates keep your choice.

Use **F1** or **Settings → User manual (F1)** to open this manual. From a local copy
of the repository or installed files, you can also open `Documentation/Documentation.html`
directly. Keep its `DocData` folder next to it.

## Find your first model {#first-scan}

You’ll need a supported model file or pipeline folder on a drive you can access.
If you’re starting with an empty library, [download a model](doc:install#download).

```steps
{
  "items": [
    {
      "title": "Check the detected locations",
      "body": "Open **Locations** and look for the folder that contains your models.",
      "result": "The list shows the detected stores and any folders you already registered."
    },
    {
      "title": "Register a folder or a model if needed",
      "body": "Choose **Add… → Watch this folder** to catalogue a library, or **Add this model** for one file or pipeline folder.",
      "result": "A watched folder appears in **Locations**. You can follow its scan in **Activity**.",
      "troubleshooting": "If the folder is on another drive, [check that it is mounted](doc:troubleshoot#missing)."
    },
    {
      "title": "Find the entry and copy its path",
      "body": "Choose **Scan** or press **F5** to refresh. Search for a model, select it, then choose **File → Copy the path** in its details.",
      "result": "You can paste the full path into an application that supports the model’s format.",
      "troubleshooting": "Clear your search and filters or [check the model’s location](doc:troubleshoot#missing)."
    }
  ]
}
```

```image
{"id":"model-list","src":"assets/models.png","alt":"The CyModelHub catalogue with the model list and the selected model’s details","controls":"minimal"}
```

## Choose what to do next {#next}

- [Find and register installed models](doc:library#locations)
- [Organize, move and share models](doc:organize#classification)
- [Download a model](doc:install#download)
- [Connect scripts, clients and assistants](doc:integrate#cli)
- [Troubleshoot the catalogue or service](doc:troubleshoot#missing)

## Install and update the application {#app-updates}

Open **Settings → Application updates → Check for updates**. CyInstaller shows the
release notes and checks HTTPS downloads against SHA-256. This release uses GitHub
mode, without a cryptographic release signature. Finish any running jobs before accepting.
CyModelHub stops its local service, then CyInstaller replaces the files and restarts
the application. Close the update window to keep using your current version.

### Installation folder {#installation-folder}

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

If the installed engine is missing, run a trusted offline setup to repair or update your
installation. Before uninstalling, turn off Windows sign-in launch in Settings and
quit from the notification area. The standard uninstall keeps the catalogue and settings.

### Linux and portable copies {#portable}

Download the Windows installer, Linux .run/.deb, or complete `*-portable.zip` from
[the public release](https://github.com/MrMybal/CyModelHub/releases/latest).
Linux binaries require Ubuntu 24.04-compatible runtime libraries (glibc 2.39+, GCC 13
libstdc++, libcurl) and a desktop display. Install the .deb with `sudo apt install ./CyModelHub-0.1.4-linux-x64.deb`;
no publisher APT repository is added.

A portable copy keeps its catalogue, preferences and model store in `UserData/data`.
Keep `UserData` and `_cyinstall` with it when moving. Use **Settings → Application updates**
or the included `CyInstallerUpdate` to update that copy. Portable payload ZIPs serve the updater;
extract the complete portable ZIP for first use. Existing model paths stay unchanged.
For an old plain ZIP, stop its service, back up the normal user data folder and explicitly
copy the needed data into the new portable folder. Keep the backup until verified.

An internal 0.1.3 copy that adopted Ed25519 cannot switch to GitHub mode through an ordinary
update. Close its application and service, back up the data, then use the trusted offline
setup in a separate empty folder and reuse the same data. Verify before removing the old copy.

For an installed Ed25519 copy, first use its standard uninstaller while retaining data, then
run the new offline setup. This retires the old registration; do not edit trust metadata to
bypass its policy. For a managed portable copy, use a separate complete archive and explicitly
transfer the backed-up user data.

Models inside `UserData/data/models` follow a moved copy, including their catalogue IDs,
tags and notes. External model locations keep their existing absolute paths.

Before moving a copy, finish its jobs, quit the desktop, then run the bundled
`CyModelHubCli stop-for-update` to stop its background service.
