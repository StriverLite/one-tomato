#!/usr/bin/env bash
# ============================================================
# one-tomato（一只番茄）fork 版打包脚本
#
# 由 Qt5 与 DTK5 源码编译，并按 Deepin /opt/apps 规范生成 deb 包。
# 用法：
#   bash packaging/build-deb.sh
#
# 版本号取自 src/one-tomato.pro 的 VERSION，该字段为唯一来源。
# 产物：dist/one-tomato_<version>_<arch>.deb
# ============================================================
set -euo pipefail

BASE_DIR="$(cd "$(dirname "$0")/.." && pwd)"
SRC_DIR="$BASE_DIR/src"
BUILD_DIR="$BASE_DIR/build"
STAGING="$BASE_DIR/staging"
DIST_DIR="$BASE_DIR/dist"
LOG_DIR="$BASE_DIR/logs"

APP_ID="com.striverlite.onetomato"
PKG="one-tomato"
ARCH="$(dpkg --print-architecture)"
JOBS="$(nproc)"

VERSION="$(grep -E '^VERSION[[:space:]]*=' "$SRC_DIR/one-tomato.pro" | head -1 | cut -d= -f2 | tr -d '[:space:]')"
[ -n "$VERSION" ] || { echo "!! 无法从 src/one-tomato.pro 读取 VERSION"; exit 1; }

# 系统装有多个 Qt 版本时 qtchooser 无默认值，因此显式指定 Qt5 的 qmake 与 lrelease
QMAKE_BIN="/usr/lib/qt5/bin/qmake"
[ -x "$QMAKE_BIN" ] || QMAKE_BIN="$(command -v qmake)"
LRELEASE_BIN="/usr/lib/qt5/bin/lrelease"
[ -x "$LRELEASE_BIN" ] || LRELEASE_BIN="$(command -v lrelease)"

mkdir -p "$LOG_DIR"
BUILD_LOG="$LOG_DIR/build-$(date +%Y%m%d-%H%M).log"

echo ">> 构建 $PKG $VERSION（$ARCH，并行 $JOBS）"
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"
(
    cd "$BUILD_DIR"
    "$QMAKE_BIN" "$SRC_DIR/one-tomato.pro" -o Makefile CONFIG+=release
    make -j"$JOBS"
) 2>&1 | tee "$BUILD_LOG"

echo ">> 编译翻译"
"$LRELEASE_BIN" "$BASE_DIR/translations/one-tomato_zh_CN.ts" -qm "$BUILD_DIR/one-tomato_zh_CN.qm"

echo ">> 组装 /opt/apps 目录"
rm -rf "$STAGING"
mkdir -p "$STAGING/DEBIAN"
APP_ROOT="$STAGING/opt/apps/$APP_ID"
mkdir -p "$APP_ROOT/files/translations" \
         "$APP_ROOT/entries/applications" \
         "$APP_ROOT/entries/icons/hicolor/scalable/apps" \
         "$STAGING/usr/bin" \
         "$STAGING/usr/share/applications" \
         "$STAGING/usr/share/icons/hicolor/scalable/apps"

install -m 755 "$BUILD_DIR/one-tomato" "$APP_ROOT/files/one-tomato"
install -m 644 "$BUILD_DIR/one-tomato_zh_CN.qm" "$APP_ROOT/files/translations/one-tomato_zh_CN.qm"
install -m 644 "$BASE_DIR/assets/icon/com.striverlite.onetomato.svg" \
    "$APP_ROOT/entries/icons/hicolor/scalable/apps/com.striverlite.onetomato.svg"
install -m 644 "$BASE_DIR/templates/com.striverlite.onetomato.desktop" \
    "$APP_ROOT/entries/applications/com.striverlite.onetomato.desktop"

# 应用元信息，遵循 /opt/apps 规范；version 字段写入当前构建版本号
sed "s/\"version\": \"[^\"]*\"/\"version\": \"$VERSION\"/" \
    "$BASE_DIR/templates/one-tomato.info" > "$APP_ROOT/info"

# /usr/share 下的软链接，供 DDE 启动器与图标主题检索
ln -s "/opt/apps/$APP_ID/entries/applications/com.striverlite.onetomato.desktop" \
      "$STAGING/usr/share/applications/com.striverlite.onetomato.desktop"
ln -s "/opt/apps/$APP_ID/entries/icons/hicolor/scalable/apps/com.striverlite.onetomato.svg" \
      "$STAGING/usr/share/icons/hicolor/scalable/apps/com.striverlite.onetomato.svg"
ln -s "/opt/apps/$APP_ID/files/one-tomato" "$STAGING/usr/bin/one-tomato"

echo ">> 写入 DEBIAN 控制信息"
INSTALLED_SIZE="$(du -sk --exclude=DEBIAN "$STAGING" | cut -f1)"
cat > "$STAGING/DEBIAN/control" <<EOF
Package: $PKG
Version: $VERSION
Architecture: $ARCH
Maintainer: StriverLite <striverlite@foxmail.com>
Installed-Size: $INSTALLED_SIZE
Depends: libdtkwidget5, libdtkcore5, libdtkgui5, libqt5multimedia5, libqt5svg5
Recommends: libqt5multimedia5-plugins
Section: utils
Priority: optional
Homepage: https://github.com/StriverLite/one-tomato
Description: Minimal Pomodoro timer with automatic work / break cycles
 One Tomato is a small desktop Pomodoro timer built with Qt 5 and DTK.
 It runs automatic work / break cycles, keeps running in the system tray
 after the window is closed, and lets you choose the cue sound from the
 built-in ding or the Deepin system sounds.
EOF

cat > "$STAGING/DEBIAN/postinst" <<'EOF'
#!/bin/sh
set -e
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f /usr/share/icons/hicolor || true
fi
exit 0
EOF

cat > "$STAGING/DEBIAN/postrm" <<'EOF'
#!/bin/sh
set -e
if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database -q /usr/share/applications || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -q -t -f /usr/share/icons/hicolor || true
fi
exit 0
EOF
chmod 755 "$STAGING/DEBIAN/postinst" "$STAGING/DEBIAN/postrm"

echo ">> 打包"
mkdir -p "$DIST_DIR"
DEB="$DIST_DIR/${PKG}_${VERSION}_${ARCH}.deb"
dpkg-deb --root-owner-group -Zxz --build "$STAGING" "$DEB" >/dev/null

echo ">> 完成"
sha256sum "$DEB"
ls -l "$DEB"
