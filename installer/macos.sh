#!/bin/bash
# Aufruf auf einem Mac: installer/macos.sh VERSION BIN-ORDNER AUSGABE.pkg
set -euo pipefail
V=$1; BIN=$2; OUT=$3; W=$(mktemp -d); HERE=$(cd "$(dirname "$0")" && pwd)
pack() { # Format, Zielordner
  mkdir -p "$W/$1"; cp -R "$BIN/Kation.$1" "$W/$1/"
  codesign --force --deep -s - "$W/$1/Kation.$1"
  pkgbuild --analyze --root "$W/$1" "$W/$1.plist" >/dev/null
  # sonst koennte macOS das Plugin an den Ort einer alten Kopie verschieben
  if /usr/libexec/PlistBuddy -c 'Print :0' "$W/$1.plist" >/dev/null 2>&1; then
    /usr/libexec/PlistBuddy -c 'Set :0:BundleIsRelocatable false' "$W/$1.plist" 2>/dev/null || /usr/libexec/PlistBuddy -c 'Add :0:BundleIsRelocatable bool false' "$W/$1.plist"
  fi
  pkgbuild --root "$W/$1" --component-plist "$W/$1.plist" --identifier "audio.kation.$1" --version "$V" --install-location "$2" "$W/Kation-$1.pkg"
}
pack vst3 /Library/Audio/Plug-Ins/VST3
pack clap /Library/Audio/Plug-Ins/CLAP
sed "s/@VERSION@/$V/g" "$HERE/macos.xml" > "$W/dist.xml"
productbuild --distribution "$W/dist.xml" --resources "$HERE/macos-texte" --package-path "$W" "$OUT"
rm -rf "$W"
