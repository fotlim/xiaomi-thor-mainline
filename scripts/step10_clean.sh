#!/bin/bash
# step10_clean.sh — strip bring-up debug prints, keep functional code, rebuild modules.
set -e
K=/var/tmp/kbuild
export ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-
python3 - <<'PY'
K="/var/tmp/kbuild"
def patch(path, repls):
    p=K+"/"+path; s=open(p).read()
    for name,old,new,cnt in repls:
        c=s.count(old)
        assert c==cnt, (path,name,"found",c,"expected",cnt)
        s=s.replace(old,new)
    open(p,"w").write(s); print("patched",path)

# 1) q6apm.c: remove WR_BUFFER_DONE counter
patch("sound/soc/qcom/qdsp6/q6apm.c", [(
"WR_BUFFER_DONE", 
'''\tcase DATA_CMD_RSP_WR_SH_MEM_EP_DATA_BUFFER_DONE_V2:
\t\t{ static unsigned long _bd_cnt; _bd_cnt++;
\t\t  if (_bd_cnt <= 5 || (_bd_cnt % 50) == 0)
\t\t\tdev_info(dev, "APM WR_BUFFER_DONE #%lu status=%u\\n", _bd_cnt,
\t\t\t\t ((struct data_cmd_rsp_wr_sh_mem_ep_data_buffer_done_v2 *)data->payload)->status); }
\t\tif (!graph->ar_graph)''',
'''\tcase DATA_CMD_RSP_WR_SH_MEM_EP_DATA_BUFFER_DONE_V2:
\t\tif (!graph->ar_graph)''',1)])

# 2) q6apm-dai.c: remove fe_pad_scan + calls + graph_start/trigger debug
patch("sound/soc/qcom/qdsp6/q6apm-dai.c", [
("fe_pad_scan_fn",
'''static void fe_pad_scan(const char *tag)
{
\tstatic void __iomem *tlmm;
\tstatic const int pins[] = { 6, 10, 19, 20 };
\tunsigned int c0[4] = {0}, c1[4] = {0};
\tint i, n;
\tu32 v;

\tif (!tlmm)
\t\ttlmm = ioremap(0x03440000, 0x20000);
\tif (!tlmm)
\t\treturn;
\tfor (i = 0; i < 1000; i++)
\t\tfor (n = 0; n < 4; n++) {
\t\t\tv = readl(tlmm + 0x1000 * pins[n] + 0x04);
\t\t\tif (v & 1) c1[n]++; else c0[n]++;
\t\t}
\tpr_info("q6apm-dai PAD[%s] g6 c1=%u g10 c1=%u g19 c1=%u g20 c1=%u\\n",
\t\ttag, c1[0], c1[1], c1[2], c1[3]);
}

''', "", 1),
("gs_debug",
'''\tdev_info(dev, "q6apm-dai FE graph_start ret=%d\\n", ret);
\tfe_pad_scan("FE_GRAPHSTART");

''', "", 1),
("trig_debug",
'''\t\t\tret = q6apm_write_async(prtd->graph, prtd->pcm_count, 0, 0, 0);
\t\t\tdev_info(component->dev, "q6apm-dai trigger START write ret=%d\\n", ret);
\t\t\tfe_pad_scan("FE_TRIG");
\t\t\tmdelay(50);
\t\t\tfe_pad_scan("FE_TRIG50");
''',
'''\t\t\tret = q6apm_write_async(prtd->graph, prtd->pcm_count, 0, 0, 0);
''', 1),
])

# 3) q6apm-lpass-dais.c: remove prepare/graph_start debug
patch("sound/soc/qcom/qdsp6/q6apm-lpass-dais.c", [
("prep_dbg",
'''\tdev_info(dai->dev, "lpass prepare cfg: id=%d slot_mask=0x%x nslots=%u width=%u fmt=0x%x\\n",
\t\t dai->id, cfg->slot_mask, cfg->nslots_per_frame, cfg->slot_width, cfg->fmt);

\tdev_info(dai->dev, "lpass prepare: dai=%s id=%d stream=%d rate=%u ch=%u bw=%u\\n",
\t\t dai->name, dai->id, substream->stream,
\t\t cfg->sample_rate, cfg->num_channels, cfg->bit_width);

''', "", 1),
("gs_dbg",
'''\trc = q6apm_graph_start(dai_data->graph[dai->id]);
\tdev_info(dai->dev, "lpass graph_start dai=%s id=%d ret=%d\\n", dai->name, dai->id, rc);
\tif (rc < 0) {''',
'''\trc = q6apm_graph_start(dai_data->graph[dai->id]);
\tif (rc < 0) {''', 1),
])

