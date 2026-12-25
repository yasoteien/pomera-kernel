#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 yasoteien
# CPU・GPU の電圧と周波数の設定を、DM250 の純正の設定を基準に直す。
#
#   bash mk_voltage.sh 入力.dtb 出力.dtb
#
# 根拠:
#   - 入力の値は、Linux の rk3128.dtsi（RK3128 を使う機器全般に向けた値）と同じ。
#     DM250 の純正の設定（キングジムが公開している更新ファイル Ver.1.1.0.0〜1.4.0.0 の中の
#     デバイスツリー。dvfs の clk_core・clk_gpu・clk_ddr）より、CPU の電圧が 25〜100mV 低かった。
#   - CPU 216〜816MHz: 純正 +50mV。Debian では純正より負荷が高い場面が増えるので、
#     負荷が変わる瞬間に電圧が下がっても、純正の値を下回らないようにする。
#         MHz      216    408    600    696    816
#         純正   1.000  1.025  1.050  1.075  1.100 V
#         入力   0.950  0.950  0.950  0.975  1.075 V
#         出力   1.050  1.075  1.100  1.125  1.150 V
#   - CPU 1008・1200MHz: 純正には無い。変えない（RK3128 のデータシートの上限は 1.2GHz）。
#   - GPU 480MHz: 純正にも無く、データシートの上限（400MHz）を超えるので外す。
#   - GPU 200MHz: vdd_logic は DDR も使う電源で、純正の設定は DDR のために 1.000V 以上を求めている。
#     GPU の設定だけで決まっていた 0.975V を 1.050V に。
#   - DCDC1（vdd_arm）・DCDC2（vdd_logic）: 電圧を上げた後に待つ設定が無かった。
#     regulator-ramp-delay を 6001（µV/µs。RK818 を使うほかの機器の DT と同じ値）にする。
set -euo pipefail
IN=$1; OUT=$2
PMIC=/i2c@20072000/pmic@1c/regulators

want() {	# want 節 今の値
	[ "$(fdtget -t u "$IN" "$1" opp-microvolt)" = "$2" ] ||
		{ echo "$IN: $1 の電圧が想定と違う（直し済みか、別の DTB）" >&2; exit 1; }
}
cp "$IN" "$OUT"
while read -r hz old new; do
	want /opp-table-0/opp-$hz "$old $old 1325000"
	fdtput -t u "$OUT" /opp-table-0/opp-$hz opp-microvolt $new $new 1325000
done <<'T'
216000000 950000 1050000
408000000 950000 1075000
600000000 950000 1100000
696000000 975000 1125000
816000000 1075000 1150000
T
want /opp-table-1/opp-200000000 "975000 975000 1250000"
fdtput -t u "$OUT" /opp-table-1/opp-200000000 opp-microvolt 1050000 1050000 1250000
want /opp-table-1/opp-480000000 "1250000 1250000 1250000"
fdtput -r "$OUT" /opp-table-1/opp-480000000
for r in DCDC_REG1 DCDC_REG2; do
	fdtput -t u "$OUT" $PMIC/$r regulator-ramp-delay 6001
done
