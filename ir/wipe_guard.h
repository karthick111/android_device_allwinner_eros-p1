// A wipe requires separate IR press/release cycles. Never accept key repeats.
#pragma once

typedef struct {
    int stage;
    long long expires;
} WipeGuard;

enum { CANCELLED=0, ARMED=1, CONFIRM=4, SWIPE=5 };

static int wipe_step(WipeGuard *guard, int key, int repeat, long long when) {
    if (when >= guard->expires) guard->stage = CANCELLED;
    if (repeat) return guard->stage;
    if (key == 19 && guard->stage == CONFIRM) {
        guard->stage = CANCELLED;
        return SWIPE;
    }
    if (key == 19 && !guard->stage) {
        guard->stage = ARMED;
        guard->expires = when + 8000;
    } else if (key == 80 && guard->stage >= ARMED && guard->stage < CONFIRM) {
        guard->stage++;
    } else {
        guard->stage = CANCELLED;
    }
    return guard->stage;
}
