# pomera-kernel（ポメラ DM250 の Linux カーネル）

キングジムのポメラ DM250（日本版）で Debian を動かすための Linux カーネルです。Linux 7.3 に DM250 用のパッチを当ててビルドし、Debian のパッケージ（.deb）と apt リポジトリで配布しています。毎週 1 回、Linux 7.3 の最新版を取り込んでリリースします。2026-12-12 に Linux 6.18 LTS から 7.3 へ移行しました（7.3 は kernel.org で LTS〔長期サポート〕に指定されています。サポートは 2028 年 10 月まで続く予定です）。

- 追従する先は kernel.org の Linux 7.3 です（2026-12-11 まで 6.18 LTS）。ichinomoto 氏のイメージのカーネルの更新には追従しません（イメージのカーネルとは別に、独自にビルドしています）。
- Debian 13 が配るカーネル（6.12 系）とも別の物です。カーネル以外の Debian 13 のソフトは、これまでどおり Debian の apt で更新されます。

- 対象は DM250 の日本版だけです。US 版（DM250US）とほかの機種では入りません（パッケージが機種を調べて断ります）。
- SD カードから起動する Debian の上で使います。本体の eMMC には書きません。
- 試験版です。下の「免責」を読んでから入れてください。

## 免責

- これは試験版です。動くこと・品質・目的に合うことは保証しません（GPL の第 11・12 項のとおり無保証です）。使うのは自己責任でお願いします。
- これを使って、ポメラの本体・SD カード・データに不具合や損失が起きても、私たち（yasoteien）は責任を負いません。
- キングジム、および ichinomoto 氏が ekesete.net（https://www.ekesete.net/log/?p=9565）で公開されている DM250 用 Debian 13 イメージ（以下「イメージ」）とは関係のない、非公式の物です。両者に問い合わせないでください。
- 入れる前に、SD カードの写し（イメージ）を取ってください。
- 戻し方: `sudo pomera-kernel rollback`（1 つ前の組に戻す。U-Boot も一緒に戻ります）。起動しなくなった時は、SD カードを抜けば本体の純正のソフトで起動します。SD カードは、取っておいた写しで戻してください。

## 入れ方

**FDTP（https://github.com/yasoteien/fdtp）を使うと、もっと簡単です。** FDTP の `./configure`（`.deb` 版なら `sudo fdtp-pomera-setup`）からも pomera-kernel を入れられ、Wi-Fi・内蔵メモリ（ポメラの文書を Linux から読み書き）・PD ハブでの充電・時計のずれの直し・HEIC の写真の表示などの設定も一緒にできます。カーネルを替えた後に要らなくなった設定の片付けもしてくれます。

> **入れる時の通信について（用意できる人だけで構いません）**: 入れる前のカーネル（イメージに付いているカーネル）では、Wi-Fi で大きな物を速く取ると、ポメラが固まる事があります（SD カードと Wi-Fi が使う DMA の不具合。pomera-kernel では直してあります）。カーネルの .deb は約 17 MB あるので、次のどちらかで取ると安全です。
>
> - **有線の USB-LAN か、スマホの USB テザリングでつなぐ**: USB の通信は、この DMA を通りません。ポメラの Linux には、Realtek RTL8152・RTL8153・RTL8156、ASIX AX88179・AX88179A、Microchip LAN7800 などの USB-LAN のドライバと、iPhone（`usbmuxd` を入れる）・Android の USB テザリングのドライバが入っています。ポメラは USB に 5V を出さないので、外から給電した USB ハブ経由でつないでください（HDMI 付きの PD ハブは認識されない事があります）。つなぐと Wi-Fi より優先して使われます。
> - **apt の取得の速さを絞る**: 下の 3 の `apt install` を `sudo apt -o Acquire::https::Dl-Limit=200 install pomera-kernel` にすると、取得が約 200 KB/s に絞られます（1〜2 分ほど長くかかります）。

FDTP を使わない時は、次のコマンドで入れられます（Debian の SD カードの上で）。

1. 公開鍵を取得し、表示された鍵のフィンガープリント（指紋）が次のとおりであることを確認します。

   - `E851 1EBF A0BC C987 4407 189F A48C DB2C B35D CF76`（RSA 4096）

   ```sh
   wget -O pomera-kernel.asc https://yasoteien.github.io/pomera-kernel-apt/pomera-kernel.asc
   gpg --show-keys pomera-kernel.asc
   ```

