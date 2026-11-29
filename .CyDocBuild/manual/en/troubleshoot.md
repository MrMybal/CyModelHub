---
id: troubleshoot
title: Troubleshoot CyModelHub
description: Recover missing models, reconnect the service or fix a failed download.
section: Help
parent: overview
order: 50
previous: integrate#cli
next:
revision: 2
# SPDX-License-Identifier: GPL-3.0-only
---

## A model is missing {#missing}

1. Clear text and category filters, then search by the file name.
2. Check that the drive is mounted and the folder is enabled under **Locations**.
   Press **F5** and wait for the scan in **Activity** to finish.
3. If you manually registered a file and later moved it, add its new path and
   forget the stale record. A scan can find it again inside a watched folder.

Select the result and confirm the path under **File**.

## The application cannot reach the service {#service}

1. Run `CyModelHubCli status` from the installation directory. If you use `--data`,
   supply the same directory to the CLI and the desktop app.
2. Check that the service executable is next to the client or that
   `CYMODELHUB_SERVICE` points to it.
3. Once active jobs have finished, use `CyModelHubCli stop` for the same data
   directory, then reopen the app. Run `status` again to confirm it can reach the service.

## A download fails {#download-error}

Open **Activity** and read the job error before retrying.

| What you see | What to check |
| --- | --- |
| Access denied or `ProviderAccessRequired` | For gated Hugging Face files, verify the account’s access and the token used by the download. |
| File missing or destination error | Check the exact repository path or direct HTTPS URL, free space and write access to the registered destination. |
| SHA-256 mismatch | Compare the entered hash with the publisher’s value for that exact file. |

Retry from [**Install…**](doc:install#download) after correcting the issue. The
job should finish in **Activity** and the model should appear in the catalogue.

## The offline manual does not open {#offline}

Keep `Documentation.html` and the complete `DocData` directory in the same
`Documentation` folder. Open the HTML from disk in a browser with JavaScript
enabled. The contents and language selector should appear without a network connection.
