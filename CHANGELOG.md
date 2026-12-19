# 変更の記録

この記録は [Keep a Changelog](https://keepachangelog.com/ja/1.1.0/) の形で書きます。版はメタパッケージ `pomera-kernel` の版（公開の日付 `YYYY.MM.DD`、同じ週の出し直しは `.1`）です。

**試験版です。無保証で、使うのは自己責任です。** キングジム、および ichinomoto 氏が ekesete.net（https://www.ekesete.net/log/?p=9565）で公開されている DM250 用 Debian 13 イメージ（以下「イメージ」）とは関係のない、非公式の物です。入れる前に SD カードの写しを取ってください（README の「免責」）。

## [2026.12.20] - 2026-12-20

更新方法: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次回起動時に新しいバージョンを 1 回だけ試し、正常に起動すれば確定します。

### 変更

- Linux 7.3 の 7.3.9 → 7.3.10 に追従（`pomera-kernel-7.3.10-wk20261220`）。Bluetooth（hci_serdev・L2CAP・SMP）、SD カード（dw_mmc・mmc core）、Wi-Fi（brcmfmac）、ネットワーク（TCP・IPv6・UDP）、ext4、電源管理の修正が含まれます。
- DM250 用のパッチ 0006・0030（watchdog）を、Linux 7.3.10 の dw_wdt の変更に合わせて修正しました。動作に変更はありません。
- ほかのパッチ、U-Boot（`dm250.8`）、`pomera-kernel-tools`（`0.13`）は前のバージョンから変更ありません。

## [2026.12.15.1] - 2026-12-15

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。2026.12.15 で 7.3.9 に上がらず 7.3.8 に戻っていた場合は、この更新で次の起動の時に 7.3.9 をもう一度試します。

### 直した不具合

- `pomera-kernel-tools` 0.13: 試しの起動に 60 秒以上かかる環境で、新しいカーネルが正常に起動しても確定されず、前の版に戻る不具合を修正しました。確定の処理が起動の完了を待つ間、確定の処理自身が起動の完了を妨げていました。確定は、起動の処理が確定のほかに残っていない時点で行い、待つ時間も watchdog の期限の手前まで延ばしました。
- この不具合で 7.3.9 に上がらなかった場合、0.13 に上げると、次の起動で 7.3.9 をもう一度試します。
- カーネル（`pomera-kernel-7.3.9-wk20261215`）と U-Boot（`dm250.8`）は前の版から変更ありません。

## [2026.12.15] - 2026-12-15

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 7.3 の 7.3.8 → 7.3.9 に追従（`pomera-kernel-7.3.9-wk20261215`）。USB（dwc2）、Bluetooth（RFCOMM・SMP・hci_sync）、ネットワーク（TCP・IPv6・netfilter）、ext4、メモリ管理、io_uring の修正が含まれます。
- `pomera-kernel-tools` 0.12: 同梱の `copyright` ファイルにあるソースの入手先の記載を、Linux 7.3 のものに更新しました。動作は 0.11 と同じです。
- DM250 用のパッチ（0001〜0039）と U-Boot（`dm250.8`）は前の版から変更ありません。

## [2026.12.12.1] - 2026-12-12

上げ方: `sudo apt update && sudo apt upgrade`。2026.12.12 からの更新ではカーネルが同じなので、試し起動は行われません。

### 直した不具合

- `pomera-kernel-tools` 0.11: 配布している SD イメージ（2026.11.23〜2026.12.12 版）で、無変換キーを単独で押しても何も入力されない不具合を修正しました。キー割り当て設定（`/etc/keyd/pomera.conf`）を、単独で押した時は無変換キーとして動作し、ほかのキーと組み合わせた時は PageUp・Home などになるよう書き換えます。設定を自分で変えている場合は書き換えません。
- カーネル（`pomera-kernel-7.3.8-wk20261211`）と U-Boot（`dm250.8`）は前の版と同じです。

## [2026.12.12] - 2026-12-12

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。うまく起動しない時は、自動で前の版（6.18）に戻ります。

### 変更

- 追従する先を Linux 6.18 LTS から **Linux 7.3** に移しました（`pomera-kernel-7.3.8-wk20261211`）。7.3 は Greg Kroah-Hartman 氏が次の LTS にする予定と表明している版です。kernel.org の longterm の指定はまだですが、指定を待たずに移ります。Alpine Linux 3.25 と Ubuntu 26.10 も 7.3 を採っています。
- DM250 用のパッチを 7.3 に載せ替えました（0001〜0039）。0038（LVDS のパネルの参照を持ち続ける）と 0039（RK818 の強制電源断の処理を 7.3 の workqueue へ）は 7.3 で足した物です。0004・0007・0016・0019 は 7.3 の本家の変更に合わせて直しました。
- `pomera-kernel-tools` 0.10（7.3 の版の名前を扱えるようにした）。U-Boot（`dm250.8`）は前と同じ。
- 6.18 系の保守はこの版で終えます。最後の 6.18 は 2026.12.08（6.18.67）です。

## [2026.12.08] - 2026-12-08

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 6.18 LTS の 6.18.66 → 6.18.67 に追従（`pomera-kernel-6.18.67-wk20261207`）。futex、Bluetooth（L2CAP・SMP・MGMT・hci_core・hci_sync）、GPU（lima が使う DRM のスケジューラ）、TCP・IPv6、ext4、ALSA の修正を含む（例: CVE-2026-98788、CVE-2026-143770、CVE-2026-143661）。
- DM250 用のパッチ（0001〜0037）、U-Boot（`dm250.8`）、`pomera-kernel-tools`（0.9）は前の版と同じ。

## [2026.12.01] - 2026-12-01

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 6.18 LTS の 6.18.65 → 6.18.66 に追従（`pomera-kernel-6.18.66-wk20261201`）。画面のバッファの DMA の確保（X などの DRM のバッファ）、TCP・IPv4・IPv6・netfilter、Bluetooth（hci_core・hci_sync・L2CAP）、Wi-Fi（mac80211・cfg80211）、USB オーディオの修正を含む（例: CVE-2026-139461。ほかに CVE-2026-139617 は FUSE を、CVE-2026-139234 は exFAT の媒体を使う時だけ関係します）。
- DM250 用のパッチ（0001〜0037）、U-Boot（`dm250.8`）、`pomera-kernel-tools`（0.9）は前の版と同じ。

## [2026.11.24.1] - 2026-11-24

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 6.18 LTS の 6.18.64 → 6.18.65 に追従（`pomera-kernel-6.18.65-wk20261124b`）。IPv4 の断片の再構成、mm、Bluetooth、Wi-Fi（mac80211・cfg80211）、USB オーディオ（UAC2 のミキサー）、ARM の修正を含む（例: CVE-2026-99709）。
- 電源を切る処理: 6.18.65 で RK818 の電源断の書き込みが電源断の最後の段に移ったので、それに合わせつつ、これまで切れていた手前の段での書き込みも残した（DM250 用のパッチ 0037）。
- `pomera-kernel-tools` を 0.9 に上げた。SD イメージを組む時だけ使う入れ方（`pomera-kernel image-init`）を足した。実機での動きは 0.8 と同じ。
- カーネルの組み立ての利用者名と機械名を固定した（`/proc/version` は `pomera@kbuild`）。
- U-Boot（`dm250.8`）は前の版と同じ。

## [2026.11.18] - 2026-11-18

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 6.18 LTS の 6.18.63 → 6.18.64 に追従（`pomera-kernel-6.18.64-wk20261118`）。32 ビットの mm（4GiB を超える範囲の切り詰め、書き戻しの計算のあふれ）、FAT、IPv6、Bluetooth L2CAP、Wi-Fi（cfg80211・mac80211・brcmfmac）の修正を含む（例: CVE-2026-99272、CVE-2026-99275。SMB の共有を mount する時だけ関係します）。
- DM250 用のパッチに 0025〜0036 を足した（セキュリティ向けのモデル Claude Mythos によるレビューの指摘を、実機で確かめて直した物。下の「直した不具合」と「追加」）。
- README に「電池が空に近い時の充電について」を書いた（既知の問題）。
- U-Boot（`dm250.8`）と `pomera-kernel-tools`（0.8）は前の版と同じ。

### 追加

- 電池が熱い時（約 55℃ 以上）は充電を止め、冷めたら自動で再開する（電池の温度センサーを使う。止まっている間は「充電していない・過熱」と表示）。
- 電池がほとんど空の時（電池だけで約 3.55V 未満、または約 3.5V を一度下回った後の 3.7V 未満、または 3.5V 未満の間）は、蓋を閉じてもスリープしない。眠ったまま電池を使い切るのを防ぎ、残量が無くなった時の普通の終了を働かせるため。休止（hibernate）はできます。

### 直した不具合

- hibernate の写しを書いている間に watchdog でリセットされ、写しが失われる事があった（watchdog が動いている起動、たとえば新しい版を試した後の起動で）。
- 電池の電圧が持ち直して強制の電源断を取り消した後、電池の見張りが止まったままになっていた。
- キーボードの読み取りに失敗した瞬間に押していたキーが、押されたまま連打になる事があった。
- 開発用の設定（`debug_key_state`）を入れると、打ったキーがカーネルのログに残った（既定では無効。設定ごと消した）。
- 充電のドライバの起動が途中で失敗すると、PC の USB ポートでも 2A を引こうとする設定が残った。
- 充電のドライバを外す操作（root だけ）で、解放したメモリを使うおそれがあった。
- 電池の設定（DT）の充電電圧が 4.2V より低い時も 4.2V で充電していた（DM250 は 4.2V なので影響なし）。校正値・試験用の設定が異常な時の守りを足した。

## [2026.11.13] - 2026-11-13

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 6.18 LTS の 6.18.62 → 6.18.63 に追従（`pomera-kernel-6.18.63-wk20261113`）。ARM の cacheinfo、ext4・FAT、TCP・IPv6、Bluetooth L2CAP の修正を含む（例: CVE-2026-99288）。
- `pomera-kernel-tools` を 0.8 に上げた。
- README に、追従する先（kernel.org の Linux 6.18 LTS。イメージのカーネル・Debian 13 のカーネル〔6.12 系〕には追従しない）と、「USB の 5V 出力（VBUS）について」（イメージの 20261113 版の `vbus_ctl` を入れない理由）を書いた。
- DM250 用のパッチ（0001〜0024）と U-Boot（`dm250.8`）は前の版と同じ。

### 直した不具合

- USB のハブに後から挿した機器（マウス・USB-LAN・スマホ・オーディオインターフェースなど）が認識されない事があった。何もつないでいないハブが省電力で眠ると、DM250 の USB がハブを起こせないため。`pomera-kernel-tools` 0.8 で、ハブを省電力で眠らせないようにした（ハブを挿している間は、ハブの先の機器を見張る分だけ割り込みが増えます。ハブは外から給電されているので、電池への影響は小さいと見ています）。

## [2026.11.07] - 2026-11-07

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`）。次の起動で新しい版を 1 回だけ試し、正常なら確定します。

### 変更

- Linux 6.18 LTS の 6.18.60 → 6.18.62 に追従（`pomera-kernel-6.18.62-wk20261107`）。SD カード（dw_mmc）の DMA の止め方、Bluetooth、ext4・FAT、TCP・IPv6 の修正を含む（例: CVE-2026-99270、CVE-2026-99076）。
- DM250 用のパッチ（0001〜0024）、U-Boot（`dm250.8`）、`pomera-kernel-tools`（0.7）は前の版と同じ。

## [2026.11.04.3] - 2026-11-04

最初の公開です。

上げ方: `sudo apt update && sudo apt upgrade`（`apt-get` なら `dist-upgrade` か `full-upgrade`。`apt-get upgrade` では新しい版のカーネルが入らない）。

### 追加

- Linux 6.18.60（LTS）に、DM250 用のパッチ 0001〜0024 を当てたカーネル（`pomera-kernel-6.18.60-5jm`）。
- 画面（RK3128 の LVDS）、キーボード、充電（RK818）、USB の充電器の検出、suspend、hibernate。
- 試し起動の道具（`pomera-kernel`）: 入れた後の次の起動で 1 回だけ試し、正常なら確定する。起きなければ watchdog で約 5 分以内に前のカーネルに戻る。`rollback` で 1 つ前の組（カーネルと U-Boot）に戻せる。
- SD カードの U-Boot（`dm250.8`、U-Boot v2026.07（公式） ＋パッチ）を、カーネルと組で書く。確定の時に書き、`rollback` で一緒に戻る。
  - 起動の画面にポメラニアンの絵を出す。数え下げは 3 秒。
  - カーネルとデバイスツリーを 2 つの置き場（組 A・組 B）に交互に書き、小さな表（26MiB・27MiB）でどちらを起動するかを選ぶ。書いている途中で電源が落ちても、前の組か新しい組で起きる。イメージのカーネル（12MiB・24MiB）は書き換えない。
  - U-Boot は写しを 4 つ持ち、1 つ目を最後に書く。1 つ目が壊れていても、2 つ目で起きる（試験済み）。
  - `emmc` の命令（数え下げをキーで止めて打つ）で、本体（eMMC）の純正のソフトを起こす。
  - hibernate の像があれば、そこから戻る（`resume=` を足す）。
- hibernate の時に Wi-Fi・Bluetooth のモジュールを外して入れ直す台本。
- 古い版を `apt autoremove` で消す時に、今の版と 1 つ前の版を残す設定。
- パネルの寸法を 7.0 型（154×86mm）に直したデバイスツリー。

### 直した不具合

イメージのカーネルと U-Boot と比べて、次を直しました。

- SD カードと Wi-Fi に同時に負荷を掛けると固まる（DMA の PL330 の電源管理）。
- PD ハブにつなぐと「充電中」と出ながら放電する（USB の充電器の検出と、RK818 の充電の設定）。
- 充電の LED が点かない。
- RTC の alarm の割り込みが届かない（RK818 の割り込みの結線）。
- U-Boot: 起動の画面の絵が、黒い横の帯で割れる。
- U-Boot: デバイスツリーの LVDS の形式（jeida-24 → jeida-18）と、バックライトの PWM の極性。
