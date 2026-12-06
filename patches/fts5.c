// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal ST FingerTipS SPI driver for Xiaomi thor with resident SALIXP FW.
 * Wire format: MiCode/Xiaomi_Kernel_OpenSource fa4513e61931, fts_spi
 * (fts.c, fts_lib/{ftsHardware.h,ftsSoftware.h,ftsCore.c}). The Thor FTB
 * header's target bytes are 36 40, SVN 0x5165, FW 0x31. No firmware load,
 * flash, bootloader recovery or forced 3-wire -> 4-wire register writes.
 */
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/input/touchscreen.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>
#include <linux/spi/spi.h>
#include <linux/unaligned.h>

#define FTS5_FIFO_READ		0x87
#define FTS5_EVENT_SIZE		8
#define FTS5_FIFO_DEPTH		32
#define FTS5_EVENT_OFFSET	2	/* opcode + one dummy byte */
#define FTS5_BUF_SIZE		(FTS5_EVENT_OFFSET + FTS5_EVENT_SIZE)
#define FTS5_SLOTS		10
#define FTS5_WIDTH		1440
#define FTS5_HEIGHT		3200
#define FTS5_SUBPIXELS		10

static const u8 fts5_hw_id_cmd[8] = { 0xfb, 0x20, 0, 0, 0, 0, 0, 0 };
static const u8 fts5_diag_cmd[8] = { 0x87, 0, 0, 0, 0, 0, 0, 0 };
static const u8 fts5_scan_cmd[] = { 0xa0, 0x00, 0x01 };
static const u8 fts5_fifo_cmd[FTS5_BUF_SIZE] = { FTS5_FIFO_READ };

struct fts5_data {
	struct spi_device *spi;
	struct input_dev *input;
	struct touchscreen_properties prop;
	struct gpio_desc *reset;
	struct regulator *vdd;
	struct regulator *avdd;
	u8 *tx;
	u8 *rx;
	unsigned int empty_irqs;
};

/* Probe owns both buffers until the IRQ is requested; then only its thread
 * uses them. One full-duplex transfer per command, no inter-transfer CS gap.
 */
static int fts5_xfer(struct fts5_data *ts, const u8 *cmd, size_t len)
{
	struct spi_transfer xfer = {
		.tx_buf = ts->tx,
		.rx_buf = ts->rx,
		.len = len,
		.delay = { .value = 10, .unit = SPI_DELAY_UNIT_USECS },
	};
	struct spi_message msg;
	int ret;

	if (WARN_ON_ONCE(len > FTS5_BUF_SIZE))
		return -EINVAL;
	memcpy(ts->tx, cmd, len);
	memset(ts->rx, 0xa5, len);
	spi_message_init_with_transfers(&msg, &xfer, 1);
	ret = spi_sync(ts->spi, &msg);
	if (ret)
		return ret;
	return msg.actual_length == len ? 0 : -EIO;
}

static int fts5_verify_id(struct fts5_data *ts)
{
	int i, ret, id_ret = 0;
	unsigned int matches = 0;
	u16 first_diag = 0;

	/* The two ID bytes are read together, after a single dummy byte. */
	for (i = 0; i < 3; i++) {
		ret = fts5_xfer(ts, fts5_hw_id_cmd, sizeof(fts5_hw_id_cmd));
		if (ret) {
			dev_warn(&ts->spi->dev, "HW ID read %d: %d\n", i + 1, ret);
			id_ret = ret;
		} else {
			dev_info(&ts->spi->dev, "HW ID read %d (fb@20000000): %*ph\n",
				 i + 1, 2, ts->rx + 6);
			if (ts->rx[6] != 0x36 || ts->rx[7] != 0x40)
				id_ret = -ENODEV;
		}
		usleep_range(3000, 5000);
	}

	/* Additional requested 8-clock-byte diagnostic, NOT an alternate ID
	 * register on this chip: 0x87 consumes FIFO data. Run only at probe,
	 * before scanning; never mistake FIFO payload for a verified device.
	 */
	for (i = 0; i < 2; i++) {
		u16 sample;

		ret = fts5_xfer(ts, fts5_diag_cmd, sizeof(fts5_diag_cmd));
		if (ret) {
			dev_warn(&ts->spi->dev, "87@0 diagnostic %d: %d\n", i + 1, ret);
			continue;
		}
		sample = get_unaligned_be16(ts->rx + 6);
		if (!i)
			first_diag = sample;
		if (sample == first_diag && (sample == 0x3652 || sample == 0x3650))
			matches++;
		dev_info(&ts->spi->dev, "87@0 diagnostic %d RX=%*ph tail=%04x\n",
			 i + 1, 8, ts->rx, sample);
		usleep_range(3000, 5000);
	}
	if (matches == 2)
		dev_info(&ts->spi->dev, "repeated 87@0 diagnostic match (not HW ID)\n");
	return id_ret;
}

