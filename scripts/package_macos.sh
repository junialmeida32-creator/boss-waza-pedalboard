#!/usr/bin/env bash
# Boss Waza Pedalboard - macOS packager (.dmg). Native tools only:
# cmake, ctest, auval, codesign, hdiutil, shasum.
# Usage: ./scripts/package_macos.sh [VERSION=2.3.0] [--skip-tests]
set -euo pipefail

VERSION="2.3.0"
SKIP_TESTS=0
for arg in "$@"; do
    case "$arg" in
        --skip-tests) SKIP_TESTS=1 ;;
        -*) echo "Unknown option: $arg" >&2; exit 2 ;;
        *) VERSION="$arg" ;;
    esac
done

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
BUILD="$ROOT/build"
DIST="$ROOT/dist"
PRODUCT="Boss Waza Pedalboard"
VOLNAME="Boss Waza Pedalboard v${VERSION}"
STAGE="$DIST/stage/$VOLNAME"
DMG="$DIST/BossWazaPedalboard-v${VERSION}-macOS.dmg"
LOG="$DIST/build.log"

mkdir -p "$DIST"

echo "==> [1/6] Build Release (v${VERSION})"
cmake -S . -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >"$LOG" 2>&1 || { tail -40 "$LOG"; exit 1; }
cmake --build "$BUILD" --config Release -j "$(sysctl -n hw.ncpu)" >>"$LOG" 2>&1 || { tail -60 "$LOG"; exit 1; }

if [[ $SKIP_TESTS -eq 0 ]]; then
    echo "==> [2/6] ctest"
    ctest --test-dir "$BUILD" -C Release --output-on-failure
else
    echo "==> [2/6] ctest skipped (--skip-tests)"
fi

APP="$(find "$BUILD" -type d -path "*_artefacts/Release/Standalone/Boss Waza Pedalboard.app" -prune | head -n1)"
COMPONENT="$(find "$BUILD" -type d -path "*_artefacts/Release/AU/Boss Waza Pedalboard.component" -prune | head -n1)"
VST3="$(find "$BUILD" -type d -path "*_artefacts/Release/VST3/Boss Waza Pedalboard.vst3" -prune | head -n1)"
for item in "$APP" "$COMPONENT" "$VST3"; do
    [[ -n "$item" && -d "$item" ]] || { echo "Missing build artefact (app/component/vst3)" >&2; exit 1; }
done

BUILT_VERSION="$(defaults read "$COMPONENT/Contents/Info" CFBundleShortVersionString 2>/dev/null || echo '?')"
if [[ "$BUILT_VERSION" != "$VERSION" ]]; then
    echo "!! Built bundle version ($BUILT_VERSION) differs from requested ($VERSION); update CMakeLists.txt VERSION" >&2
    exit 1
fi

echo "==> [3/6] auval (aufx BD2S JAAu)"
INSTALLED_AU="$HOME/Library/Audio/Plug-Ins/Components/$(basename "$COMPONENT")"
mkdir -p "$HOME/Library/Audio/Plug-Ins/Components"
if [[ ! -d "$INSTALLED_AU" || "$COMPONENT" -nt "$INSTALLED_AU/Contents/Info.plist" ]]; then
    rm -rf "$INSTALLED_AU"
    cp -R "$COMPONENT" "$INSTALLED_AU"
fi
killall -9 AudioComponentRegistrar 2>/dev/null || true
sleep 2
AUVAL_OUT="$DIST/auval.log"
if auval -v aufx BD2S JAAu >"$AUVAL_OUT" 2>&1; then
    grep -E "AU Version|Version|VALIDATION SUCCEEDED" "$AUVAL_OUT" | head -5 || true
    echo "auval OK - plugin version ${BUILT_VERSION}"
else
    tail -30 "$AUVAL_OUT"
    echo "auval FAILED" >&2
    exit 1
fi

