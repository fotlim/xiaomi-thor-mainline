# -*- coding: utf-8 -*-
import os
from docx import Document
from docx.shared import Pt, RGBColor, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

OUT = r"F:\thor\work\dts-mainline\out\Thor-DTS任务报告.docx"

doc = Document()

# 默认中文字体
st = doc.styles['Normal']
st.font.name = 'Microsoft YaHei'
st.element.rPr.rFonts.set(qn('w:eastAsia'), 'Microsoft YaHei')
st.font.size = Pt(10.5)

def h(txt, lvl=1):
    p = doc.add_heading(txt, level=lvl)
    for r in p.runs:
        r.font.name = 'Microsoft YaHei'
        r._element.rPr.rFonts.set(qn('w:eastAsia'), 'Microsoft YaHei')
    return p

def para(txt, bold=False, size=10.5, color=None, align=None):
    p = doc.add_paragraph()
    r = p.add_run(txt)
    r.bold = bold
    r.font.size = Pt(size)
    r.font.name = 'Microsoft YaHei'
    r._element.rPr.rFonts.set(qn('w:eastAsia'), 'Microsoft YaHei')
    if color: r.font.color.rgb = RGBColor(*color)
    if align: p.alignment = align
    return p

def bullet(txt):
    p = doc.add_paragraph(style='List Bullet')
    r = p.add_run(txt)
    r.font.name = 'Microsoft YaHei'
    r._element.rPr.rFonts.set(qn('w:eastAsia'), 'Microsoft YaHei')
    r.font.size = Pt(10.5)
    return p

def shade(cell, hexcolor):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:val'), 'clear'); shd.set(qn('w:color'), 'auto'); shd.set(qn('w:fill'), hexcolor)
    tcPr.append(shd)

def table(headers, rows, widths=None):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = 'Table Grid'
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    hdr = t.rows[0].cells
    for i, hd in enumerate(headers):
        hdr[i].text = ''
        p = hdr[i].paragraphs[0]; r = p.add_run(hd); r.bold = True
        r.font.name='Microsoft YaHei'; r._element.rPr.rFonts.set(qn('w:eastAsia'),'Microsoft YaHei'); r.font.size=Pt(10)
        shade(hdr[i], 'DCE6F1')
    for row in rows:
        cells = t.add_row().cells
        for i, val in enumerate(row):
            cells[i].text = ''
            p = cells[i].paragraphs[0]; r = p.add_run(str(val))
            r.font.name='Microsoft YaHei'; r._element.rPr.rFonts.set(qn('w:eastAsia'),'Microsoft YaHei'); r.font.size=Pt(9.5)
    if widths:
        for i,w in enumerate(widths):
            for row in t.rows:
                row.cells[i].width = Cm(w)
    return t

# ===== 标题 =====
ttl = doc.add_paragraph(); ttl.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = ttl.add_run('小米 12S Ultra（SM8475 Thor）主线 Linux\n设备树（DTS）任务报告')
r.bold = True; r.font.size = Pt(20); r.font.name='Microsoft YaHei'; r._element.rPr.rFonts.set(qn('w:eastAsia'),'Microsoft YaHei')
sub = doc.add_paragraph(); sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
r = sub.add_run('基线提交：11ea654　|　生成日期：2026-12-08　|　调试方式：fastboot boot（RAM，不刷分区）')
r.font.size = Pt(9); r.font.color.rgb = RGBColor(0x66,0x66,0x66)
doc.add_paragraph()

# ===== 一、概述 =====
h('一、项目概述', 1)
para('本报告汇总在 Xiaomi 12S Ultra（SoC：高通 SM8475，平台代号 thor/cape）上运行主线 Linux 的设备树（DTS）工作。'
     '设备以 Gunyah Type-1 虚拟机监控器下的 vmid3 guest 身份启动；开发期一律用 fastboot boot 将镜像加载到内存运行，'
     '从不刷写任何 Android 分区（boot_b/userdata/vbmeta 等均未改动）。')
para('仓库：fotlim/xiaomi-thor-mainline；DTS 工作目录：F:\\thor\\work\\dts-mainline；内核构建树：/var/tmp/kbuild（in-tree，WSL ext4）。', bold=False)
para('构建链：ZR33_audio_card.sh 拼装 DTS → dtc 生成 thor-audio-wifi.dtb；make Image 生成内核；E5_build_adsp.sh 打包 initramfs 与 boot.img。'
     '已封装为一键脚本 BUILD_unified.sh [release|debug]。', bold=False)

