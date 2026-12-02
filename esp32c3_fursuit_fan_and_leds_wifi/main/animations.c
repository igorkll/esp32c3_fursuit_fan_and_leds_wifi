#include "animations.h"

uint64_t animation_tick = 0;

static void animation_0(size_t index) {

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

void animation_tick() {
    animation_tick++;
}