echo "==> [4/6] Stage + ad-hoc codesign"
rm -rf "$DIST/stage"
mkdir -p "$STAGE/Plugins"
cp -R "$APP" "$STAGE/"
cp -R "$COMPONENT" "$STAGE/Plugins/"
cp -R "$VST3" "$STAGE/Plugins/"
ln -s /Applications "$STAGE/Applications"
for bundle in "$STAGE"/*.app "$STAGE"/Plugins/*.component "$STAGE"/Plugins/*.vst3; do
    codesign --force --deep --sign - "$bundle"
done

cat >"$STAGE/Instalar Plugins (AU + VST3).command" <<'INSTALL'
#!/bin/bash
# Installs AU + VST3 for the current user (no sudo) and restarts the AU registrar.
set -e
DIR="$(cd "$(dirname "$0")" && pwd)"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU_DIR" "$VST3_DIR"
for f in "$DIR"/Plugins/*.component; do rm -rf "$AU_DIR/$(basename "$f")"; cp -R "$f" "$AU_DIR/"; done
for f in "$DIR"/Plugins/*.vst3; do rm -rf "$VST3_DIR/$(basename "$f")"; cp -R "$f" "$VST3_DIR/"; done
xattr -dr com.apple.quarantine "$AU_DIR"/Boss*Waza* "$VST3_DIR"/Boss*Waza* 2>/dev/null || true
killall -9 AudioComponentRegistrar 2>/dev/null || true
echo "Plugins instalados em:"
echo "  $AU_DIR"
echo "  $VST3_DIR"
echo "Reinicie sua DAW para reconhecer o plugin."
INSTALL
chmod +x "$STAGE/Instalar Plugins (AU + VST3).command"

cat >"$STAGE/LEIA-ME.txt" <<README
Boss Waza Pedalboard v${VERSION} (macOS)
=========================================
Conteudo:
  - Boss Waza Pedalboard.app   : versao Standalone (arraste para Applications)
  - Plugins/                   : Audio Unit (.component) e VST3 (.vst3)
  - Instalar Plugins (AU + VST3).command : instala AU + VST3 em ~/Library/Audio/Plug-Ins (sem sudo)

Instalacao:
  1. Arraste o .app para a pasta Applications.
  2. De duplo clique em "Instalar Plugins (AU + VST3).command".
     (Se o macOS bloquear: clique com o botao direito > Abrir.)
  3. Reinicie sua DAW.

Aviso: build assinado ad-hoc (sem notarizacao). Na primeira execucao use
botao direito > Abrir, ou: xattr -dr com.apple.quarantine "/Applications/Boss Waza Pedalboard.app"

Plugin: AU aufx BD2S JAAu | 20 pedais | 33 presets | janela 980 x 720
README

echo "==> [5/6] Create DMG (UDZO)"
rm -f "$DMG"
hdiutil create -volname "$VOLNAME" -srcfolder "$STAGE" -format UDZO -ov "$DMG" >/dev/null

echo "==> [6/6] Verify mount/unmount"
MNT="$(mktemp -d /tmp/bwp_mnt.XXXXXX)"
hdiutil attach "$DMG" -nobrowse -readonly -mountpoint "$MNT" >/dev/null
OK=1
for need in "$PRODUCT.app" "Applications" "Plugins" "Instalar Plugins (AU + VST3).command" "LEIA-ME.txt"; do
    [[ -e "$MNT/$need" || -L "$MNT/$need" ]] || { echo "Missing in DMG: $need" >&2; OK=0; }
done
hdiutil detach "$MNT" >/dev/null || hdiutil detach -force "$MNT" >/dev/null
rmdir "$MNT" 2>/dev/null || true
[[ $OK -eq 1 ]] || exit 1

SIZE_BYTES="$(stat -f%z "$DMG")"
SIZE_HUMAN="$(du -h "$DMG" | cut -f1)"
SHA="$(shasum -a 256 "$DMG" | cut -d' ' -f1)"
echo "DMG:    $DMG"
echo "Size:   $SIZE_HUMAN ($SIZE_BYTES bytes)"
echo "SHA-256: $SHA"
