/* s24play (diagnostic): try several PCM configs, print open result for each,
 * play a 1 kHz tone on the first that opens. Purpose: disambiguate whether the
 * FE rejects S24_LE itself or just certain period/buffer configs.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <tinyalsa/asoundlib.h>

#define CH 2
#define RATE 48000
#define FREQ 1000.0
#define SECS 3

static int play_on(struct pcm *pcm, enum pcm_format fmt, unsigned int period)
{
	unsigned int bps = pcm_format_to_bits(fmt) / 8;
	unsigned int total = RATE * SECS, done = 0, i;
	unsigned char *buf = malloc(period * CH * bps);
	double phase = 0.0, dphase = 2.0 * M_PI * FREQ / (double)RATE;
	int ret = 0;

	if (!buf) return -1;
	while (done < total) {
		for (i = 0; i < period; i++) {
			double sv = sin(phase);
			phase += dphase; if (phase > 2*M_PI) phase -= 2*M_PI;
			if (fmt == PCM_FORMAT_S16_LE) {
				int16_t s = (int16_t)(sv * 32767.0);
				int16_t *p = (int16_t *)(buf + (size_t)i*CH*bps);
				p[0] = s; p[1] = s;
			} else { /* S24_LE / S32_LE : 32-bit word, value in low bits */
				int32_t s = (int32_t)(sv * (fmt==PCM_FORMAT_S24_LE ? 8388607.0 : 2147483647.0));
				int32_t *p = (int32_t *)(buf + (size_t)i*CH*bps);
				p[0] = s; p[1] = s;
			}
		}
		ret = pcm_writei(pcm, buf, period);
		if (ret < 0) {
			if (ret == -EPIPE) continue;
			printf("s24play: writei err %d (%s)\n", ret, pcm_get_error(pcm));
			break;
		}
		done += period;
	}
	printf("s24play: played %u/%u frames\n", done, total);
	free(buf);
	return ret;
}

int main(int argc, char **argv)
{
	unsigned int card = 0, dev = 0;
	struct { enum pcm_format fmt; unsigned int period, count; const char *nm; } t[] = {
		{ PCM_FORMAT_S24_LE, 480,  8, "S24_LE 480x8"  },
		{ PCM_FORMAT_S24_LE, 256,  8, "S24_LE 256x8"  },
		{ PCM_FORMAT_S24_LE, 1024, 4, "S24_LE 1024x4" },
		{ PCM_FORMAT_S16_LE, 480,  8, "S16_LE 480x8"  },
	};
	int i, n = sizeof(t)/sizeof(t[0]);

	if (argc > 1) card = atoi(argv[1]);
	if (argc > 2) dev = atoi(argv[2]);

	for (i = 0; i < n; i++) {
		struct pcm_config cfg; struct pcm *pcm;
		memset(&cfg, 0, sizeof(cfg));
		cfg.channels = CH; cfg.rate = RATE;
		cfg.period_size = t[i].period; cfg.period_count = t[i].count;
		cfg.format = t[i].fmt;
		pcm = pcm_open(card, dev, PCM_OUT, &cfg);
		if (pcm && pcm_is_ready(pcm)) {
			printf("s24play: [%s] OPEN OK\n", t[i].nm);
			play_on(pcm, t[i].fmt, t[i].period);
			pcm_close(pcm);
			printf("s24play: done (used config %s)\n", t[i].nm);
			return 0;
		}
		printf("s24play: [%s] open FAILED: %s\n", t[i].nm,
		       pcm ? pcm_get_error(pcm) : "null");
		if (pcm) pcm_close(pcm);
	}
	printf("s24play: all configs failed\n");
	return 1;
}
