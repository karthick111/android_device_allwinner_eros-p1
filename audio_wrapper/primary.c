// SPDX-License-Identifier: Apache-2.0
#include <android/log.h>
#include <dlfcn.h>
#include <errno.h>
#include <hardware/audio.h>
#include <pthread.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef MARKER
#define MARKER "/data/vendor/HBG/ble"
#endif
#define WARN(...) __android_log_print(ANDROID_LOG_WARN, "X9AudioHAL", __VA_ARGS__)

// Keep Cupid's device and stream objects intact: its callbacks cast them to
// private structs. Only intercept creation and destruction of input streams.
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static audio_hw_device_t *primary, *ble;
static struct audio_stream_in *remote;
static __typeof__(primary->open_input_stream) primary_open;
static __typeof__(primary->close_input_stream) primary_close;
static __typeof__(primary->common.close) primary_release;

static bool use_remote(audio_devices_t device, const struct audio_config *cfg,
                       audio_input_flags_t flags, audio_source_t source) {
    struct stat st;
    return device == AUDIO_DEVICE_IN_BUILTIN_MIC &&
           (source == AUDIO_SOURCE_MIC || source == AUDIO_SOURCE_DEFAULT ||
            source == AUDIO_SOURCE_VOICE_RECOGNITION) &&
           !(flags & (AUDIO_INPUT_FLAG_MMAP_NOIRQ | AUDIO_INPUT_FLAG_HW_HOTWORD)) &&
           cfg->format == AUDIO_FORMAT_PCM_16_BIT &&
           cfg->channel_mask == AUDIO_CHANNEL_IN_MONO && cfg->sample_rate == 16000 &&
           lstat(MARKER, &st) == 0 && S_ISREG(st.st_mode);
}

static int open_input(audio_hw_device_t *dev, audio_io_handle_t handle,
                      audio_devices_t device, struct audio_config *cfg,
                      struct audio_stream_in **out, audio_input_flags_t flags,
                      const char *address, audio_source_t source) {
    if (!cfg || !out) return -EINVAL;
    pthread_mutex_lock(&lock);
    if (ble && !remote && use_remote(device, cfg, flags, source)) {
        struct audio_config trial = *cfg;
        struct audio_stream_in *stream = NULL;
        int rc = ble->open_input_stream(ble, handle, device, &trial, &stream,
                                        flags, address, source);
        if (!rc && stream) {
            remote = *out = stream;
            *cfg = trial;
            pthread_mutex_unlock(&lock);
            return 0;
        }
        WARN("BLE capture unavailable (%d), using Cupid", rc);
    }
    pthread_mutex_unlock(&lock);
    return primary_open(dev, handle, device, cfg, out, flags, address, source);
}

static void close_input(audio_hw_device_t *dev, struct audio_stream_in *stream) {
    pthread_mutex_lock(&lock);
    if (stream && stream == remote) {
        ble->close_input_stream(ble, stream);
        remote = NULL;
        pthread_mutex_unlock(&lock);
        return;
    }
    pthread_mutex_unlock(&lock);
    primary_close(dev, stream);
}

static int release_device(hw_device_t *dev) {
    pthread_mutex_lock(&lock);
    primary->open_input_stream = primary_open;
    primary->close_input_stream = primary_close;
    dev->close = primary_release;
    if (remote) ble->close_input_stream(ble, remote);
    if (ble) audio_hw_device_close(ble);
    remote = NULL;
    ble = NULL;
    primary = NULL;
    int rc = primary_release(dev);
    pthread_mutex_unlock(&lock);
    return rc;
}

// Resolve the exact vendor libraries. Generic primary lookup would recurse.
// Keep the modules resident for the lifetime of the HAL process.
static int load(const char *path, audio_hw_device_t **out) {
    void *so = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!so) {
        WARN("%s: %s", path, dlerror());
        return -ENOENT;
    }
    hw_module_t *m = dlsym(so, HAL_MODULE_INFO_SYM_AS_STR);
    if (!m || !m->id || strcmp(m->id, AUDIO_HARDWARE_MODULE_ID) ||
        !m->methods || !m->methods->open) return -EINVAL;
    m->dso = so;
    audio_hw_device_t *d = NULL;
    int rc = audio_hw_device_open(m, &d);
    if (rc) return rc;
    if (!d || !d->common.close || !d->open_input_stream || !d->close_input_stream) {
        if (d && d->common.close) audio_hw_device_close(d);
        return -EINVAL;
    }
    *out = d;
    return 0;
}

static int open_device(const hw_module_t *module, const char *id, hw_device_t **out) {
    (void)module;
    if (!id || !out || strcmp(id, AUDIO_HARDWARE_INTERFACE)) return -EINVAL;
    pthread_mutex_lock(&lock);
    int rc = primary ? -EBUSY : load("/vendor/lib/hw/audio.primary.cupid.so", &primary);
    if (!rc) {
        // HBG creates this marker on detection. Discard stale state after a crash.
        if (unlink(MARKER) && errno != ENOENT) WARN("Marker cleanup: %s", strerror(errno));
        int status = load("/vendor/lib/hw/audio.blehid.default.so", &ble);
        if (!status && ble->init_check && ble->init_check(ble)) {
            audio_hw_device_close(ble);
            ble = NULL;
            status = -ENODEV;
        }
        if (status) WARN("BLE initialization failed (%d), using Cupid", status);
        primary_open = primary->open_input_stream;
        primary_close = primary->close_input_stream;
        primary_release = primary->common.close;
        primary->open_input_stream = open_input;
        primary->close_input_stream = close_input;
        primary->common.close = release_device;
        *out = &primary->common;
    }
    pthread_mutex_unlock(&lock);
    return rc;
}

static hw_module_methods_t methods = { .open = open_device };
__attribute__((visibility("default"))) struct audio_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = AUDIO_MODULE_API_VERSION_CURRENT,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = AUDIO_HARDWARE_MODULE_ID,
        .name = "X9 primary audio",
        .author = "X9 device maintainers",
        .methods = &methods,
    },
};
