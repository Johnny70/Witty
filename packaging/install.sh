#!/usr/bin/env bash
# MODULE: packaging/install.sh
# RESPONSIBILITY: Install Witty for the current user from the unpacked tarball: program, desktop entry and icon under ~/.local.
# DEPENDS ON: bash; the files witty, witty.desktop, witty.png next to this script
# EXPOSES: no parameters
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
bin_folder="$HOME/.local/bin"
applications_folder="$HOME/.local/share/applications"
icon_folder="$HOME/.local/share/icons/hicolor/256x256/apps"

for needed in witty witty.desktop witty.png; do
    if [ ! -f "$here/$needed" ]; then
        echo "Missing $needed next to install.sh" >&2
        exit 1
    fi
done

mkdir -p "$bin_folder" "$applications_folder" "$icon_folder"
install -m 0755 "$here/witty" "$bin_folder/witty"
install -m 0644 "$here/witty.desktop" "$applications_folder/witty.desktop"
install -m 0644 "$here/witty.png" "$icon_folder/witty.png"

echo "Witty is installed in $bin_folder/witty. Make sure $bin_folder is in your PATH."
