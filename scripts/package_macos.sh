#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
# Single source of truth: the project() version in CMakeLists.txt
VERSION="$(sed -nE 's/^project\(BossBD2Sim VERSION ([0-9.]+).*/\1/p' "$ROOT_DIR/CMakeLists.txt")"
BUILD_REL_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
BUILD_REL="$BUILD_REL_DIR/BossBD2Sim_artefacts/Release"
DIST_DIR="$ROOT_DIR/dist"
WORK_DIR="$DIST_DIR/_pkg_work"

APP_SRC="$BUILD_REL/Standalone/JP.app"
AU_SRC="$BUILD_REL/AU/JP.component"
VST3_SRC="$BUILD_REL/VST3/JP.vst3"

for p in "$APP_SRC" "$AU_SRC" "$VST3_SRC"; do
    if [[ ! -d "$p" ]]; then
        echo "Missing Release artifact: $p" >&2
        exit 1
    fi
done

rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR/app_root/Applications" \
         "$WORK_DIR/au_root/Library/Audio/Plug-Ins/Components" \
         "$WORK_DIR/vst3_root/Library/Audio/Plug-Ins/VST3" \
         "$WORK_DIR/dmg_stage"

cp -R "$APP_SRC"  "$WORK_DIR/app_root/Applications/"
cp -R "$AU_SRC"   "$WORK_DIR/au_root/Library/Audio/Plug-Ins/Components/"
cp -R "$VST3_SRC" "$WORK_DIR/vst3_root/Library/Audio/Plug-Ins/VST3/"

# Bundle factory NAM captures & IRs into Contents/Resources so NAM-1 works on every Mac
if [[ -d "$ROOT_DIR/Resources/NAM" ]]; then
    mkdir -p "$WORK_DIR/app_root/Applications/JP.app/Contents/Resources" \
             "$WORK_DIR/au_root/Library/Audio/Plug-Ins/Components/JP.component/Contents/Resources" \
             "$WORK_DIR/vst3_root/Library/Audio/Plug-Ins/VST3/JP.vst3/Contents/Resources"
    cp -R "$ROOT_DIR/Resources/NAM" "$WORK_DIR/app_root/Applications/JP.app/Contents/Resources/"
    cp -R "$ROOT_DIR/Resources/NAM" "$WORK_DIR/au_root/Library/Audio/Plug-Ins/Components/JP.component/Contents/Resources/"
    cp -R "$ROOT_DIR/Resources/NAM" "$WORK_DIR/vst3_root/Library/Audio/Plug-Ins/VST3/JP.vst3/Contents/Resources/"
fi

# Ad-hoc sign bundles cleanly so macOS verifies bundle integrity
codesign --force --deep --sign - "$WORK_DIR/app_root/Applications/JP.app"
codesign --force --deep --sign - "$WORK_DIR/au_root/Library/Audio/Plug-Ins/Components/JP.component"
codesign --force --deep --sign - "$WORK_DIR/vst3_root/Library/Audio/Plug-Ins/VST3/JP.vst3"

# The app used to be called "Boss Waza Pedalboard" and then "J": remove those bundles on install so the
# same plugin (same codes) is not installed twice under two names.
for kind in app au vst3; do
    mkdir -p "$WORK_DIR/scripts_$kind"
done
printf '#!/bin/sh\nrm -rf "/Applications/Boss Waza Pedalboard.app" "/Applications/J.app"\nexit 0\n' > "$WORK_DIR/scripts_app/preinstall"
printf '#!/bin/sh\nrm -rf "/Library/Audio/Plug-Ins/Components/Boss Waza Pedalboard.component" "/Library/Audio/Plug-Ins/Components/J.component"\nexit 0\n' > "$WORK_DIR/scripts_au/preinstall"
printf '#!/bin/sh\nrm -rf "/Library/Audio/Plug-Ins/VST3/Boss Waza Pedalboard.vst3" "/Library/Audio/Plug-Ins/VST3/J.vst3"\nexit 0\n' > "$WORK_DIR/scripts_vst3/preinstall"
chmod +x "$WORK_DIR"/scripts_*/preinstall

pkgbuild --root "$WORK_DIR/app_root" \
         --scripts "$WORK_DIR/scripts_app" \
         --identifier "com.junioralmeidaaudio.bosswazapedalboard.app" \
         --version "$VERSION" \
         --install-location "/" \
         "$WORK_DIR/app.pkg"

pkgbuild --root "$WORK_DIR/au_root" \
         --scripts "$WORK_DIR/scripts_au" \
         --identifier "com.junioralmeidaaudio.bosswazapedalboard.au" \
         --version "$VERSION" \
         --install-location "/" \
         "$WORK_DIR/au.pkg"

