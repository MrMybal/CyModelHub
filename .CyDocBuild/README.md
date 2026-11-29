<!-- SPDX-License-Identifier: GPL-3.0-only -->

# Build the CyModelHub manual

The source pages live in `manual/en/` and `manual/fr/`. Change the English page first and
increase its `revision` for content changes. Update the French text and its `sourceRevision`
in the same change. Keep page IDs, explicit heading anchors and media IDs shared.

Build the official [CyDoc checkout](https://github.com/MrMybal/CyDoc) with Node.js 22 or newer.
This export uses CyDoc 0.2.0 at commit [9837f81](https://github.com/MrMybal/CyDoc/commit/9837f815cdaa67e3206f68e15d04f4700f040dbf).
From that checkout, run `npm ci` and `npm pack --pack-destination <temporary-folder>`.
Then run these commands from the CyModelHub root, substituting the generated archive path.

```sh
npm install --prefix .CyDocBuild --no-save --package-lock=false <path-to-cydoc-0.2.0.tgz>
node .CyDocBuild/build.mjs
```

With an already built checkout at the pinned revision, run
`node .CyDocBuild/build.mjs <path-to-CyDoc> check`. Both `build` and `check`
write the export. The script stages the tracked screenshots and icon, then exports
the reader, assistant sidecar and CyDoc license to `Documentation/`.

Open `Documentation/Documentation.html` from disk. Check both languages, deep
links, search, the tutorial steps, the diagram and text alternative, and the image
and graph readers. Include the regenerated export with changes to pages or screenshots.
Use [the CyDoc authoring guide](https://github.com/MrMybal/CyDoc/blob/9837f81/ai/AUTHORING.md)
for supported Markdown blocks. Keep assistant guidance outside the human pages.
