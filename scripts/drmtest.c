/*
 * drmtest.c - minimal DRM commit tool for thor display bring-up.
 * Opens /dev/dri/card1, finds a connected connector+mode, creates two dumb
 * buffers filled with vertical color bars (phase shifted), SETCRTC to fb0,
 * then page-flips between them. Each commit makes the DPU emit a frame so we
 * can (a) verify frame_done_cnt increments on HW and (b) visually confirm.
 * No libdrm: raw DRM uapi ioctls. Build with aarch64-linux-gnu-gcc -static.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>

static int fd;

static void fill_bars(uint8_t *buf, int w, int h, int pitch, int phase)
{
	int x, y;
	for (y = 0; y < h; y++) {
		uint32_t *row = (uint32_t *)(buf + (size_t)y * pitch);
		for (x = 0; x < w; x++) {
			int bar = (((x + phase) & 0x7fffffff) * 8) / w;
			uint32_t c;
			switch (bar & 7) {
			case 0: c = 0xFFFF0000; break;
			case 1: c = 0xFF00FF00; break;
			case 2: c = 0xFF0000FF; break;
			case 3: c = 0xFFFFFFFF; break;
			case 4: c = 0xFF000000; break;
			case 5: c = 0xFFFFFF00; break;
			case 6: c = 0xFF00FFFF; break;
			default: c = 0xFFFF00FF; break;
			}
			row[x] = c;
		}
	}
}

static uint32_t make_fb(int w, int h, int phase)
{
	struct drm_mode_create_dumb cd;
	struct drm_mode_map_dumb md;
	struct drm_mode_fb_cmd fc;
	uint8_t *buf;
	void *m;

	memset(&cd, 0, sizeof(cd));
	cd.width = w; cd.height = h; cd.bpp = 32;
	if (ioctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &cd)) {
		printf("create_dumb fail: %s\n", strerror(errno));
		return 0;
	}
	memset(&md, 0, sizeof(md));
	md.handle = cd.handle;
	if (ioctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &md)) {
		printf("map_dumb fail: %s\n", strerror(errno));
		return 0;
	}
	m = mmap(0, cd.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, md.offset);
	if (m == MAP_FAILED) {
		printf("mmap fail: %s\n", strerror(errno));
		return 0;
	}
	buf = (uint8_t *)m;
	fill_bars(buf, w, h, cd.pitch, phase);

	memset(&fc, 0, sizeof(fc));
	fc.width = w; fc.height = h; fc.pitch = cd.pitch;
	fc.bpp = 32; fc.depth = 24; fc.handle = cd.handle;
	if (ioctl(fd, DRM_IOCTL_MODE_ADDFB, &fc)) {
		printf("addfb fail: %s\n", strerror(errno));
		return 0;
	}
	printf("fb ok handle=%u fb=%u pitch=%u size=%u\n",
	       cd.handle, fc.fb_id, cd.pitch, cd.size);
	return fc.fb_id;
}

int main(void)
{
	struct drm_mode_card_res res;
	uint32_t crtcs[32], conns[32], encs[32], fbs[32];
	uint32_t crtc_id = 0, fb0, fb1;
	struct drm_mode_modeinfo mode;
	int conn_id = -1, enc_id = -1, i;

	setvbuf(stdout, NULL, _IONBF, 0);

	fd = open("/dev/dri/card1", O_RDWR);
	if (fd < 0) {
		printf("open card1 fail: %s\n", strerror(errno));
		return 1;
	}
	if (ioctl(fd, DRM_IOCTL_SET_MASTER, 0))
		printf("set_master: %s\n", strerror(errno));

	memset(&res, 0, sizeof(res));
	if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res)) {
		printf("getresources fail: %s\n", strerror(errno));
		return 1;
	}
	memset(crtcs, 0, sizeof(crtcs)); memset(conns, 0, sizeof(conns));
	memset(encs, 0, sizeof(encs)); memset(fbs, 0, sizeof(fbs));
	res.crtc_id_ptr = (uint64_t)(uintptr_t)crtcs;
	res.connector_id_ptr = (uint64_t)(uintptr_t)conns;
	res.encoder_id_ptr = (uint64_t)(uintptr_t)encs;
	res.fb_id_ptr = (uint64_t)(uintptr_t)fbs;
	if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res)) {
		printf("getresources2 fail: %s\n", strerror(errno));
		return 1;
	}
	printf("res: crtc=%u conn=%u enc=%u\n", res.count_crtcs, res.count_connectors, res.count_encoders);

	memset(&mode, 0, sizeof(mode));
	for (i = 0; i < (int)res.count_connectors; i++) {
		struct drm_mode_get_connector gc;
		struct drm_mode_modeinfo *modes;
		uint32_t *enc_ids, *props, *prop_vals, nmodes, nenc, nprops;

		memset(&gc, 0, sizeof(gc));
		gc.connector_id = conns[i];
		if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &gc))
			continue;
		printf("conn %u connection=%u count_modes=%u count_props=%u\n",
		       conns[i], gc.connection, gc.count_modes, gc.count_props);
		if (gc.connection != 1)
			continue;
		nmodes = gc.count_modes; nenc = gc.count_encoders; nprops = gc.count_props;
		modes = calloc(nmodes ? nmodes : 1, sizeof(*modes));
		enc_ids = calloc(nenc ? nenc : 1, sizeof(uint32_t));
		props = calloc(nprops ? nprops : 1, sizeof(uint32_t));
		prop_vals = calloc(nprops ? nprops : 1, sizeof(uint32_t));
		gc.modes_ptr = (uint64_t)(uintptr_t)modes; gc.count_modes = nmodes;
		gc.encoders_ptr = (uint64_t)(uintptr_t)enc_ids; gc.count_encoders = nenc;
		gc.props_ptr = (uint64_t)(uintptr_t)props; gc.prop_values_ptr = (uint64_t)(uintptr_t)prop_vals; gc.count_props = nprops;
		if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &gc)) {
			printf("conn %u 2nd get failed: %s\n", conns[i], strerror(errno));
			free(modes); free(enc_ids); free(props); free(prop_vals);
			continue;
		}
		if (gc.count_modes > 0) {
			conn_id = conns[i];
			mode = modes[0];
			enc_id = gc.encoder_id;
			free(modes); free(enc_ids); free(props); free(prop_vals);
			break;
		}
		free(modes); free(enc_ids); free(props); free(prop_vals);
	}
	if (conn_id < 0) {
		printf("no connected connector with mode\n");
		return 1;
	}
	printf("mode: %ux%u clock=%u\n", mode.hdisplay, mode.vdisplay, mode.clock);

	if (enc_id > 0) {
		struct drm_mode_get_encoder ge;
		memset(&ge, 0, sizeof(ge));
		ge.encoder_id = enc_id;
		if (!ioctl(fd, DRM_IOCTL_MODE_GETENCODER, &ge)) {
			printf("encoder %d possible_crtcs=0x%x crtc=%u\n",
			       enc_id, ge.possible_crtcs, ge.crtc_id);
			if (ge.crtc_id) {
				crtc_id = ge.crtc_id;
			} else {
				uint32_t b;
				for (b = 0; b < res.count_crtcs; b++)
					if (ge.possible_crtcs & (1u << b)) {
						crtc_id = crtcs[b];
						break;
					}
			}
		}
	}
	if (!crtc_id && res.count_crtcs)
		crtc_id = crtcs[0];
	if (!crtc_id) {
		printf("no crtc\n");
		return 1;
	}
	printf("using crtc %u\n", crtc_id);

	fb0 = make_fb(mode.hdisplay, mode.vdisplay, 0);
	fb1 = make_fb(mode.hdisplay, mode.vdisplay, mode.hdisplay / 4);
	if (!fb0 || !fb1)
		return 1;

	{
		struct drm_mode_crtc sc;
		uint32_t conn_ptr[1];
		conn_ptr[0] = conn_id;
		memset(&sc, 0, sizeof(sc));
		sc.crtc_id = crtc_id; sc.fb_id = fb0;
		sc.set_connectors_ptr = (uint64_t)(uintptr_t)conn_ptr;
		sc.count_connectors = 1;
		sc.mode = mode; sc.mode_valid = 1;
		if (ioctl(fd, DRM_IOCTL_MODE_SETCRTC, &sc)) {
			printf("setcrtc fail: %s\n", strerror(errno));
			return 1;
		}
		printf("SETCRTC ok fb=%u\n", fb0);
	}

	{
		struct pollfd pfd;
		pfd.fd = fd; pfd.events = POLLIN; pfd.revents = 0;
		for (i = 0; i < 30; i++) {
			struct drm_mode_crtc_page_flip pf;
			memset(&pf, 0, sizeof(pf));
			pf.crtc_id = crtc_id;
			pf.fb_id = (i & 1) ? fb1 : fb0;
			pf.flags = DRM_MODE_PAGE_FLIP_EVENT;
			pf.user_data = i;
			if (ioctl(fd, DRM_IOCTL_MODE_PAGE_FLIP, &pf)) {
				printf("pageflip %d fail: %s\n", i, strerror(errno));
				break;
			}
			if (poll(&pfd, 1, 500) > 0) {
				char evb[64];
				if (read(fd, evb, sizeof(evb)) < 0) { /* ignore */ }
			}
			usleep(200000);
		}
		printf("drmtest done (%d flips issued)\n", i);
	}
	return 0;
}
