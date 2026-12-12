#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 yasoteien
# 前の SD イメージ（2026.11.23・2026.11.28 版）向けの修正パッケージ pomera-image-fixes を組む。dpkg-deb のある Debian で流す。
#   bash build_fixes_deb.sh <版> <出力の置き場>        例: 2026.12.12 ~/work/fixes-build
set -euo pipefail
V=$1 OUT=$2 HERE=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
P=$W/pomera-image-fixes
cp -a "$HERE/root" "$P"
install -d -m 755 "$P/DEBIAN" "$P/usr/share/doc/pomera-image-fixes" "$P/etc/skel/.config"
install -d -m 700 "$P/etc/skel/.config/mozc"
python3 -I "$P/usr/share/pomera-image-fixes/make_config.py" "$P/usr/share/pomera-image-fixes/ms-ime-2.29.tsv" "$P/etc/skel/.config/mozc/config1.db" >/dev/null
chmod 600 "$P/etc/skel/.config/mozc/config1.db"
sed "s/@VERSION@/$V/" "$HERE/DEBIAN/control.in" > "$P/DEBIAN/control"
install -m 644 "$HERE/DEBIAN/conffiles" "$P/DEBIAN/conffiles"
install -m 755 "$HERE/DEBIAN/postinst" "$HERE/DEBIAN/postrm" "$P/DEBIAN/"
install -m 644 "$HERE/copyright" "$P/usr/share/doc/pomera-image-fixes/copyright"
gzip -9n < "$HERE/changelog" > "$P/usr/share/doc/pomera-image-fixes/changelog.gz"
head -1 "$HERE/changelog" | grep -q "($V)" || { echo "changelog の版が $V でない"; exit 1; }
find "$P" -path "$P/DEBIAN" -prune -o -type f -print | sort | grep -v '/DEBIAN/' >/dev/null
chmod 755 "$P/usr/bin/pomera-mozc-ctrlspace" "$P/usr/libexec/pomera-image-fixes/mozc-ctrlspace-once"
find "$P" -type d -exec chmod go-w {} +
find "$P" -type f ! -path "*/DEBIAN/*" ! -name config1.db ! -name pomera-mozc-ctrlspace ! -name mozc-ctrlspace-once -exec chmod 644 {} +
(cd "$P" && find . -path ./DEBIAN -prune -o -type f -printf '%P\0' | sort -z | xargs -0 md5sum > DEBIAN/md5sums)
find "$P" -name '._*' -delete
install -d "$OUT"
D=$OUT/pomera-image-fixes_${V}_all.deb
SOURCE_DATE_EPOCH=$(date -d "$(sed -n 's/^ -- .*  //p' "$HERE/changelog" | head -1)" +%s) \
	dpkg-deb --root-owner-group -Zxz --build "$P" "$D" >/dev/null
(cd "$OUT" && sha256sum "$(basename "$D")" > "$(basename "$D").sha256")
dpkg-deb -I "$D" | sed -n '/Package:/,/Depends:/p'; dpkg-deb -c "$D" | awk '{print $1, $6}'
cat "$D.sha256"
