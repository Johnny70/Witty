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
# The full path in Exec: the application menu does not always have ~/.local/bin in its PATH.
sed "s|^Exec=.*|Exec=$bin_folder/witty|" "$here/witty.desktop" > "$applications_folder/witty.desktop"
chmod 0644 "$applications_folder/witty.desktop"
install -m 0644 "$here/witty.png" "$icon_folder/witty.png"

command -v update-desktop-database >/dev/null && update-desktop-database "$applications_folder" 2>/dev/null || true
echo "Witty is installed in $bin_folder/witty and shows up in the application menu."
case ":$PATH:" in
    *":$bin_folder:"*) ;;
    *) echo "To start it from a terminal as 'witty', add $bin_folder to your PATH." ;;
esac
