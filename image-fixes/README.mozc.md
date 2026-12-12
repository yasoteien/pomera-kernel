# Mozc の割り当て（IMAGE_PLAN #27）

- `ms-ime-2.29.tsv`: Mozc 2.29.5160.102 の `src/data/keymap/ms-ime.tsv` をそのまま写した物（https://github.com/google/mozc 、BSD 3-Clause。著作権表示と許諾文はイメージの `/usr/share/doc/mozc-data/copyright` 等にある）。Pomera の Debian 13 の Mozc と同じ版。
- `make_config.py`: 上の表に「Ctrl+Space で半角/全角と同じ入・切」を足した自前の割り当て（CUSTOM）を、利用者の `~/.config/mozc/config1.db` に書く。build_image.sh が skel に置く。
- Mozc の版が変わって ms-ime.tsv の命令の名前が変わったら、その版の表を取り直す。
