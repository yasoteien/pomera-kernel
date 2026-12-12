# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 yasoteien
# ログインの時に 1 回だけ、Mozc の Ctrl+Space の入・切を足す（pomera-image-fixes）。済んでいれば何もしない。
if [ -x /usr/libexec/pomera-image-fixes/mozc-ctrlspace-once ] && [ ! -e "${HOME:-/nonexistent}/.local/state/pomera-image-fixes/mozc-ctrlspace.done" ]; then
	/usr/libexec/pomera-image-fixes/mozc-ctrlspace-once
fi
