#include "animations.h"
#include "ledstrip.h"
#include <stdatomic.h>

static _Atomic uint64_t animation_tick = 0;

void animation_tick() {
    atomic_fetch_add_explicit(&animation_tick, 1, memory_order_relaxed);
}

static uint64_t get_animation_tick() {
    return atomic_load_explicit(&animation_tick, memory_order_relaxed);
}

static void animation_0(size_t index) {
    int val = (index + get_animation_tick()) % 256;
    ledstrip_setHSV(index, val % 256, 255, 255);
}

static void animation_led(size_t index) {
    uint8_t mode = currentConfig.animation_mode[index];

    switch (mode) {
        case 0:
            animation_0(index);
            break;
    }
}

void animation_process() {
    for (size_t i = 0; i < currentConfig.led_count; i++) {
        if (currentConfig.animation_enabled[i]) {
            animation_led(i);
        }
    }
}
