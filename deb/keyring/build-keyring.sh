#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2027 yasoteien
# Build pomera-archive-keyring: the public keys that sign the apt repositories
# pomera-kernel-apt and fdtp-apt. It holds one file, the one both apt sources
# of the SD image already name in Signed-By, so no apt source is changed.
#   build-keyring.sh <public key file (.asc)> <version> <output directory>
# Needs dpkg-deb. Same input, same .deb (SOURCE_DATE_EPOCH, default: the version's date).
set -euo pipefail
[ $# = 3 ] || { sed -n '4,9p' "$0" >&2; exit 2; }
KEY=$1 VER=$2 OUT=$3
die() { echo "build-keyring: $*" >&2; exit 1; }
grep -q -e '-----BEGIN PGP PUBLIC KEY BLOCK-----' "$KEY" || die "$KEY is not an armored public key"
! grep -q -e 'PRIVATE KEY' "$KEY" || die "$KEY holds a private key"
[[ $VER =~ ^20[0-9]{2}\.[01][0-9]\.[0-3][0-9]([.~][a-z0-9.]+)?$ ]] || die "version: $VER (YYYY.MM.DD)"
d=${VER:0:10}; export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(date -u -d "${d//./-}" +%s)}
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
S=$W/s; N=pomera-archive-keyring
install -d -m 755 "$S/DEBIAN" "$S/usr/share/keyrings" "$S/usr/share/doc/$N"
install -m 644 "$KEY" "$S/usr/share/keyrings/pomera-kernel.asc"
cat > "$S/DEBIAN/control" <<C
Package: $N
Version: $VER
Architecture: all
Maintainer: yasoteien <263659156+yasoteien@users.noreply.github.com>
Section: misc
Priority: optional
Homepage: https://github.com/yasoteien/pomera-kernel
Description: public keys of the apt repositories for the Pomera DM250
 The keys that sign pomera-kernel-apt (kernel and applications) and fdtp-apt
 (FDTP). apt checks downloads from these repositories with them. New keys
 arrive with the usual apt upgrade.
C
cat > "$S/usr/share/doc/$N/copyright" <<C
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: $N
Source: https://github.com/yasoteien/pomera-kernel

Files: *
Copyright: 2026-2027 yasoteien
License: GPL-2.0-or-later
 On Debian systems, the full text of the GNU General Public License version 2
 is in /usr/share/common-licenses/GPL-2.
C
printf '%s (%s) stable; urgency=medium\n\n  * Public keys of the apt repositories.\n\n -- yasoteien <263659156+yasoteien@users.noreply.github.com>  %s\n' \
	"$N" "$VER" "$(LC_ALL=C date -u -R -d "@$SOURCE_DATE_EPOCH")" | gzip -9n > "$S/usr/share/doc/$N/changelog.gz"
(cd "$S" && find usr -type f -print0 | LC_ALL=C sort -z | xargs -0 md5sum) > "$S/DEBIAN/md5sums"
chmod 644 "$S"/DEBIAN/{control,md5sums} "$S/usr/share/doc/$N"/*
mkdir -p "$OUT"
dpkg-deb --root-owner-group -Zxz -b "$S" "$OUT/${N}_${VER}_all.deb"