2. 鍵と apt リポジトリの設定ファイルを配置します。

   ```sh
   sudo install -m 0644 pomera-kernel.asc /usr/share/keyrings/pomera-kernel.asc
   sudo tee /etc/apt/sources.list.d/pomera-kernel.sources <<'EOF'
   Types: deb
   URIs: https://yasoteien.github.io/pomera-kernel-apt/
   Suites: stable
   Components: main
   Architectures: armhf
   Signed-By: /usr/share/keyrings/pomera-kernel.asc
   EOF
   ```

3. 入れて、再起動します。

   ```sh
   sudo apt update && sudo apt install pomera-kernel
   sudo reboot
   ```

同じ事を 1 本でする台本 `pomera-kernel-setup.sh` もあります（この木の頭と、apt の置き場の https://yasoteien.github.io/pomera-kernel-apt/pomera-kernel-setup.sh）。鍵の指紋も台本の中で確かめます。取ったら、**中身を読んでから**流してください（`curl … | sh` のように、読まずに流すのは勧めません）。

```sh
wget https://yasoteien.github.io/pomera-kernel-apt/pomera-kernel-setup.sh
less pomera-kernel-setup.sh
sudo sh pomera-kernel-setup.sh          # 始めに FDTP の案内を出して聞きます（--yes で聞かずに進む）。外す時は remove
```

FDTP を使っている人は、FDTP の `./configure`（`.deb` 版なら `sudo fdtp-pomera-setup`）からも入れられます。

再起動すると、次の順で進みます。

1. まず、今のカーネル（初めて入れる時は、イメージのカーネル）で起動します。
2. ログインの画面が一度出ますが、ログインせずに 1 分ほど待ってください。画面が流れ出して pomera-kernel（試験版）が起動し、もう一度ログインの画面が出ます（最初の画面でログインしても、切り替わる時に切れます）。
3. 正常に起動すれば（systemd が running）、約 2 分後に自動で確定し、カーネル・デバイスツリー・U-Boot を組で SD カードに書きます。以後は新しい組（カーネルと U-Boot）で起動します。
   - カーネルとデバイスツリーは、SD カードの 2 つの置き場（組 A・組 B）のうち、今使っていない方に書きます。どちらで起動するかは小さな表で U-Boot に伝えるので、書いている途中で電源が落ちても、次の起動は前の組か新しい組のどちらかです。
   - イメージのカーネル（SD カードの 12MiB・24MiB）は書き換えません。
   - 初めて U-Boot を書く時は、元の U-Boot の写しと戻し方（`RESTORE.txt`）を、SD カードの最初の区画（FAT）の `pomera-kernel/` に置きます。
4. うまく起動しなければ、watchdog で約 5 分以内に自動で今のカーネル（初めて入れる時は、イメージのカーネル）に戻ります（U-Boot は書き換えません）。人の手は要りません。
5. 確定した後で戻すには `sudo pomera-kernel rollback`（次の起動から、1 つ前の組。カーネルと U-Boot が組で戻ります）。

U-Boot はテスト起動では試せないため、新しい U-Boot は確定の後の次の起動で初めて動きます。そこで起動しなくなった時は、SD カードを抜けば本体の純正のソフトで起動します。SD カードは、PC で `pomera-kernel/RESTORE.txt` の手順（元の U-Boot を書き戻す）か、取っておいた写しで戻してください。

イメージのカーネル向けの回避策（Wi-Fi の PIO・watchdog・nftables など）は、FDTP が入れた物です。FDTP を使っていない人は、何も外す必要はありません。

### apt リポジトリの署名の鍵