# ===== 二、DTS 组织方式 =====
h('二、设备树组织方式', 1)
bullet('基线 DTS：sm8475-xiaomi-thor.dts + sm8450.dtsi / sm8475.dtsi（源自 kernels/linux-6.14）。')
bullet('ZR20_final.sh 生成 base（audio-card-base）：包含显示(DSI)、触摸(FTS5/SPI4)、BT(uart20 serdev)、PCIe 等基础节点。')
bullet('ZR33_audio_card.sh 在 base 之上按顺序追加多个 dtsi 片段，合并为最终 DTB：')
bullet('    · 音频 TDM 片段（内联）：TERTIARY TDM 引脚 + q6apmbedai pinctrl + q6prm 时钟')
bullet('    · wifi_nodes.dtsi：pmr735a_s2、wcn6855-pmu、wifi@0、&pcie0/&pcie0_phy')
bullet('    · usb_otg.dtsi：pmic-glink UCSI 连接器 + dwc3 OTG/role-switch')
bullet('    · modem.dtsi：启用 remoteproc_mpss 并指定固件名')

# ===== 三、设备树任务明细 =====
h('三、设备树任务明细（按子系统）', 1)
h('3.1 显示 / 触摸（base，历史已验证）', 2)
bullet('显示：DSI cmd-mode + DSC，全屏点亮；触摸：FocalTech FTS5（SPI4 + TLMM 中断/复位）。')

h('3.2 音频 —— CS35L41 双扬声器（TERTIARY TDM）', 2)
bullet('关键：TDM 引脚必须走主 TLMM 的 mi2s2 —— gpio121=mi2s2_sck、122=mi2s2_data0、123=mi2s2_ws、124=mi2s2_data1（此前误用 LPASS LPI gpio19-22 导致全程无声）。')
bullet('&q6apmbedai pinctrl-0 引用 tert_tdm_sck/ws/sd0/sd1；&sound clocks = <&q6prmcc 39 1>(tdm_ibit)、<&q6prmcc 102 0>、<&q6prmcc 103 0>。')
bullet('数据通路：FE MultiMedia1(q6apm-dai) → AudioReach → BE TERTIARY_TDM_RX_0(id 56) → 2×CS35L41；SCLK=6.144MHz、48k×4slot×32bit。')
bullet('结果：连续纯音、上下双扬声器均出声（提交 bf75e27）。')

h('3.3 Wi-Fi —— WCN6855（PCIe0）', 2)
bullet('&apps_rsc regulators-2 → pmr735a（新增 pmr735a_s2: smps2）供 PMU。')
bullet('wcn6855-pmu（pwrseq-qcom-wcn）：仅保留 xo-clk-gpios=gpio204 + 供电 rails；wlan-enable/swctrl 交 base 的 wl-en-hog(gpio80 常高) 与 wcn6855-bt，避免 pwrseq 拉起时序拉掉 PCIe link。')
bullet('wifi@0（compatible="pci17cb,1103"）不引用 vdd*-supply —— 主线裸 regulator-name 子节点不被实例化，引用会导致 fw_devlink 永久 defer（-517→-11）。')
bullet('&pcie0 status=okay；&pcie0_phy compatible 增加 "qcom,sm8475-qmp-gen3x1-pcie-phy"（SM8475 PHY 初始化与 SM8450 不同，需内核补丁）；固件放 ath11k/WCN6855/hw2.1（芯片自报 hw2.1）。')
bullet('结果：0000:01:00.0 枚举、ath11k 绑定、wlan0 up；2.4G 关联+DHCP+ICMP 20/20+10/10 零丢，5G 亦可关联（提交 7c9796c…2af171a）。')

h('3.4 蓝牙 —— WCN6855（uart20 serdev）', 2)
bullet('base 的 qcom,wcn6855-bt（uart20 serdev）：enable-gpios=gpio81、swctrl-gpios=gpio82、四线流控 pinctrl（gpio76-79）；BT/HCIUART/HCIUART_QCA/BT_QCA 均内建。')
bullet('内核自动枚举 serdev 子设备 serial0-0 → hci0；LE 扫描 reports=408（结构性零重编）。')

h('3.5 USB OTG / Type-C（WIP，受阻）', 2)
bullet('vendor DT 确认走原生 pmic-glink UCSI（qcom,ucsi-glink），非独立 TCPC。')
bullet('usb_otg.dtsi：pmic-glink compatible 增加 "qcom,sm8450-pmic-glink"；connector@0(usb-c-connector){port@0 → usb_1_dwc3_hs}；&usb_1_dwc3 dr_mode=otg + usb-role-switch + role-switch-default-mode=peripheral（保 NCM 不回归）。')
bullet('卡点：ADSP 的 pmic-glink UCSI 协议非标 → ucsi_glink 静默、typec 端口不生成、role-switch 停在 waiting_for_supplier（battmgr 的 unknown message 0x50 佐证）。')

h('3.6 Modem / MPSS（WIP，已冷启动）', 2)
bullet('&remoteproc_mpss（qcom,sm8450-mpss-pas）status=okay + firmware-name="modem.mdt"；依赖 mpss_mem(memory@8bc00000, 321MB)、AOSS qmp、smp2p-modem 均已在 DTB。')
bullet('原机 modem 固件（modem.mdt + modem.b00..b31 + modemr.jsn，105MB）stage 进 /lib/firmware。')
bullet('结果：手动 start → "Booting fw image modem.mdt" + "remote processor modem is now up"（state=running）—— MBA 认证/PAS-SCM 交权/mpss_mem 隔离已通；随后固件初始化停滞（DOG stalled init）→ crash/recover，待下一专项。')