static int fts5_read_event(struct fts5_data *ts)
{
	return fts5_xfer(ts, fts5_fifo_cmd, sizeof(fts5_fifo_cmd));
}

static int fts5_start_scan(struct fts5_data *ts)
{
	const u8 *ev = ts->rx + FTS5_EVENT_OFFSET;
	int i, ret;

	/* The short diagnostic may have partially consumed the reset event.
	 * Start from a fresh FIFO and verify FW booted from resident flash.
	 */
	gpiod_set_value_cansleep(ts->reset, 1);
	usleep_range(10000, 12000);
	gpiod_set_value_cansleep(ts->reset, 0);
	for (i = 0; i < 100; i++) {
		usleep_range(2000, 3000);
		ret = fts5_read_event(ts);
		if (ret)
			return ret;
		if (ev[0] == 0x03)
			break;
	}
	if (i == 100)
		return -ETIMEDOUT;

	ret = fts5_xfer(ts, fts5_scan_cmd, sizeof(fts5_scan_cmd));
	if (ret)
		return ret;

	/* Require the FW's status echo, not a successful SPI submission. */
	for (i = 0; i < 100; i++) {
		usleep_range(2000, 3000);
		ret = fts5_read_event(ts);
		if (ret)
			return ret;
		if (ev[0] == 0x43 && ev[1] == 0x01 &&
		    !memcmp(ev + 2, fts5_scan_cmd, sizeof(fts5_scan_cmd)))
			return 0;
	}
	return -ETIMEDOUT;
}

static void fts5_release_slots(struct fts5_data *ts)
{
	int i;

	for (i = 0; i < FTS5_SLOTS; i++) {
		input_mt_slot(ts->input, i);
		input_mt_report_slot_state(ts->input, MT_TOOL_FINGER, false);
	}
	input_mt_sync_frame(ts->input);
	input_sync(ts->input);
}

static int fts5_report_event(struct fts5_data *ts, const u8 *ev)
{
	/* Bits [3:2] of a point event can also carry contact size. */
	u8 event = ev[0] & 0xf3;
	u8 slot = ev[1] >> 4, type = ev[1] & 0xf;
	unsigned int x, y;

	if (ev[0] == 0x03 || ev[0] == 0xf3) /* unexpected reset / FW error */
		return -EIO;
	if (event != 0x13 && event != 0x23 && event != 0x33)
		return 0;	/* non-pointer status/debug/FOD events */
	if (slot >= FTS5_SLOTS)
		return 0;

	input_mt_slot(ts->input, slot);
	if (event == 0x33 || (type != 1 && type != 2)) {
		input_mt_report_slot_state(ts->input, MT_TOOL_FINGER, false);
	} else {
		/* Thor's resident FW sends little-endian, 10x super-resolution. */
		x = get_unaligned_le16(ev + 2) / FTS5_SUBPIXELS;
		y = get_unaligned_le16(ev + 4) / FTS5_SUBPIXELS;
		input_mt_report_slot_state(ts->input, MT_TOOL_FINGER, true);
		touchscreen_report_pos(ts->input, &ts->prop,
				       min(x, ts->prop.max_x), min(y, ts->prop.max_y), true);
	}
	/* FIFO entries are deltas, not full slot snapshots. */
	input_mt_sync_frame(ts->input);
	input_sync(ts->input);
	return 0;
}

static irqreturn_t fts5_irq_thread(int irq, void *data)
{
	struct fts5_data *ts = data;
	const u8 *ev = ts->rx + FTS5_EVENT_OFFSET;
	int n, ret;

	for (n = 0; n < 2 * FTS5_FIFO_DEPTH; n++) {
		ret = fts5_read_event(ts);
		if (ret)
			goto fault;
		if (!ev[0]) {
			if (n || ++ts->empty_irqs < 3)
				return IRQ_HANDLED;
			ret = -ENODATA;
			goto fault;
		}
		ts->empty_irqs = 0;
		ret = fts5_report_event(ts, ev);
		if (ret)
			goto fault;
	}
	ret = -EOVERFLOW;
fault:
	/* Level-low + ONESHOT unmasks on return. Don't repeatedly enter with
	 * a stuck line, an unreadable FIFO, or an unresponsive controller.
	 */
	disable_irq_nosync(irq);
	fts5_release_slots(ts);
	dev_err(&ts->spi->dev, "IRQ masked after FIFO fault %d; rebind to retry\n", ret);
	return IRQ_HANDLED;
}

