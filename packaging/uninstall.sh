#!/usr/bin/env bash
# MODULE: packaging/uninstall.sh
# RESPONSIBILITY: Remove what install.sh put under ~/.local. Settings in ~/.config/witty are kept.
# DEPENDS ON: bash
# EXPOSES: no parameters
set -euo pipefail

rm -f "$HOME/.local/bin/witty" \
      "$HOME/.local/bin/witty.old" \
      "$HOME/.local/share/applications/witty.desktop" \
      "$HOME/.local/share/icons/hicolor/256x256/apps/witty.png"

echo "Witty is removed. Your settings are still in your config folder."