# 4) audioreach.c: remove GRAPH_OPEN info + TDM_INTF_CFG debug
patch("sound/soc/qcom/qdsp6/audioreach.c", [
("graph_open_dbg",
'''\tdev_info(apm->dev, "GRAPH_OPEN info: nconn=%d FE-BE src=0x%x:p%u -> dst=0x%x:p%u\\n",
\t\t num_connections, info->src_mod_inst_id, info->src_mod_op_port_id,
\t\t info->dst_mod_inst_id, info->dst_mod_ip_port_id);

''', "", 1),
("tdmcfg_dbg",
'''\tdev_info(graph->dev, "TDM_INTF_CFG: lpaif=%u idx=%u sync_src=%u oe=%u mask=0x%x nslots=%u w=%u mode=%u inv=%u dly=%u lane=0x%x\\n",
\t\t intf_cfg->cfg.lpaif_type, intf_cfg->cfg.intf_idx,
\t\t intf_cfg->cfg.sync_src, intf_cfg->cfg.ctrl_data_out_enable,
\t\t intf_cfg->cfg.slot_mask, intf_cfg->cfg.nslots_per_frame,
\t\t intf_cfg->cfg.slot_width, intf_cfg->cfg.sync_mode,
\t\t intf_cfg->cfg.ctrl_invert_sync_pulse, intf_cfg->cfg.ctrl_sync_data_delay,
\t\t lane_cfg->cfg.lane_mask);

''', "", 1),
])

# 5) cs35l41-lib.c: remove pad_probe fn, dbg decls, PUP dump reads (2 blocks)
DUMP='''\t\t\tregmap_read(regmap, CS35L41_PLL_CLK_CTRL, &dbg_pll);
\t\t\tregmap_read(regmap, CS35L41_GLOBAL_CLK_CTRL, &dbg_glb);
\t\t\tregmap_read(regmap, CS35L41_PWR_CTRL1, &dbg_pwr1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS1, &dbg_raw1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS2, &dbg_raw2);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_STATUS1, &dbg_st1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS3, &dbg_raw3);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_STATUS3, &dbg_st3);
\t\t\tregmap_read(regmap, CS35L41_PWR_CTRL2, &dbg_pwr2);
\t\t\tdev_err(dev, "PUP dump: b_type=%d pll=0x%x glb=0x%x pwr1=0x%x raw1=0x%x raw2=0x%x st1=0x%x raw3=0x%x st3=0x%x pwr2=0x%x PLL_LOCK=%d\\n",
\t\t\t\tb_type, dbg_pll, dbg_glb, dbg_pwr1, dbg_raw1, dbg_raw2, dbg_st1,
\t\t\t\tdbg_raw3, dbg_st3, dbg_pwr2, !!(dbg_raw3 & CS35L41_PLL_LOCK));
\t\t\tregmap_read(regmap, CS35L41_IRQ1_RAW_STATUS4, &dbg_raw1);
\t\t\tregmap_read(regmap, CS35L41_IRQ1_STATUS4, &dbg_raw2);
\t\t\tregmap_read(regmap, CS35L41_GPIO_STATUS1, &dbg_pwr1);
\t\t\tregmap_read(regmap, CS35L41_TST_FS_MON0, &dbg_pll);
\t\t\tregmap_read(regmap, CS35L41_PLL_OVR, &dbg_glb);
\t\t\tdev_err(dev, "PUP dump2: raw4=0x%x st4=0x%x gpio=0x%x fsmon0=0x%x pllovr=0x%x\\n",
\t\t\t\tdbg_raw1, dbg_raw2, dbg_pwr1, dbg_pll, dbg_glb);
'''
patch("sound/soc/codecs/cs35l41-lib.c", [
("pad_probe_fn",
'''static void __maybe_unused cs35l41_pad_probe(struct device *dev)
{
\tstatic void __iomem *tlmm;
\tstatic const int pins[] = { 6, 10, 19, 20 };
\tunsigned int c0[4] = {0}, c1[4] = {0};
\tint i, n;
\tu32 v;

\tif (!tlmm)
\t\ttlmm = ioremap(0x03440000, 0x20000);
\tif (!tlmm) {
\t\tdev_err(dev, "PAD probe: ioremap failed\\n");
\t\treturn;
\t}
\tfor (i = 0; i < 2000; i++)
\t\tfor (n = 0; n < 4; n++) {
\t\t\tv = readl(tlmm + 0x1000 * pins[n] + 0x04);
\t\t\tif (v & 1) c1[n]++; else c0[n]++;
\t\t}
\tdev_err(dev, "PAD scan g6 c0=%u c1=%u | g10 c0=%u c1=%u | g19 c0=%u c1=%u | g20 c0=%u c1=%u\\n",
\t\tc0[0], c1[0], c0[1], c1[1], c0[2], c1[2], c0[3], c1[3]);
}

''', "", 1),
("dbg_decls",
'''\tunsigned int dbg_pll, dbg_glb, dbg_pwr1, dbg_raw1, dbg_raw2, dbg_st1;
\tunsigned int dbg_raw3, dbg_st3, dbg_pwr2;
''', "", 1),
("dump_blocks", DUMP,
'''\t\t\tdev_err(dev, "PUP timeout ret=%d\\n", ret);
''', 2),
("timeout_dup",
'''
\t\tif (ret) {
\t\t\tdev_err(dev, "PUP timeout (step9 no-bypass) ret=%d\\n", ret);
\t\t}
''', "", 1),
])

