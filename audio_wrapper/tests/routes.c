// SPDX-License-Identifier: Apache-2.0
// Run in a disposable writable directory, without loading either vendor HAL.
#define MARKER "./test-ble"
#include "../primary.c"
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>

static audio_hw_device_t cupid, hbg;
static struct audio_stream_in local_stream, ble_stream;
static bool fail;
static int local_closed, ble_closed;

static int fake_open(audio_hw_device_t *d, audio_io_handle_t h, audio_devices_t dev,
                     struct audio_config *cfg, struct audio_stream_in **out,
                     audio_input_flags_t flags, const char *addr, audio_source_t src) {
    if (d == &hbg && fail) {
        cfg->sample_rate = 1;
        return -EINVAL;
    }
    assert(cfg->sample_rate != 1);
    *out = d == &hbg ? &ble_stream : &local_stream;
    return 0;
}

static void fake_close(audio_hw_device_t *d, struct audio_stream_in *s) {
    if (d == &hbg) { assert(s == &ble_stream); ++ble_closed; }
    else { assert(d == &cupid && s == &local_stream); ++local_closed; }
}

static void check(audio_devices_t dev, audio_source_t src, unsigned rate, bool expect) {
    struct audio_config cfg = { .sample_rate = rate, .channel_mask = AUDIO_CHANNEL_IN_MONO,
                                .format = AUDIO_FORMAT_PCM_16_BIT };
    struct audio_stream_in *out = NULL;
    assert(!open_input(&cupid, 0, dev, &cfg, &out, 0, "", src));
    assert(out == (expect ? &ble_stream : &local_stream));
    assert(cfg.sample_rate == rate);
    close_input(&cupid, out);
    assert(!remote);
}

int main(void) {
    primary_open = hbg.open_input_stream = fake_open;
    primary_close = hbg.close_input_stream = fake_close;
    ble = &hbg;
    const audio_devices_t mic = AUDIO_DEVICE_IN_BUILTIN_MIC;
    check(mic, AUDIO_SOURCE_MIC, 16000, false);
    int fd = open(MARKER, O_CREAT | O_EXCL | O_WRONLY, 0600);
    assert(fd >= 0);
    close(fd);
    check(mic, AUDIO_SOURCE_VOICE_RECOGNITION, 16000, true);
    check(mic, AUDIO_SOURCE_MIC, 16000, true);
    check(mic, AUDIO_SOURCE_MIC, 48000, false);
    check(mic, AUDIO_SOURCE_VOICE_COMMUNICATION, 16000, false);
    check(AUDIO_DEVICE_IN_WIRED_HEADSET, AUDIO_SOURCE_MIC, 16000, false);
    check(AUDIO_DEVICE_IN_USB_DEVICE, AUDIO_SOURCE_MIC, 16000, false);
    check(AUDIO_DEVICE_IN_BLUETOOTH_SCO_HEADSET, AUDIO_SOURCE_MIC, 16000, false);
    fail = true;
    check(mic, AUDIO_SOURCE_MIC, 16000, false);
    ble = NULL;
    check(mic, AUDIO_SOURCE_MIC, 16000, false);
    assert(!unlink(MARKER));
    assert(local_closed == 8 && ble_closed == 2);
    puts("PASS: 10 input routes, fallback configuration and close ownership");
    return 0;
}
