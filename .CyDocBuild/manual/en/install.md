---
id: install
title: Download a model
description: Download from Hugging Face or a direct HTTPS URL and follow the job in Activity.
section: Catalogue
parent: library
order: 30
previous: organize#classification
next: integrate#cli
revision: 2
# SPDX-License-Identifier: GPL-3.0-only
---

## Start a download {#download}

Use this walkthrough to download one model file. Have the source information and
enough free space on the destination drive.

```steps
{
  "items": [
    {
      "title": "Choose the source",
      "body": "Open **Install…**. For **Hugging Face**, enter the repository as `owner/name` and the exact file path within it. For **Address**, enter the direct HTTPS URL.",
      "troubleshooting": "For a gated Hugging Face repository, accept its terms on the site and enter an authorized Hugging Face token."
    },
    {
      "title": "Choose where the file will go",
      "body": "Choose the CyModelHub store or another [registered location](doc:library#locations). For a direct URL, enter the publisher’s SHA-256 when available so CyModelHub can check the downloaded file."
    },
    {
      "title": "Start the download",
      "body": "Choose **Download**, then open **Activity**.",
      "result": "The download appears as a job. When it completes, the model becomes available in the catalogue.",
      "troubleshooting": "Read the job error in **Activity** and follow the [download checks](doc:troubleshoot#download-error)."
    }
  ]
}
```

## Follow progress {#progress}

Open **Activity** to see progress and failures. Use its cancel control to stop a running
download. CyModelHub can resume when a partial download is available and the server supports
it. Select the new catalogue entry and choose **File → Copy the path** to use the
downloaded model in your runtime.