# 6) pinctrl-lpass-lpi.c: remove readback prints
patch("drivers/pinctrl/qcom/pinctrl-lpass-lpi.c", [
("setmux_dbg",
'''\tu32p_replace_bits(&val, i, LPI_GPIO_FUNCTION_MASK);
\tlpi_gpio_write(pctrl, pin, LPI_GPIO_CFG_REG, val);
\tif (pin >= 19 && pin <= 22) {
\t\tu32 rb = lpi_gpio_read(pctrl, pin, LPI_GPIO_CFG_REG);
\t\tdev_info(pctrl->dev, "tdm_ibit pinctrl set_mux pin=%d func_idx=%d wr=0x%x rb=0x%x (FUNC=%u OE=%u DRV=%u PULL=%u)\\n",
\t\t\t pin, i, val, rb, (rb >> 2) & 0xf, (rb >> 9) & 1, (rb >> 6) & 7, rb & 3);
\t}
''',
'''\tu32p_replace_bits(&val, i, LPI_GPIO_FUNCTION_MASK);
\tlpi_gpio_write(pctrl, pin, LPI_GPIO_CFG_REG, val);
''', 1),
("cfgset_dbg",
'''\tlpi_gpio_write(pctrl, group, LPI_GPIO_CFG_REG, val);
\tif (g->pin >= 19 && g->pin <= 22) {
\t\tu32 rb = lpi_gpio_read(pctrl, group, LPI_GPIO_CFG_REG);
\t\tdev_info(pctrl->dev, "tdm_ibit pinctrl cfg_set pin=%u wr=0x%x rb=0x%x (FUNC=%u OE=%u DRV=%u PULL=%u)\\n",
\t\t\t g->pin, val, rb, (rb >> 2) & 0xf, (rb >> 9) & 1, (rb >> 6) & 7, rb & 3);
\t}
\tmutex_unlock(&pctrl->lock);''',
'''\tlpi_gpio_write(pctrl, group, LPI_GPIO_CFG_REG, val);
\tmutex_unlock(&pctrl->lock);''', 1),
])
print("ALL CLEANUP PATCHES OK")
PY
echo "=== rebuild affected modules ==="
cd $K
make -j4 KBUILD_MODPOST_WARN=1 \
  sound/soc/qcom/qdsp6/snd-q6apm.ko \
  sound/soc/qcom/qdsp6/q6apm-dai.ko \
  sound/soc/qcom/qdsp6/q6apm-lpass-dais.ko \
  sound/soc/codecs/snd-soc-cs35l41-lib.ko \
  drivers/pinctrl/qcom/pinctrl-lpass-lpi.ko 2>&1 | tail -8
echo "=== copy to audio-modules-full ==="
O=/mnt/f/thor/work/dts-mainline/out
for f in sound/soc/qcom/qdsp6/snd-q6apm.ko sound/soc/qcom/qdsp6/q6apm-dai.ko sound/soc/qcom/qdsp6/q6apm-lpass-dais.ko sound/soc/codecs/snd-soc-cs35l41-lib.ko drivers/pinctrl/qcom/pinctrl-lpass-lpi.ko; do cp -v "$K/$f" "$O/audio-modules-full/$(basename $f)"; done
echo "=== verify debug strings gone from ko ==="
for m in snd-q6apm q6apm-dai q6apm-lpass-dais snd-soc-cs35l41-lib; do echo -n "$m: "; strings "$O/audio-modules-full/$m.ko" | grep -cE "WR_BUFFER_DONE|PAD\[|PUP dump|TDM_INTF_CFG:|GRAPH_OPEN info|lpass prepare|tdm_ibit pinctrl" || true; done
