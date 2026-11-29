# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only
"""Merge locally generated CyInstaller platform releases in explicit GitHub mode."""
import argparse
import hashlib
import json
import pathlib
import shutil


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def merge(directories, output):
    manifests = [json.loads((directory / "update.json").read_text(encoding="utf-8-sig")) for directory in directories]
    combined = manifests[0]
    if combined.get("signing", {}).get("mode") != "github":
        raise ValueError("Only unsigned GitHub-mode releases can be merged without a signing step")
    application = (directories[0] / "cyinstaller.json").read_bytes()
    files = {}
    platforms = {}
    for directory, metadata in zip(directories, manifests):
        for key in ("app_id", "version", "channel", "signing", "manifest", "changelog", "engine"):
            if metadata.get(key) != combined.get(key):
                raise ValueError(f"Platform metadata disagree: {key}")
        if (directory / "cyinstaller.json").read_bytes() != application:
            raise ValueError("Application manifests differ between platforms")
        for platform, assets in metadata["assets"].items():
            if platform in platforms:
                raise ValueError(f"Duplicate platform: {platform}")
            for asset in [metadata["manifest"], *assets.values()]:
                name = asset["file"]
                if pathlib.PurePosixPath(name).name != name or "\\" in name:
                    raise ValueError("Unsafe asset name")
                path = directory / name
                if path.is_symlink() or path.stat().st_size != asset["size"] or digest(path) != asset["sha256"]:
                    raise ValueError(f"Asset hash/size mismatch: {path}")
            platforms[platform] = assets
        for path in directory.iterdir():
            if path.name in ("update.json", "SHA256SUMS.txt"):
                continue
            if not path.is_file() or path.is_symlink() or path.suffix == ".sig":
                raise ValueError(f"Unexpected release content: {path}")
            if path.name in files and digest(path) != digest(files[path.name]):
                raise ValueError(f"Conflicting release asset: {path.name}")
            files[path.name] = path
    if output.exists() and any(output.iterdir()):
        raise ValueError("Output must be empty")
    output.mkdir(parents=True, exist_ok=True)
    for name, path in sorted(files.items()):
        shutil.copyfile(path, output / name)
    combined["assets"] = dict(sorted(platforms.items()))
    (output / "update.json").write_text(json.dumps(combined, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    sums = "".join(f"{digest(path)}  {path.name}\n" for path in sorted(output.iterdir()))
    (output / "SHA256SUMS.txt").write_text(sums, encoding="utf-8")
    print(f"Merged {combined['version']}: {', '.join(platforms)} ({len(files) + 2} assets)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directories", nargs="+", type=pathlib.Path)
    parser.add_argument("--out", required=True, type=pathlib.Path)
    arguments = parser.parse_args()
    merge(arguments.directories, arguments.out)