# ===== 四、里程碑 =====
h('四、已完成的里程碑', 1)
table(['子系统', '状态', '要点'],
[
 ['基线/USB3/NCM/console/调频/thermal/ADC/RTC','✅','历史已验证'],
 ['ADSP remoteproc / GPU(Adreno730) / 电池充电','✅','历史已验证'],
 ['显示（DSI cmd+DSC 全屏）','✅','整屏纯色轮播无噪点'],
 ['触摸（FTS5/SPI4）','✅','中断/复位走 TLMM'],
 ['音频（CS35L41 双扬声器 TDM）','✅','连续纯音、双响（bf75e27）'],
 ['Wi-Fi（WCN6855 双频数据面）','✅','2.4G 零丢；5G 关联+ping'],
 ['蓝牙（WCN6855）','✅','hci0 + LE 408'],
 ['Modem / MPSS','🔶','MPSS 冷启动成功，init 停滞(DOG)'],
], widths=[6.5,2.0,8.0])

# ===== 五、WIP =====
h('五、进行中 / WIP（有技术定性与复现路径）', 1)
table(['项', '卡点', '下一步'],
[
 ['Modem/MPSS','冷启动后 DOG stalled init','补 rmtfs/tqftpserv/pd-mapper；核 modemr.jsn 成套/路径；核 ipa/irq'],
 ['5G 主动扫描','ath11k 自管理 + 通用BDF=BR域','用原机 bdwlan 重打包 board-2.bin（ath11k-bdencoder）'],
 ['USB OTG','ADSP pmic-glink UCSI 非标','需 vendor UCSI 协议/驱动适配'],
 ['Suspend/Resume','电池态 devices 级仍有驱动阻塞','需专用 UART 或持久 boot 下抓取证，再逐驱动剥离'],
 ['ramoops 取证','fastboot-boot-RAM 下区域被踩踏','需持久引导 + ramoops 高地址重定位'],
], widths=[3.2,5.5,8.0])

# ===== 六、构建与复现 =====
h('六、构建与复现', 1)
bullet('一键构建：bash scripts/BUILD_unified.sh release  → out/boot/thor-unified-release.img；debug  → 带 PM_DEBUG/DPM_WATCHDOG 的调试版。')
bullet('配置说明：scripts/CONFIG_NOTES.md（基线 vs 调试 config 差异；PSTORE/ramoops 两套都开）。')
bullet('验收：thor-unified-release.img 五项回归 PASS —— 显示/触摸/CS35L41 双扬声器/Wi-Fi/蓝牙 共存。')
bullet('内核配置：BT/HCIUART_SERDEV/HCIUART_QCA/BT_QCA、ATH11K(_PCI)、PCIE_QCOM、QRTR、QCOM_Q6V5_PAS 等已内建；构建树 /var/tmp/kbuild。')

# ===== 七、关键文件与提交 =====
h('七、关键文件与提交', 1)
bullet('scripts/ZR33_audio_card.sh —— DTB 拼装主脚本（base + 音频片段 + 追加 wifi/usb_otg/modem dtsi）')
bullet('scripts/wifi_nodes.dtsi / usb_otg.dtsi / modem.dtsi —— 各子系统设备树片段')
bullet('scripts/ZR20_final.sh —— base(含触摸/BT/PCIe/wl-en-hog) 生成')
bullet('scripts/BUILD_unified.sh / CONFIG_NOTES.md / E5_build_adsp.sh / init_p186.c / wifiscan.c')
bullet('提交主线：bf75e27(音频) · 7c9796c…2af171a(Wi-Fi) · 蓝牙 · af33872…ce4e336(工程固化/ramoops) · 11ea654(Modem MPSS)')
bullet('注：github 直连被墙，本地已提交；网络可用时在 Windows 侧 git push origin main。')

# ===== 八、风险与技术债 =====
h('八、风险 / 技术债 / 注意事项', 1)
bullet('wl-en-hog(gpio80 常高) + wlan-enable 下放 属 bring-up 权宜：做休眠唤醒/SSR 时须把 wlan 供电交还 pwrseq，并补 pcie-qcom link-down 处理。')
bullet('Wi-Fi 5G 当前为世界/BR 域被动扫描：需设备专属 bdwlan（原机 /vendor/firmware_mnt/image/qca6490/bdwlan.*）经 ath11k-bdencoder 重打包 board-2.bin。')
bullet('ramoops 在 fastboot-boot-RAM 工作流下重启即被踩踏，暂不可用作免串口取证；需持久引导(不建议拆 boot_b，宜放 userdata 镜像文件)。')
bullet('调试期大量 fastboot boot / 强制断电后，Android 侧触摸手势偶发失效，通常彻底关机冷启动可恢复；与主线刷写无关（分区未改）。')

doc.save(OUT)
print('SAVED', OUT, os.path.getsize(OUT))
