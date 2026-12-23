#!/usr/bin/env bash
set -euo pipefail
: "${QT_ROOT_DIR:?Indicare la directory di Qt}"
version=$1
app="$PWD/build/AppDir"
cmake --install build --prefix "$app/usr" --config Release
mkdir -p "$app/usr/lib" "$app/usr/plugins/platforms" "$app/usr/plugins/imageformats"
for lib in Core Gui Widgets Network DBus XcbQpa Svg; do
    cp -L "$QT_ROOT_DIR/lib/libQt6$lib.so.6" "$app/usr/lib/"
done
for lib in "$QT_ROOT_DIR"/lib/libicu{data,i18n,uc}.so.??; do
    if [[ -f $lib ]]; then cp -L "$lib" "$app/usr/lib/"; fi
done
mkdir -p "$app/usr/plugins/tls"
cp "$QT_ROOT_DIR/plugins/tls/libqopensslbackend.so" "$app/usr/plugins/tls/"
cp "$QT_ROOT_DIR"/plugins/platforms/libq{xcb,offscreen}.so "$app/usr/plugins/platforms/"
cp "$QT_ROOT_DIR"/plugins/imageformats/libq{jpeg,gif,svg}.so "$app/usr/plugins/imageformats/"
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' > "$app/usr/bin/qt.conf"
cp md-viewer.desktop packaging/md-viewer.png "$app/"
cat > "$app/AppRun" <<'RUN'
#!/bin/sh
root=$(dirname "$(readlink -f "$0")")
export LD_LIBRARY_PATH="$root/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
unset QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH
exec "$root/usr/bin/md-viewer" "$@"
RUN
chmod +x "$app/AppRun"
mkdir -p build/packages
curl -fLsS --retry 3 https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage -o build/appimagetool
echo 'e8c1169c4af66c3184d7ee110713d4be04befe671fa358e2c1591ee840553b03  build/appimagetool' | sha256sum -c
chmod +x build/appimagetool
output="build/packages/md-viewer-$version-linux-x86_64.AppImage"
ARCH=x86_64 build/appimagetool --appimage-extract-and-run "$app" "$output"
QT_QPA_PLATFORM=offscreen timeout 5 "$output" --appimage-extract-and-run README.md || test $? = 124
