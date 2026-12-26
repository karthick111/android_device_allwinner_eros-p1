#include <fcntl.h>
#include <linux/uinput.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

static int ufd = -1;
static int mouse_fd = -1;

// uinput has no feedback about Android's accelerated pointer position.
// Allow a full vertical traverse on the X9 before switching to wheel input.
enum { SCROLL_DELAY_MS = 1200, SCROLL_INTERVAL_MS = 150 };

static long long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static void emit_event(int fd, int type, int code, int value) {
    struct input_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = type;
    ev.code = code;
    ev.value = value;
    if (write(fd, &ev, sizeof(ev)) != sizeof(ev)) {
        _exit(2);
    }
}

static void send_key(int code, int value) {
    int fd = code == BTN_LEFT ? mouse_fd : ufd;
    emit_event(fd, EV_KEY, code, value);
    emit_event(fd, EV_SYN, SYN_REPORT, 0);
}

static void send_rel(int dx, int dy) {
    if (dx) emit_event(mouse_fd, EV_REL, REL_X, dx);
    if (dy) emit_event(mouse_fd, EV_REL, REL_Y, dy);
    emit_event(mouse_fd, EV_SYN, SYN_REPORT, 0);
}

static void scroll_vertical(int code) {
    emit_event(mouse_fd, EV_REL, REL_WHEEL, code == 22 ? 1 : -1);
    emit_event(mouse_fd, EV_SYN, SYN_REPORT, 0);
}

