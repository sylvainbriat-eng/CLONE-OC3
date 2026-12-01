---
name: oc3-plugin-mac
description: Compiler, installer et dépanner le plugin VST3/AU BriatOctaver (ex-CLONE OC3) sur le Mac de Sylvain (Xcode, CMake sans Homebrew, JUCE, Ableton Live).
---

# Plugin BriatOctaver (ex-CLONE OC3) sur Mac

Pour le fonctionnement audio de macOS (buffers, latence, Core Audio), réutiliser le skill `digichek-audio-macos`.

## Environnement de Sylvain

- Xcode 27.2 (licence acceptée), CMake 4.4.5 dans `/Applications/CMake.app` (pas de Homebrew).
- Dossier de travail : `/Users/sylvainbriat/Documents/CLAUDE` ; dépôt GitHub `sylvainbriat-eng/CLONE-OC3`.
- Hôte : **Ableton Live**, format **VST3** (AU compilé en bonus).
- Sylvain ne code pas : tout doit marcher avec une seule commande.

## Compiler

```bash
cd /Users/sylvainbriat/Documents/CLAUDE/CLONE-OC3   # ou là où le dépôt est cloné
bash scripts/build_mac.sh
```

Le script : configure CMake (télécharge JUCE 8.0.16-security la 1re fois), lance le banc d'essai, compile VST3 + AU, les copie dans `~/Library/Audio/Plug-Ins/VST3` et `.../Components`, signe en ad hoc et retire la quarantaine.

## Structure

- `CMakeLists.txt` : cible `BriatOctaver`, PRODUCT_NAME BriatOctaver, COMPANY_NAME Studio Briat, binaire universel arm64+x86_64. Codes `Sylv`/`Oc3p` gardés depuis CLONE OC3 : les sets Live retrouvent le plugin. Ne jamais les changer.
- `Source/Updater.*` : mise à jour depuis pCloud (`~/pCloud Drive/CLAUDE/APPS STUDIO/MISES-A-JOUR/BriatOctaver/version.json` : `version`, `files` {zip: md5}, `notes`). Une fois par processus, thread de fond, verrou inter-processus, md5, `ditto -x -k` dans un dossier temporaire à côté des plug-ins, ancien bundle déplacé dans `~/Library/Application Support/BriatOctaver/secours/<version>/` puis renommage. Bandeau dans l'éditeur.
- `Source/PluginProcessor.*` : paramètres range, direct, octave, compact, sensitivity, auto, time (Actualisation), shape (Forme), bypass. Entrée mono ou stéréo, somme mono pour le suivi, octave ajoutée sur chaque canal. `setLatencySamples(0)`.
- `Source/PluginEditor.*` : 7 boutons + AUTO/BYPASS, barre de notes, version affichée, bandeau de mise à jour.

## Dépannage

| Problème | Solution |
|---|---|
| `cmake: command not found` | le script utilise `/Applications/CMake.app/Contents/bin/cmake` |
| `xcrun: error` / SDK introuvable | `sudo xcode-select -s /Applications/Xcode.app` |
| Ableton ne voit pas le plugin | Réglages > Plug-ins > activer VST3 « Dossier système », puis Rescanner |
| Plugin refusé (« endommagé ») | `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/BriatOctaver.vst3` |
| Erreur de compilation JUCE avec un SDK très récent | essayer un tag JUCE plus récent dans `CMakeLists.txt` (`GIT_TAG`), supprimer `build/` et relancer |