static void fts5_power_off(void *data)
{
	struct fts5_data *ts = data;

	gpiod_set_value_cansleep(ts->reset, 1);
	regulator_disable(ts->avdd);
	regulator_disable(ts->vdd);
}

static int fts5_probe(struct spi_device *spi)
{
	struct device *dev = &spi->dev;
	struct fts5_data *ts;
	struct input_dev *input;
	int ret;

	if (spi->irq <= 0)
		return dev_err_probe(dev, -EINVAL, "missing level-low touchscreen IRQ\n");
	if (spi->mode & (SPI_CPOL | SPI_CPHA | SPI_3WIRE | SPI_LSB_FIRST | SPI_CS_HIGH))
		return dev_err_probe(dev, -EINVAL, "need mode 0 and native 4-wire SPI\n");
	spi->bits_per_word = 8;
	ret = spi_setup(spi);
	if (ret)
		return dev_err_probe(dev, ret, "SPI setup\n");

	ts = devm_kzalloc(dev, sizeof(*ts), GFP_KERNEL);
	if (!ts)
		return -ENOMEM;
	ts->spi = spi;
	/* Separate kmalloc objects: DMA-safe, no cache-line sharing with state. */
	ts->tx = devm_kmalloc(dev, FTS5_BUF_SIZE, GFP_KERNEL);
	ts->rx = devm_kmalloc(dev, FTS5_BUF_SIZE, GFP_KERNEL);
	if (!ts->tx || !ts->rx)
		return -ENOMEM;

	ts->vdd = devm_regulator_get(dev, "vdd");
	if (IS_ERR(ts->vdd))
		return dev_err_probe(dev, PTR_ERR(ts->vdd), "vdd\n");
	ts->avdd = devm_regulator_get(dev, "avdd");
	if (IS_ERR(ts->avdd))
		return dev_err_probe(dev, PTR_ERR(ts->avdd), "avdd\n");
	/* GPIO_ACTIVE_LOW: requested logical high asserts physical reset low. */
	ts->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ts->reset))
		return dev_err_probe(dev, PTR_ERR(ts->reset), "reset GPIO\n");

	ret = regulator_enable(ts->vdd);
	if (ret)
		return dev_err_probe(dev, ret, "enable vdd\n");
	usleep_range(2000, 3000);
	ret = regulator_enable(ts->avdd);
	if (ret) {
		regulator_disable(ts->vdd);
		return dev_err_probe(dev, ret, "enable avdd\n");
	}
	/* LIFO cleanup frees/synchronizes the IRQ before input and power. */
	ret = devm_add_action_or_reset(dev, fts5_power_off, ts);
	if (ret)
		return ret;
	usleep_range(10000, 12000);
	gpiod_set_value_cansleep(ts->reset, 0);
	msleep(40);

	ret = fts5_verify_id(ts);
	if (ret)
		return dev_err_probe(dev, ret, "no verified Thor HW ID; no input or IRQ\n");
	ret = fts5_start_scan(ts);
	if (ret)
		return dev_err_probe(dev, ret, "resident FW ready/scan check failed; no input or IRQ\n");

	input = devm_input_allocate_device(dev);
	if (!input)
		return -ENOMEM;
	ts->input = input;
	input->name = "ST FTM5 Thor touchscreen";
	input->id.bustype = BUS_SPI;
	input_set_abs_params(input, ABS_MT_POSITION_X, 0, FTS5_WIDTH - 1, 0, 0);
	input_set_abs_params(input, ABS_MT_POSITION_Y, 0, FTS5_HEIGHT - 1, 0, 0);
	touchscreen_parse_properties(input, true, &ts->prop);
	ret = input_mt_init_slots(input, FTS5_SLOTS, INPUT_MT_DIRECT);
	if (ret)
		return ret;
	ret = input_register_device(input);
	if (ret)
		return ret;
	ret = devm_request_threaded_irq(dev, spi->irq, NULL, fts5_irq_thread,
					IRQF_TRIGGER_LOW | IRQF_ONESHOT, dev_name(dev), ts);
	if (ret)
		return dev_err_probe(dev, ret, "request touchscreen IRQ\n");
	dev_info(dev, "Thor HW ID 36 40 and scan echo verified, IRQ %d\n", spi->irq);
	return 0;
}

static const struct of_device_id fts5_of_match[] = {
	{ .compatible = "st,fts5" },
	{ }
};
MODULE_DEVICE_TABLE(of, fts5_of_match);

static struct spi_driver fts5_driver = {
	.driver = {
		.name = "fts5",
		.of_match_table = fts5_of_match,
	},
	.probe = fts5_probe,
};
module_spi_driver(fts5_driver);

MODULE_DESCRIPTION("STMicroelectronics FingerTipS SPI touchscreen for Xiaomi thor");
MODULE_LICENSE("GPL");