// Keep the keyboard registered across mode changes. Removing the last
// pointer device lets Android dispose of its cursor without an idle delay.
static void toggle_mouse(void) {
    if (mouse_fd >= 0) {
        ioctl(mouse_fd, UI_DEV_DESTROY);
        close(mouse_fd);
        mouse_fd = -1;
        return;
    }

    int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (fd < 0) return;
    struct uinput_user_dev mouse; memset(&mouse, 0, sizeof(mouse));
    snprintf(mouse.name, sizeof(mouse.name), "X9 IR Mouse");
    mouse.id.bustype = BUS_VIRTUAL;
    mouse.id.version = 1;
    if (ioctl(fd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(fd, UI_SET_KEYBIT, BTN_LEFT) < 0 ||
        ioctl(fd, UI_SET_EVBIT, EV_REL) < 0 ||
        ioctl(fd, UI_SET_RELBIT, REL_X) < 0 ||
        ioctl(fd, UI_SET_RELBIT, REL_Y) < 0 ||
        ioctl(fd, UI_SET_RELBIT, REL_WHEEL) < 0 ||
        write(fd, &mouse, sizeof(mouse)) != sizeof(mouse) ||
        ioctl(fd, UI_DEV_CREATE) < 0) {
        close(fd);
        return;
    }
    mouse_fd = fd;
}

static int map_fe01_key(int scancode) {
    switch (scancode) {
        case 22:  return KEY_UP;
        case 26:  return KEY_DOWN;
        case 81:  return KEY_LEFT;
        case 80:  return KEY_RIGHT;
        case 19:  return KEY_ENTER;
        case 25:  return KEY_BACK;
        case 17:  return KEY_HOMEPAGE;
        case 76:  return KEY_MENU;
        case 64:  return KEY_POWER;
        case 24:  return KEY_VOLUMEUP;
        case 16:  return KEY_VOLUMEDOWN;
        case 65:  return KEY_MUTE;
        case 66:  return KEY_BACKSPACE;
        case 85:  return KEY_PREVIOUSSONG;
        case 90:  return KEY_PLAYPAUSE;
        case 82:  return KEY_STOPCD;
        case 84:  return KEY_NEXTSONG;
        case 1:   return KEY_0;
        case 78:  return KEY_1;
        case 13:  return KEY_2;
        case 12:  return KEY_3;
        case 74:  return KEY_4;
        case 9:   return KEY_5;
        case 8:   return KEY_6;
        case 70:  return KEY_7;
        case 5:   return KEY_8;
        case 4:   return KEY_9;
        case 94:  return KEY_PAGEUP;
        case 92:  return KEY_PAGEDOWN;
        case 15:  return KEY_APPSELECT;
        case 245: return KEY_SEARCH;
        case 242: return KEY_F1;
        case 241: return KEY_F2;
        default:  return -1;
    }
}

static int is_direction(int code) {
    return code == 22 || code == 26 || code == 81 || code == 80;
}

static int open_sunxi_ir(void) {
    for (int retry = 0; retry < 20; retry++) {
        for (int i = 0; i < 32; i++) {
            char path[64], name[128] = {0};
            snprintf(path, sizeof(path), "/dev/input/event%d", i);
            int fd = open(path, O_RDONLY | O_NONBLOCK);
            if (fd < 0) continue;
            if (ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0 &&
                strcmp(name, "sunxi-ir") == 0) {
                return fd;
            }
            close(fd);
        }
        sleep(1);
    }
    return -1;
}

int main(void) {
    int ir_fd = open_sunxi_ir();
    if (ir_fd < 0) return 1;

    ufd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (ufd < 0) return 2;

    ioctl(ufd, UI_SET_EVBIT, EV_KEY);
    static const int keys[] = {
        KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ENTER,
        KEY_BACK, KEY_HOMEPAGE, KEY_MENU, KEY_POWER,
        KEY_VOLUMEUP, KEY_VOLUMEDOWN, KEY_MUTE, KEY_BACKSPACE,
        KEY_PREVIOUSSONG, KEY_PLAYPAUSE, KEY_STOPCD, KEY_NEXTSONG,
        KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,
        KEY_PAGEUP, KEY_PAGEDOWN, KEY_APPSELECT,
        KEY_SEARCH, KEY_F1, KEY_F2,
    };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        ioctl(ufd, UI_SET_KEYBIT, keys[i]);
    }

    struct uinput_user_dev udev;
    memset(&udev, 0, sizeof(udev));
    snprintf(udev.name, UINPUT_MAX_NAME_SIZE, "X9 IR Remote");
    udev.id.bustype = BUS_VIRTUAL;
    udev.id.version = 1;
    if (write(ufd, &udev, sizeof(udev)) != sizeof(udev)) return 3;
    if (ioctl(ufd, UI_DEV_CREATE) < 0) return 4;

    int held_scancode = -1;
    int active_key = -1;
    long long release_at = 0;
    long long scroll_start = 0, next_scroll = 0;
    struct pollfd pfd = { .fd = ir_fd, .events = POLLIN };

    for (;;) {
        int timeout = -1;
        if (held_scancode >= 0) {
            timeout = (int)(release_at - now_ms());
            if (timeout <= 0) {
                if (active_key >= 0) send_key(active_key, 0);
                held_scancode = active_key = -1;
                continue;
            }
            if (mouse_fd >= 0 && is_direction(held_scancode) && timeout > 25)
                timeout = 25;
        }

        int ret = poll(&pfd, 1, timeout);
        if (ret < 0) break;

        if (ret > 0) {
            struct input_event ev;
            if (read(ir_fd, &ev, sizeof(ev)) != sizeof(ev)) break;
            if (ev.type != EV_MSC || ev.code != MSC_SCAN ||
                (ev.value & 0x00ffff00) != 0xfe0100) {
                continue;
            }
            int code = ev.value & 0xff;
            int state = ((unsigned int)ev.value) >> 24;

            if (state == 0) {
                if (code != held_scancode) continue;
                if (active_key >= 0) {
                    send_key(active_key, 0);
                    active_key = -1;
                }
                held_scancode = -1;
                continue;
            }
            // sunxi-ir sends one down and one up for a sustained press.
            // Keep the D-pad down for Android's native repeat. Bound lost
            // releases, retaining the shorter guard for one-shot keys.
            int guard_ms = is_direction(code) || (mouse_fd >= 0 && code == 19)
                               ? 10000 : 300;
            if (code == held_scancode && (state == 1 || state == 2)) {
                release_at = now_ms() + guard_ms;
                continue;
            }
            if (state != 1) continue;

            if (active_key >= 0) {
                send_key(active_key, 0);
                active_key = -1;
            }

            held_scancode = code;
            release_at = now_ms() + guard_ms;
            if (code == 0) {
                toggle_mouse();
                continue;
            }

            if (mouse_fd >= 0) {
                if (code == 22 || code == 26)
                    scroll_start = next_scroll = now_ms() + SCROLL_DELAY_MS;
                if (code == 22) { send_rel(0, -16); continue; }
                if (code == 26) { send_rel(0, 16);  continue; }
                if (code == 81) { send_rel(-16, 0); continue; }
                if (code == 80) { send_rel(16, 0);  continue; }
                if (code == 19) {
                    active_key = BTN_LEFT;
                    send_key(BTN_LEFT, 1);
                    continue;
                }
            }

            int k = map_fe01_key(code);
            if (k >= 0) {
                active_key = k;
                send_key(k, 1);
            }
        } else {
            if (mouse_fd >= 0 && is_direction(held_scancode) && now_ms() < release_at) {
                long long now = now_ms();
                if ((held_scancode == 22 || held_scancode == 26) && now >= scroll_start) {
                    if (now >= next_scroll) {
                        scroll_vertical(held_scancode);
                        next_scroll = now + SCROLL_INTERVAL_MS;
                    }
                } else if (held_scancode == 22) send_rel(0, -24);
                else if (held_scancode == 26) send_rel(0, 24);
                else if (held_scancode == 81) send_rel(-24, 0);
                else if (held_scancode == 80) send_rel(24, 0);
            }
        }
    }
    return 0;
}
