#include <stdio.h>
#include <tinyalsa/asoundlib.h>

int main(void)
{
	struct mixer *m = mixer_open(0);
	const char *names[] = {
		"TERTIARY_TDM_RX_0 Audio Mixer MultiMedia1",
		"TERTIARY_TDM_RX_0 Audio Mixer MultiMedia2",
		"RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia1",
		"RX_CODEC_DMA_RX_0 Audio Mixer MultiMedia2",
		"MultiMedia1",
		"MultiMedia2",
		NULL
	};
	int i;

	if (!m) {
		printf("mixer open failed\n");
		return 1;
	}

	for (i = 0; names[i]; i++) {
		struct mixer_ctl *c = mixer_get_ctl_by_name(m, names[i]);
		int j, n, r = 0;

		if (!c) {
			printf("missing: %s\n", names[i]);
			continue;
		}
		n = mixer_ctl_get_num_values(c);
		for (j = 0; j < n; j++)
			r |= mixer_ctl_set_value(c, j, 1);
		printf("set %s = 1 x%d (ret=%d)\n", names[i], n, r);
	}

	mixer_close(m);
	return 0;
}
