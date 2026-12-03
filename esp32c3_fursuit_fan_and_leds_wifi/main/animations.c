
#include "animations.h"
#include "ledstrip.h"
#include <stdatomic.h>
#include <math.h>
#include <stdint.h>

static _Atomic uint64_t tick = 0;

void animation_tick() {
    atomic_fetch_add_explicit(
        &tick,
        currentConfig.animation_speed,
        memory_order_relaxed
    );
}

static uint64_t get_animation_tick() {
    return atomic_load_explicit(&tick, memory_order_relaxed);
}

// Common helpers

static float get_pos(size_t index) {
    return index * ((float)currentConfig.animation_scale / 100.0f);
}

static float wave(float x) {
    return (sinf(x) + 1.0f) * 0.5f;
}

static uint8_t hue(float value) {
    int v = (int)value % 256;
    return (uint8_t)(v < 0 ? v + 256 : v);
}

static uint32_t hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}

// 0. Rainbow
static void animation_0(size_t index) {
    int scaledIndex = index *
        ((float)currentConfig.animation_scale / 1000.0f) * 10;

    int val = (scaledIndex + (get_animation_tick() / 200)) % 256;

    ledstrip_setHSV(
        index,
        val % 256,
        255,
        currentConfig.animation_light
    );
}

// 1. Color breathing
static void animation_1(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_tick() / 1000.0f;

    float brightness = 0.15f + wave(t + pos * 0.15f) * 0.85f;

    ledstrip_setHSV(
        index,
        160,
        255,
        currentConfig.animation_light * brightness
    );
}

// 2. Rainbow wave
static void animation_2(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_tick() / 300.0f;

    float h = pos * 8.0f + t * 3.0f;
    float brightness = 0.5f + wave(pos * 0.2f - t * 0.1f) * 0.5f;

    ledstrip_setHSV(
        index,
        hue(h),
        255,
        currentConfig.animation_light * brightness
    );
}

// 3. Twinkling stars
static void animation_3(size_t index) {
    uint64_t t = get_animation_tick() / 100;

    uint32_t seed = hash32(
        (uint32_t)index * 73856093u +
        (uint32_t)(t / 10) * 19349663u
    );

    float brightness = 0.05f + (seed % 1000) / 1000.0f;

    ledstrip_setHSV(
        index,
        160,
        40,
        currentConfig.animation_light * brightness
    );
}

// 4. Christmas lights
static void animation_4(size_t index) {
    uint64_t t = get_animation_tick() / 500;
    size_t pos = (size_t)(get_pos(index));

    uint32_t seed = hash32((uint32_t)index * 92821u);

    uint8_t color;

    switch ((pos + t / 2) % 3) {
        case 0: color = 0; break;    // Red
        case 1: color = 85; break;   // Green
        default: color = 42; break; // Yellow
    }

    float brightness = 0.8f;

    // Occasional white sparkle
    if ((seed % 13) == (t % 13)) {
        color = 0;
        brightness = 1.0f;
    }

    ledstrip_setHSV(
        index,
        color,
        brightness == 1.0f ? 0 : 255,
        currentConfig.animation_light * brightness
    );
}

// 5. Snowfall
static void animation_5(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_tick() / 400.0f;

    uint32_t seed = hash32((uint32_t)index * 1234567u);

    float brightness = wave(
        t - pos * 0.3f + (seed % 100) * 0.1f
    );

    brightness = brightness * brightness * brightness;

    ledstrip_setHSV(
        index,
        150,
        30,
        currentConfig.animation_light * (0.05f + brightness)
    );
}

// 6. Fire
static void animation_6(size_t index) {
    uint64_t t = get_animation_tick() / 100;

    uint32_t seed = hash32(
        (uint32_t)index * 92821u +
        (uint32_t)t * 68917u
    );

    float flicker = (seed % 1000) / 1000.0f;
    float pos = get_pos(index);

    float brightness = 0.3f + flicker * 0.7f;

    ledstrip_setHSV(
        index,
        hue(5.0f + flicker * 25.0f + pos * 2.0f),
        255,
        currentConfig.animation_light * brightness
    );
}

// 7. Running comet
static void animation_7(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_tick() / 200.0f;

    float phase = fmodf(pos - t, 30.0f);

    if (phase < 0)
        phase += 30.0f;

    float brightness = expf(-phase * 0.3f);

    ledstrip_setHSV(
        index,
        140,
        255,
        currentConfig.animation_light * brightness
    );
}

// 8. Police lights
static void animation_8(size_t index) {
    uint64_t t = get_animation_tick() / 100;

    uint8_t color = ((t / 4) % 2) ? 0 : 170;

    float brightness = ((t % 4) < 2) ? 1.0f : 0.05f;

    ledstrip_setHSV(
        index,
        color,
        255,
        currentConfig.animation_light * brightness
    );
}

// 9. Strobe
static void animation_9(size_t index) {
    uint64_t t = get_animation_tick() / 100;

    float brightness = (t % 10 < 5) ? 1.0f : 0.0f;

    ledstrip_setHSV(
        index,
        0,
        0,
        currentConfig.animation_light * brightness
    );
}

static void animation_led(size_t index) {
    uint8_t mode = currentConfig.animation_mode[index];

    switch (mode) {
        case 0: animation_0(index); break;
        case 1: animation_1(index); break;
        case 2: animation_2(index); break;
        case 3: animation_3(index); break;
        case 4: animation_4(index); break;
        case 5: animation_5(index); break;
        case 6: animation_6(index); break;
        case 7: animation_7(index); break;
        case 8: animation_8(index); break;
        case 9: animation_9(index); break;
    }
}

void animation_process() {
    for (size_t i = 0; i < currentConfig.led_count; i++) {
        if (currentConfig.animation_enabled[i]) {
            animation_led(i);
        }
    }
}