pkgbuild --root "$WORK_DIR/vst3_root" \
         --scripts "$WORK_DIR/scripts_vst3" \
         --identifier "com.junioralmeidaaudio.bosswazapedalboard.vst3" \
         --version "$VERSION" \
         --install-location "/" \
         "$WORK_DIR/vst3.pkg"

cat > "$WORK_DIR/distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>JP v${VERSION}</title>
    <options customize="always" require-scripts="false" hostArchitectures="arm64"/>
    <choices-outline>
        <line choice="choice_app"/>
        <line choice="choice_au"/>
        <line choice="choice_vst3"/>
    </choices-outline>
    <choice id="choice_app" title="JP (Standalone App)" description="Instala o aplicativo em /Applications.">
        <pkg-ref id="com.junioralmeidaaudio.bosswazapedalboard.app"/>
    </choice>
    <choice id="choice_au" title="Audio Unit Plugin (AU - Logic Pro / GarageBand)" description="Instala o plugin AU em /Library/Audio/Plug-Ins/Components.">
        <pkg-ref id="com.junioralmeidaaudio.bosswazapedalboard.au"/>
    </choice>
    <choice id="choice_vst3" title="VST3 Plugin (Reaper / Ableton / Cubase / Studio One)" description="Instala o plugin VST3 em /Library/Audio/Plug-Ins/VST3.">
        <pkg-ref id="com.junioralmeidaaudio.bosswazapedalboard.vst3"/>
    </choice>
    <pkg-ref id="com.junioralmeidaaudio.bosswazapedalboard.app" version="${VERSION}">app.pkg</pkg-ref>
    <pkg-ref id="com.junioralmeidaaudio.bosswazapedalboard.au" version="${VERSION}">au.pkg</pkg-ref>
    <pkg-ref id="com.junioralmeidaaudio.bosswazapedalboard.vst3" version="${VERSION}">vst3.pkg</pkg-ref>
</installer-gui-script>
EOF

PKG_OUT="$DIST_DIR/JP-v${VERSION}-macOS-arm64.pkg"
rm -f "$PKG_OUT"
productbuild --distribution "$WORK_DIR/distribution.xml" \
             --package-path "$WORK_DIR" \
             "$PKG_OUT"

# Stage DMG with Drag-and-Drop App + Full Installer PKG + Readme
cp -R "$WORK_DIR/app_root/Applications/JP.app" "$WORK_DIR/dmg_stage/"
ln -s /Applications "$WORK_DIR/dmg_stage/Applications"
cp "$PKG_OUT" "$WORK_DIR/dmg_stage/Instalar App + Plugins (AU & VST3).pkg"

cat > "$WORK_DIR/dmg_stage/LEIA-ME (Como Instalar).txt" <<EOF
JP v${VERSION} (macOS Apple Silicon / arm64)
==============================================================

OPÇÃO 1 (Recomendada — App + Plugins AU e VST3):
  Dê duplo clique em "Instalar App + Plugins (AU & VST3).pkg" e siga as etapas.
  Isso instala:
    • Aplicativo Standalone em /Applications
    • Plugin AU (Logic Pro / GarageBand) em /Library/Audio/Plug-Ins/Components
    • Plugin VST3 (Reaper / Ableton / Cubase) em /Library/Audio/Plug-Ins/VST3

Se você tinha uma versão antiga ("Boss Waza Pedalboard" ou "J"), o instalador .pkg remove
ela. Presets e ajustes continuam valendo.

OPÇÃO 2 (Somente App Standalone):
  Arraste "JP.app" para a pasta "Applications".

SE O macOS EXIBIR AVISO DE DESENVOLVEDOR NÃO VERIFICADO:
  1. macOS 14 ou anterior: clique com o botão direito no app ou instalador e escolha "Abrir".
  2. macOS 15 (Sequoia) ou posterior: tente abrir uma vez, depois vá em
     Ajustes do Sistema > Privacidade e Segurança e clique em "Abrir Mesmo Assim".
  3. Ou abra o Terminal e execute:
       xattr -cr "/Applications/JP.app"
EOF

DMG_OUT="$DIST_DIR/JP-v${VERSION}-macOS-arm64.dmg"
rm -f "$DMG_OUT"
# hdiutil intermittently fails with "Resource busy" (Spotlight/XProtect scanning the freshly written
# stage, common on CI runners). Retry a few times before giving up.
for attempt in 1 2 3 4 5; do
    if hdiutil create -volname "JP v${VERSION}" \
                      -srcfolder "$WORK_DIR/dmg_stage" \
                      -ov -format UDZO \
                      "$DMG_OUT"; then
        break
    fi
    if [[ $attempt -eq 5 ]]; then
        echo "hdiutil create failed after $attempt attempts" >&2
        exit 1
    fi
    echo "hdiutil create failed (attempt $attempt), retrying in $((attempt * 5)) s..." >&2
    sleep $((attempt * 5))
done

rm -rf "$WORK_DIR"
ls -lh "$PKG_OUT" "$DMG_OUT"
