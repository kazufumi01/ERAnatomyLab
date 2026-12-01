#!/bin/zsh
# ER Anatomy Lab の Mac 用インストーラー（.pkg）を作る
# 使い方: packaging/mac/build_pkg.sh [バージョン] [ビルド成果物フォルダ]
set -e
cd "$(dirname "$0")/../.."

VERSION="${1:-0.6.0}"
ART="${2:-build/ERAnatomyLab_artefacts/Release}"
NAME="ER Anatomy Lab"
ID="com.jpk.eranatomylab"
WORK="build/pkg"
OUT="dist/ERAnatomyLab-${VERSION}-mac.pkg"

rm -rf "$WORK"; mkdir -p "$WORK"/{au,vst3,app} dist

ditto "$ART/AU/$NAME.component"   "$WORK/au/$NAME.component"
ditto "$ART/VST3/$NAME.vst3"      "$WORK/vst3/$NAME.vst3"
ditto "$ART/Standalone/$NAME.app" "$WORK/app/$NAME.app"
for b in "$WORK/au/$NAME.component" "$WORK/vst3/$NAME.vst3" "$WORK/app/$NAME.app"; do
  xattr -cr "$b"
  codesign --force --deep --sign - "$b"
done

for d in au vst3 app; do
  pkgbuild --analyze --root "$WORK/$d" "$WORK/$d.plist" >/dev/null
  /usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/$d.plist" 2>/dev/null || true
  /usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/$d.plist"
done

pkgbuild --root "$WORK/au"   --component-plist "$WORK/au.plist" \
  --identifier "$ID.au"   --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/Components" \
  --scripts packaging/mac/scripts "$WORK/au.pkg"
pkgbuild --root "$WORK/vst3" --component-plist "$WORK/vst3.plist" \
  --identifier "$ID.vst3" --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/VST3" "$WORK/vst3.pkg"
pkgbuild --root "$WORK/app"  --component-plist "$WORK/app.plist" \
  --identifier "$ID.app"  --version "$VERSION" \
  --install-location "/Applications" "$WORK/app.pkg"

sed "s/@VERSION@/$VERSION/g" packaging/mac/distribution.xml > "$WORK/distribution.xml"
productbuild --distribution "$WORK/distribution.xml" \
  --resources packaging/mac/resources \
  --package-path "$WORK" "$OUT"

echo "作成：$OUT"
