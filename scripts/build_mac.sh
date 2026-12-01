#!/bin/bash
# Compile BriatOctaver (ex-CLONE OC3) sur Mac et l'installe pour Ableton Live.
# Usage : bash scripts/build_mac.sh
set -euo pipefail

cd "$(dirname "$0")/.."

# CMake installé dans Applications (sans Homebrew)
CMAKE="cmake"
if ! command -v cmake >/dev/null 2>&1; then
    CMAKE="/Applications/CMake.app/Contents/bin/cmake"
fi
if [ ! -x "$CMAKE" ] && ! command -v "$CMAKE" >/dev/null 2>&1; then
    echo "CMake introuvable : installez CMake.app dans /Applications." >&2
    exit 1
fi

echo "== Configuration (la 1re fois, JUCE est téléchargé : quelques minutes) =="
"$CMAKE" -S . -B build -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"

echo "== Test du moteur audio =="
"$CMAKE" --build build --target dsp_test --config Release -j 8
./build/dsp_test

# Ancien nom : on range les bundles « CLONE OC3 » (même identité que BriatOctaver,
# il ne faut pas que Live voie les deux) dans un dossier de sauvegarde.
SECOURS="$HOME/Library/Application Support/BriatOctaver/secours/CLONE OC3"
for OLD in "$HOME/Library/Audio/Plug-Ins/VST3/CLONE OC3.vst3" "$HOME/Library/Audio/Plug-Ins/Components/CLONE OC3.component"; do
    if [ -e "$OLD" ]; then
        mkdir -p "$SECOURS"
        rm -rf "$SECOURS/$(basename "$OLD")"
        mv "$OLD" "$SECOURS/"
        echo "Ancienne version rangée dans : $SECOURS/$(basename "$OLD")"
    fi
done

echo "== Compilation du plugin (Apple Silicon + Intel) =="
"$CMAKE" --build build --target BriatOctaver_VST3 BriatOctaver_AU --config Release -j 8

VST3="$HOME/Library/Audio/Plug-Ins/VST3/BriatOctaver.vst3"
AU="$HOME/Library/Audio/Plug-Ins/Components/BriatOctaver.component"
for P in "$VST3" "$AU"; do
    if [ -d "$P" ]; then
        codesign --force --deep --sign - "$P" >/dev/null 2>&1 || true
        xattr -dr com.apple.quarantine "$P" 2>/dev/null || true
        echo "Installé : $P"
    fi
done

echo ""
echo "Terminé. Dans Ableton Live : Réglages > Plug-ins > « Utiliser les plug-ins VST3 »,"
echo "puis « Rescanner ». BriatOctaver apparaît dans Plug-ins > Studio Briat."
echo "Vos anciens projets avec CLONE OC3 se rouvrent avec BriatOctaver (mêmes réglages)."
