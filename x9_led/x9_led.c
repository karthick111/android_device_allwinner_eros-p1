// SPDX-License-Identifier: Apache-2.0
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <time.h>
#include <unistd.h>

#define LED_PATH "/sys/class/gpio_sw/normal_led/light"
#define THERMAL_PATH "/sys/class/thermal/thermal_zone0/temp"
#define INPUT_DIR "/dev/input"

#define MAX_INPUT_FDS 16
#define HIGH_TEMP_ON_MC 80000
#define HIGH_TEMP_OFF_MC 75000
#define TEMP_POLL_MS 2000
#define BLINK_OFF_MS 50
#define ALERT_HALF_PERIOD_MS 150

static volatile sig_atomic_t g_running = 1;

static void handle_signal(int sig) {
    (void)sig;
    g_running = 0;
}

static long long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static void write_led(int led_fd, bool on) {
    if (led_fd < 0) return;
    const char val = on ? '1' : '0';
    (void)pwrite(led_fd, &val, 1, 0);
}

static int read_temp_mc(void) {
    int fd = open(THERMAL_PATH, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    char buf[32];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return -1;
    buf[n] = '\0';
    return (int)strtol(buf, NULL, 10);
}

struct input_set {
    int fds[MAX_INPUT_FDS];
    char names[MAX_INPUT_FDS][64];
    size_t count;
};

static void close_input(struct input_set *set, size_t idx) {
    close(set->fds[idx]);
    set->count--;
    if (idx < set->count) {
        set->fds[idx] = set->fds[set->count];
        memcpy(set->names[idx], set->names[set->count], sizeof(set->names[idx]));
    }
}

static void open_input_events(struct input_set *set) {
    DIR *dir = opendir(INPUT_DIR);
    if (!dir) return;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && set->count < MAX_INPUT_FDS) {
        if (strncmp(ent->d_name, "event", 5) != 0) continue;
        bool exists = false;
        for (size_t i = 0; i < set->count; i++) {
            if (strcmp(set->names[i], ent->d_name) == 0) {
                exists = true;
                break;
            }
        }
        if (exists) continue;
        char path[128];
        snprintf(path, sizeof(path), "%s/%s", INPUT_DIR, ent->d_name);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        set->fds[set->count] = fd;
        snprintf(set->names[set->count], sizeof(set->names[set->count]), "%s", ent->d_name);
        set->count++;
    }
    closedir(dir);
}

int main(void) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    int led_fd = open(LED_PATH, O_WRONLY | O_CLOEXEC);
    bool led_on = true;
    write_led(led_fd, led_on);

    int inotify_fd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (inotify_fd >= 0) {
        inotify_add_watch(inotify_fd, INPUT_DIR, IN_CREATE | IN_DELETE);
    }

    struct input_set inputs;
    memset(&inputs, 0, sizeof(inputs));
    open_input_events(&inputs);

    bool high_temp = false;
    long long next_temp_ms = 0;
    long long next_flash_ms = 0;
    long long blink_restore_ms = 0;

    while (g_running) {
        long long now = now_ms();

        if (now >= next_temp_ms) {
            int temp = read_temp_mc();
            if (temp >= 0) {
                if (!high_temp && temp >= HIGH_TEMP_ON_MC) {
                    high_temp = true;
                    next_flash_ms = now;
                } else if (high_temp && temp <= HIGH_TEMP_OFF_MC) {
                    high_temp = false;
                    led_on = true;
                    write_led(led_fd, true);
                }
            }
            next_temp_ms = now + TEMP_POLL_MS;
        }

        if (high_temp) {
            if (now >= next_flash_ms) {
                led_on = !led_on;
                write_led(led_fd, led_on);
                next_flash_ms = now + ALERT_HALF_PERIOD_MS;
            }
        } else if (blink_restore_ms > 0 && now >= blink_restore_ms) {
            blink_restore_ms = 0;
            led_on = true;
            write_led(led_fd, true);
        }

        int timeout_ms = (int)(next_temp_ms - now);
        if (high_temp && next_flash_ms - now < timeout_ms) {
            timeout_ms = (int)(next_flash_ms - now);
        } else if (blink_restore_ms > 0 && blink_restore_ms - now < timeout_ms) {
            timeout_ms = (int)(blink_restore_ms - now);
        }
        if (timeout_ms < 0) timeout_ms = 0;

        struct pollfd pfds[MAX_INPUT_FDS + 1];
        nfds_t nfds = 0;
        if (inotify_fd >= 0) {
            pfds[nfds].fd = inotify_fd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        nfds_t input_base = nfds;
        for (size_t i = 0; i < inputs.count; i++) {
            pfds[nfds].fd = inputs.fds[i];
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }

        int ret = poll(pfds, nfds, timeout_ms);
        if (ret <= 0) continue;

        if (inotify_fd >= 0 && (pfds[0].revents & POLLIN)) {
            char ibuf[256];
            while (read(inotify_fd, ibuf, sizeof(ibuf)) > 0) {}
            open_input_events(&inputs);
        }

        bool key_pressed = false;
        for (size_t i = inputs.count; i > 0; i--) {
            size_t idx = i - 1;
            short rev = pfds[input_base + idx].revents;
            if (rev & (POLLHUP | POLLERR | POLLNVAL)) {
                close_input(&inputs, idx);
                continue;
            }
            if (!(rev & POLLIN)) continue;
            struct input_event ev[16];
            ssize_t n;
            while ((n = read(inputs.fds[idx], ev, sizeof(ev))) > 0) {
                size_t count = (size_t)n / sizeof(struct input_event);
                for (size_t j = 0; j < count; j++) {
                    if (ev[j].type == EV_KEY && ev[j].value == 1) {
                        key_pressed = true;
                    }
                }
            }
            if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                close_input(&inputs, idx);
            }
        }

        if (key_pressed && !high_temp) {
            led_on = false;
            write_led(led_fd, false);
            blink_restore_ms = now_ms() + BLINK_OFF_MS;
        }
    }

    write_led(led_fd, true);
    for (size_t i = 0; i < inputs.count; i++) close(inputs.fds[i]);
    if (inotify_fd >= 0) close(inotify_fd);
    if (led_fd >= 0) close(led_fd);
    return 0;
}
