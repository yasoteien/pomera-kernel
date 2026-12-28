#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 yasoteien
# 動画デコーダーと 2D 画像処理のハードウェアをデバイスツリーに追加する。
#
#   bash mk_hwaccel.sh 入力.dtb 出力.dtb
#
# カーネルのパッチ 0050・0058 が rk3128.dtsi に追加する物と同じ内容を、イメージの DTB に重ねる。
#   - H.265 デコーダー（0x10104000）と、その IOMMU（0x10104440）
#   - 2D 画像処理の RGA（0x1010c000）
#   - VPU と H.265 デコーダーが共有するバスのポート（vcodec_port）。どちらも、このポートを電源ドメインとして使う
#   - 表示コントローラー（VOP）: ガンマ表のレジスター（0x1010ec00）と、バス優先度のレジスター（qos@1012f180）
# 番号は include/dt-bindings の rk3128-cru.h・rk3128-power.h・rk3128-vcodec-port.h の値。
set -euo pipefail
IN=$1; OUT=$2
ph() { fdtget -t x "$IN" "$1" phandle; }
CRU=0x$(ph /clock-controller@20000000)
GRF=0x$(ph /syscon@20008000)
POWER=0x$(ph /syscon@100a0000/power-controller)
QOS_LCDC=0x$(ph /qos@1012f180)

dtc -q -I dts -O dtb -o "$OUT.dtbo.tmp" - <<EOF
/dts-v1/;
/plugin/;
/ {
	fragment@0 {
		target-path = "/";
		__overlay__ {
			#address-cells = <1>;
			#size-cells = <1>;
			vcodec_port: power-controller {
				compatible = "rockchip,rk3128-vcodec-port";
				power-domains = <$POWER 2>;	/* PD_VIDEO */
				rockchip,grf = <$GRF>;
				#power-domain-cells = <1>;
			};
			video-codec@10104000 {
				compatible = "rockchip,rk3128-vdec";
				reg = <0x10104000 0x440>;
				interrupts = <0 66 4>;
				/* ACLK_VEPU, HCLK_VDPU, SCLK_HEVC_CORE */
				clocks = <$CRU 196>, <$CRU 462>, <$CRU 134>;
				clock-names = "axi", "ahb", "core";
				iommus = <&hevc_mmu>;
				power-domains = <&vcodec_port 1>;
			};
			hevc_mmu: iommu@10104440 {
				compatible = "rockchip,iommu";
				reg = <0x10104440 0x40>, <0x10104480 0x40>;
				interrupts = <0 65 4>;
				clocks = <$CRU 196>, <$CRU 462>, <$CRU 134>;
				clock-names = "aclk", "iface", "core";
				power-domains = <&vcodec_port 1>;
				#iommu-cells = <0>;
			};
			rga@1010c000 {
				compatible = "rockchip,rk3128-rga";
				reg = <0x1010c000 0x1000>;
				interrupts = <0 44 4>;
				clocks = <$CRU 205>, <$CRU 467>;	/* ACLK_RGA, HCLK_RGA */
				clock-names = "aclk", "hclk";
				power-domains = <$POWER 1>;	/* PD_VIO */
			};
			video-codec@10106000 {
				power-domains = <&vcodec_port 0>;
			};
			iommu@10106800 {
				power-domains = <&vcodec_port 0>;
			};
			vop@1010e000 {
				reg = <0x1010e000 0x300>, <0x1010ec00 0x400>;
				rockchip,qos = <$QOS_LCDC>;
			};
		};
	};
};
EOF
fdtoverlay -i "$IN" -o "$OUT" "$OUT.dtbo.tmp"
rm "$OUT.dtbo.tmp"
