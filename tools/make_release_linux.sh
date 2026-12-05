#!/usr/bin/env bash
# MODULE: tools/make_release_linux
# RESPONSIBILITY: Build Release on Linux and prepare the files to upload: witty-linux.zip, version-linux.json (SHA-256 of the zip) and a tarball with desktop file and icon.
# DEPENDS ON: bash, cmake, ninja, python3, sha256sum, tar
# EXPOSES: environment variables VERSION, DOWNLOAD_URL, OUTPUT_FOLDER, BUILD_FOLDER, SKIP_BUILD=1 (all optional)
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_folder="${BUILD_FOLDER:-$root/build-linux-release}"
output_folder="${OUTPUT_FOLDER:-$build_folder/upload}"

# Without VERSION the number is read from kWittyVersion, so the zip and the program always agree.
version="${VERSION:-}"
if [ -z "$version" ]; then
    version="$(sed -n 's/.*kWittyVersion = "\([0-9]*\.[0-9]*\.[0-9]*\)".*/\1/p' "$root/src/welcome/welcome_facts.h")"
fi
if ! [[ "$version" =~ ^[0-9]{1,4}\.[0-9]{1,4}\.[0-9]{1,4}$ ]]; then
    echo "Version must look like 1.0.1, got '$version'" >&2
    exit 1
fi
# Without DOWNLOAD_URL the zip is the asset "witty-linux.zip" of the GitHub release tagged v<version>.
download_url="${DOWNLOAD_URL:-https://github.com/Johnny70/Witty/releases/download/v$version/witty-linux.zip}"
if ! [[ "$download_url" =~ ^https:// ]]; then
    echo "DOWNLOAD_URL must start with https:// and point at witty-linux.zip" >&2
    exit 1
fi

if [ "${SKIP_BUILD:-0}" != "1" ]; then
    cmake -S "$root" -B "$build_folder" -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build "$build_folder" --target witty wittyctl
fi
program="$build_folder/witty"
if [ ! -f "$program" ]; then
    echo "No such file: $program (build Release first)" >&2
    exit 1
fi

mkdir -p "$output_folder"
zip_path="$output_folder/witty-linux.zip"
json_path="$output_folder/version-linux.json"
tar_path="$output_folder/witty-$version-linux-x86_64.tar.gz"
rm -f "$zip_path" "$json_path" "$tar_path"

# The entry must be called exactly "witty" (the updater looks for that name).
python3 - "$program" "$zip_path" <<'PYEOF'
import sys, zipfile
program_path, zip_path = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as archive:
    archive.write(program_path, "witty")
PYEOF

digest="$(sha256sum "$zip_path" | cut -d' ' -f1)"
printf '{\n  "version": "%s",\n  "url": "%s",\n  "sha256": "%s"\n}\n' "$version" "$download_url" "$digest" > "$json_path"

# Tarball for a first install: program, desktop file, icon and the install script.
staging="$(mktemp -d)"
trap 'rm -rf "$staging"' EXIT
package_folder="$staging/witty-$version"
mkdir -p "$package_folder"
cp "$program" "$package_folder/witty"
cp "$root/packaging/witty.desktop" "$package_folder/witty.desktop"
cp "$root/img/witty-logo.png" "$package_folder/witty.png"
cp "$root/packaging/install.sh" "$package_folder/install.sh"
cp "$root/packaging/uninstall.sh" "$package_folder/uninstall.sh"
tar -C "$staging" -czf "$tar_path" "witty-$version"

echo "Witty $version is ready to upload: $zip_path and $json_path (first install: $tar_path)"
