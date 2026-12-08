#include <stdio.h>
#include <string.h>
#include <tinyalsa/asoundlib.h>

static const char *tdm_names[] = {
	"TERTIARY_TDM_RX_0 Audio Mixer MultiMedia1",
	"TERTIARY_TDM_RX_0 Audio Mixer MultiMedia2",
	NULL
};
static const char *rx_names[] = {
	"RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia1",
	"RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia2",
	NULL
};

static void setone(struct mixer *m, const char *name, int val)
{
	struct mixer_ctl *c = mixer_get_ctl_by_name(m, name);
	int j, n, r = 0;

	if (!c) {
		printf("missing: %s\n", name);
		return;
	}
	n = mixer_ctl_get_num_values(c);
	for (j = 0; j < n; j++)
		r |= mixer_ctl_set_value(c, j, val);
	printf("set %s = %d x%d (ret=%d)\n", name, val, n, r);
}

static void setall(struct mixer *m, const char **names, int val)
{
	int i;

	for (i = 0; names[i]; i++)
		setone(m, names[i], val);
}

int main(int argc, char **argv)
{
	struct mixer *m = mixer_open(0);
	const char *mode = (argc > 1) ? argv[1] : "all";

	if (!m) {
		printf("mixer open failed\n");
		return 1;
	}
	if (!strcmp(mode, "mm1")) {
		/* graph_info holds a SINGLE FE-BE link. Each FE module may only be
		 * connected to ONE device. Route only MultiMedia1 -> TDM, disable RX. */
		setone(m, "RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia1", 0);
		setone(m, "RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia2", 0);
		setone(m, "TERTIARY_TDM_RX_0 Audio Mixer MultiMedia2", 0);
		setone(m, "TERTIARY_TDM_RX_0 Audio Mixer MultiMedia1", 1);
	} else if (!strcmp(mode, "rx")) {
		setall(m, tdm_names, 0);
		setall(m, rx_names, 1);
	} else if (!strcmp(mode, "tdm")) {
		setall(m, tdm_names, 1);
		setall(m, rx_names, 0);
	} else {
		setall(m, tdm_names, 1);
		setall(m, rx_names, 1);
	}
	mixer_close(m);
	return 0;
}
