#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Cyberalien
# SPDX-License-Identifier: GPL-3.0-only

# Build .run, .deb and autonomous portable assets with the native Linux engine.
set -euo pipefail
if [[ $# -lt 2 || $# -gt 3 || $(uname -s) != Linux || $(uname -m) != x86_64 ]]; then
    printf 'Usage: %s <cmake-build-dir> <cyinstall> [output-dir] (Linux x64)\n' "$0" >&2
    exit 2
fi
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
build=$(realpath -- "$1")
engine=$(realpath -- "$2")
if [[ ! -x "$engine" || ! -x "$(dirname -- "$engine")/cyinstall-ui" ]]; then
    printf 'Provide the verified Linux cyinstall and its matching cyinstall-ui.\n' >&2
    exit 2
fi
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cmake --install "$build" --config Release --component Hub --prefix "$work/payload"
version=$("$work/payload/CyModelHubService" --version)
python3 - "$root" "$version" <<'PY'
import pathlib, re, sys
root, version = pathlib.Path(sys.argv[1]), sys.argv[2]
if not re.fullmatch(r"\d+\.\d+\.\d+", version) or not re.search(
    rf"(?m)^project\(CyModelHub VERSION {re.escape(version)}\s", (root / "CMakeLists.txt").read_text()
):
    sys.exit("The built version differs from the source version.")
PY
output=$(realpath -m -- "${3:-$root/dist/v$version-linux}")
test -x "$work/payload/CyModelHub"
cp -- "$root/.cyinstaller/CyInstaller-MIT.txt" "$work/payload/licenses/CyInstaller-MIT.txt"
cp -- "$root/.cyinstaller/cyinstaller.json" "$root/LICENSE" "$root/assets/branding/cymodelhub.ico" "$work/"
"$engine" manifest validate "$work/cyinstaller.json"
"$engine" release --manifest "$work/cyinstaller.json" --changelog "$root/CHANGELOG.md" \
    --app-dir "$work/payload" --version "$version" --platform linux-x64 --out "$output"
printf '%s\n' "$output"