2027 年 1 月 1 日に、apt リポジトリ（カーネルと FDTP）の署名鍵について、Ed25519 から RSA 4096 への移行を開始しました。米国の標準化機関 NIST が、2028 年以降は Ed25519 による新規の署名を認めない方針を示したためです（[NIST の移行予定](https://csrc.nist.gov/projects/crypto-transitions/timelines)）。まだ更新していない環境でも更新できるように、当面は従来の Ed25519 の鍵でも並行して署名します。

**Ed25519 の鍵による署名は、2027 年 12 月 31 日で終了する予定です。** 2028 年 1 月 1 日からは、RSA 4096 の鍵だけで署名する予定です。Debian の apt が先に Ed25519 の署名のサポートを終了した場合は、終了を早めることがあります。その場合は、CHANGELOG でお知らせします。

![署名鍵の移行の予定。2027 年は移行期間で、2028 年からは RSA 4096 の鍵だけで署名する](apt/keys-ja.png)

**2027 年のうちに、一度は更新してください。** 通常の更新（`sudo apt update && sudo apt upgrade`）で、新しい公開鍵のパッケージ `pomera-archive-keyring` も自動的にインストールされます。更新後は、RSA 4096 の鍵だけで署名を検証します。RSA 4096 の採用は、Debian の apt が耐量子暗号の署名に対応するまでの暫定措置です。

**この移行は、カーネルや FDTP などを配布しているこのリポジトリの鍵の話で、Debian プロジェクトの鍵の話ではありません。**

- **このリポジトリの鍵（`pomera-archive-keyring`）**: カーネルや FDTP などのパッケージの検証に使います。通常の更新で、Ed25519 から RSA 4096 に自動で切り替わります。
- **Debian プロジェクトの鍵（`debian-archive-keyring`）**: Debian 本体のパッケージの検証に使います。この中にも Ed25519 の鍵が含まれていますが、削除しないでください。削除すると、Debian 本体の署名を検証できなくなり、`apt update` が失敗するおそれがあります。

どちらの鍵も、手動で削除しないでください。

### 更新で署名エラーが出る場合

2028 年 1 月 1 日からは、新しい鍵（RSA 4096）だけで署名する予定です。2027 年のうちに一度も更新しなかった場合は、`apt update` が署名エラーで失敗します。次のコマンドで公開鍵を取得してください。

```sh
wget -O pomera-kernel.asc https://yasoteien.github.io/pomera-kernel-apt/pomera-kernel.asc
gpg --show-keys pomera-kernel.asc
```

`E851 1EBF A0BC C987 4407 189F A48C DB2C B35D CF76` の鍵が含まれていることを確認してから、登録して更新します。

```sh
sudo install -m 0644 pomera-kernel.asc /usr/share/keyrings/pomera-kernel.asc
sudo apt update && sudo apt upgrade
```

## 上げ方

毎週の新しい版は、次で入ります。

```sh
sudo apt update && sudo apt upgrade
```

新しい版のカーネルは、別の名前のパッケージ（`pomera-kernel-<版>`）として入ります。`apt-get upgrade` は新しいパッケージを入れないので、メタパッケージ `pomera-kernel` が「保留」のまま上がりません。`apt-get` を使う時は `sudo apt-get dist-upgrade`（または `full-upgrade`）にしてください。上げた後の次の起動で、入れた時と同じく 1 回だけ試してから確定します。

## 戻し方

```sh
sudo pomera-kernel status     # U-Boot・今の組・次の起動の組・1 つ前の組
sudo pomera-kernel rollback   # 1 つ前の組（カーネルと U-Boot）に戻す（次の起動から。もう一度流すと戻る）
```

古い版は `apt autoremove` で消えます。今の版と 1 つ前の版は残ります。

## USB の 5V 出力（VBUS）について

ichinomoto 氏のイメージの 20261113 版では、`sudo vbus_ctl on` で、本体の USB-C からつないだ機器へ 5V を出せるようになりました（電源 IC の RK818 の昇圧回路と OTG_SWITCH を使う仕組みです）。pomera-kernel には、この機能を今のところ入れていません。理由は次のとおりです。

- **外の電源とぶつかるおそれがあります。** 出力中は、本体が自分で USB の 5V（VBUS）を出しています。そのため、後から充電器・PC・給電したハブの 5V がつながっても、電源 IC からは見分けられません。5V どうしがぶつかると、本体を傷めるおそれがあります。イメージの配布ページにも同じ注意が書かれています。ソフトで止める仕組み（期限つきの出力、機器が外れたら止める等）はありますが、電気的な保護ではありません。
- **給電したハブで充電しながら使う形と相性がよくありません。** pomera-kernel は、給電したハブ（PD 充電に対応したハブ）で本体を充電しながら USB の機器を使う形を主に確かめています。この形では 5V の出力は要りません。出力を入れたままハブに電源をつなぐと、上のぶつかる状態にそのままなります。
- **ソフトで電流を見張る処理はありません。** つないだ機器が電流を多く引いた時の扱いは、電源 IC 自体の保護に任されています（その保護の働きは確かめていません）。

給電の要る機器（USB-LAN・スマホなど）は、給電したハブを通してつないでください。外の電源をつなぐ前に出力を確実に止められる方法が確かめられたら、改めて考えます。

なお、「ハブに後から挿した機器が認識されない」問題は、この 5V 出力とは別の物です（ハブが省電力で眠ると、本体の USB が起こせない事が原因）。こちらは pomera-kernel-tools 0.8 で、ハブを眠らせないようにして直しました。

## 動画デコーダーと 2D 画像処理

2026.12.29 から、RK3128 に内蔵された次のハードウェアを使えます。対応ソフトが必要で、今お使いのソフトがそのまま速くなるわけではありません。

| ハードウェア | 機能 | プログラムからの使い方 |
|---|---|---|
| 動画デコーダー | H.264・H.265・MPEG-2・VP8 動画と JPEG 画像のデコード | V4L2（`/dev/video*`・`/dev/media*`） |
| RGA | 画像のコピー、拡大・縮小、色変換、半透明合成 | 専用の ioctl（`/dev/rga1`。定義は `include/uapi/linux/rk_rga1.h`） |
| 表示コントローラー（VOP） | 動画と文字の重ね合わせ、動画の拡大・縮小 | DRM/KMS のプレーン（`/dev/dri/card0`） |

使うには、ユーザーが `video` グループに入っている必要があります。次のコマンドで確認できます。

```sh
id -nG                          # video があるか
ls -l /dev/video* /dev/rga1     # デバイスファイルがあるか
```

`video` グループに入っていない時は、次のコマンドで追加し、ログインし直してください。

```sh
sudo usermod -aG video "$USER"
```

GStreamer で動画ファイルのデコードを試す例です（H.265 の場合は `h265parse ! v4l2slh265dec`）。

```sh
sudo apt install gstreamer1.0-tools gstreamer1.0-plugins-good gstreamer1.0-plugins-bad
gst-launch-1.0 filesrc location=video.mp4 ! qtdemux ! h264parse ! v4l2slh264dec ! fakesink
```

Web ブラウザーでの動画再生には、動画デコーダーは使われません。

## 地デジチューナー torne

バージョン 2026.12.29 から、PS3 用の地デジチューナー「torne」（CECH-ZD1 J）を USB につないで、テレビ放送を受信できます。ワンセグの視聴を想定しています。

- **必要なもの**: torne 本体、アンテナケーブル、セルフパワー対応の USB ハブ（電源をつないだもの。ポメラは USB ポートから 5V を出力しません）、視聴ソフト。
- **使い方**: torne をつなぐと、ドライバー（`torne_drv`）が自動で読み込まれ、`/dev/tornevideo0` が作成されます。`video` グループのユーザーが使えます（グループの確認方法は「動画デコーダーと 2D 画像処理」を参照）。
- **プログラムからの使い方**: [px4_drv](https://github.com/tsukumijima/px4_drv) と同じ ioctl で選局し、`read()` で MPEG-2 TS を受け取ります。
- **制限事項**: 内蔵カードスロット（B-CAS カード）には対応していません。フルセグ放送はスクランブルされているため、このドライバーだけでは視聴できません。
- **認識されない時**: torne を挿し直してください。
- **受信が止まる場合**: 受信中に torne を抜いた時と、スリープから復帰した時は、受信が終了します。自動で再開しない時は、視聴ソフトを起動し直してください。

同じハブに USB オーディオをつないだ時に音が途切れにくいように、データを 6 KB ずつ、2 ミリ秒の間隔を空けて取り込みます。モジュールパラメーター `urb_num`・`urb_packets`・`gap_us` で変更できます。

このドライバーは、mihalinn 氏の [torne_drv](https://github.com/mihalinn/torne_drv) v0.1.3 を DM250 用に変更したものです。この変更版についての質問や不具合の報告は、元の作者に送らないでください。

## 電池が空に近い時の充電について

電池がほとんど空（3.4V 前後）の時は、付属の AC アダプタ（または給電したハブ）で充電してください。

PC の USB ポートのように給電の弱い所につなぐと、本体の消費が給電を上回り、電池が減り続けることがあります。そのまま電池の下限に届くと、pomera-kernel は本体を普通の手順で終了しますが、給電がつながっているため本体はすぐに起動し直し、終了と起動を繰り返すことがあります。繰り返すたびに電池はさらに減りうるため、最後は電源 IC の保護（約 2.7V）で電源が切れます。起動の前に電池の残りを見て充電を待つ仕組み（U-Boot）は、まだありません。

また、電池が約 3.5V を下回っている間は、給電中でも、蓋を閉じてもスリープしません（眠ったまま電池を使い切るのを防ぐため）。

## 中身

| 置き場 | 中身 |
|---|---|
| `patches/` | Linux 7.3 に当てるパッチと順番（`series`）。0040〜0042 は、SD カードから読み込んだデータが壊れることがある Linux カーネルのバグの修正です（詳しくは `CHANGELOG.md` の 2026.12.22）。0044〜0058 は、動画デコーダー・RGA（2D 画像処理）・表示コントローラー（VOP）のドライバーです |
| `configs/` | カーネルの設定 |
| `scripts/` | Linux 7.3 の版を取ってパッチを当てて組む台本 |
| `deb/` | .deb を組む台本と、テスト起動・確定・戻しのツール（`pomera-kernel`）、hibernate の時に無線のモジュールを外して入れ直す台本 |
| `torne/` | 地デジチューナー torne のドライバーのソース（`torne_drv` v0.1.3 を変更したもの。変更点は `torne/README.md`、著作権表示は `torne/NOTICE`） |
| `dts/` | デバイスツリー。イメージ（ichinomoto 氏の Debian 13 イメージ）の DTS（`rk3128-pomera-dm250-image.dts`）、それを修正するスクリプト（`mk_leds.sh`・`mk_panel.sh`・`mk_voltage.sh`・`mk_hwaccel.sh`）、SD カードに書き込む RSCE（デバイスツリーを格納する Rockchip の形式）を生成するスクリプト（`mk_rsce.sh`） |
| `uboot/` | SD カードの U-Boot のソース（U-Boot v2026.07（公式） に当てるパッチ・組む台本・組んだ物の sha256） |
| `apt/` | apt の署名の公開鍵 |
| `image-fixes/` | 2026.11.23・2026.11.28 版 SD イメージ向け修正パッケージ（`pomera-image-fixes`）のソース |
| `pomera-kernel-setup.sh` | FDTP なしで、鍵と apt の置き場を足して入れる台本 |
| `CHANGELOG.md` | 版ごとの変更 |

## デバイスツリーの出どころ

`dts/rk3128-pomera-dm250-image.dts` は、イメージの SD カードの RSCE 領域にある DTB を、DTS に戻した物です。その DTB は、jcs さんの https://github.com/jcs/linux-dm250 の `pomera-dm250.dts` と、Linux の `rk3128.dtsi`（Rockchip）が元です。この形のまま置き、直す所は台本で当てます。

- `mk_leds.sh`: RK818（電源 IC）の割り込みの結線を実機に合わせ、充電 LED を追加します。
- `mk_panel.sh`: パネルの寸法を 7.0 型（154×86 mm）に修正します。
- `mk_voltage.sh`: CPU・GPU の電圧と周波数を、DM250 の純正の OS の設定を基準に修正します。
- `mk_hwaccel.sh`: H.265 の動画デコーダーと RGA を追加し、表示コントローラー（VOP）の設定を拡張します。
- `mk_rsce.sh`: 上の 4 つを順に適用し、パッケージに入れる RSCE を生成します。途中のファイルも含めて sha256 を確認します。

## ライセンス

- カーネルとパッチ: GPL-2.0（Linux の元のファイルを変えた所は元のヘッダーのまま。私たちの新しいファイルは GPL-2.0-only）。`LICENSE` を見てください。
- torne のドライバー（`torne/`）: GPL-2.0-only。元になったソフトと著作権者は `torne/NOTICE` を見てください。
- 台本と道具（`scripts/`・`deb/`・`dts/` の台本）: GPL-2.0-or-later。
- デバイスツリー（`dts/` の DTS）: GPL-2.0-or-later（Linux の `rk3128.dtsi` に合わせた）。
- U-Boot とパッチ（`uboot/`）: GPL-2.0+（U-Boot のまま）。出どころは `uboot/README.md`。
- 修正パッケージ `pomera-image-fixes`（`image-fixes/`）: GPL-2.0-or-later。ただし Mozc からコピーした `ms-ime-2.29.tsv` は BSD-3-Clause。詳細は `image-fixes/copyright` を見てください。

ソースは https://github.com/yasoteien/pomera-kernel 、apt の置き場は https://yasoteien.github.io/pomera-kernel-apt/ です。

英語の説明は [README.en.md](README.en.md) にあります（日本語が正です）。
