
#include "animations.h"
#include "ledstrip.h"
#include <stdatomic.h>
#include <math.h>
#include <stdint.h>

static _Atomic uint64_t tick = 0;

#define PI2 6.28318530718f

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

// Normalized time:
// speed = 500 -> 1 time unit per animation_tick() call.

static float get_animation_time() {
    return (float)((double)get_animation_tick() / 500.0);
}

// Normalized scale:
// scale = 1000 -> 1.0
// scale = 200  -> 0.2
// scale = 4000 -> 4.0

static float get_scale_factor() {
    float scale = (float)currentConfig.animation_scale;

    if (scale < 200.0f)
        scale = 200.0f;

    if (scale > 4000.0f)
        scale = 4000.0f;

    return scale / 1000.0f;
}

static float get_pos(size_t index) {
    return (float)index * get_scale_factor();
}

static float wave(float x) {
    return (sinf(x) + 1.0f) * 0.5f;
}

static uint8_t hue(float value) {
    float v = fmodf(value, 256.0f);

    if (v < 0.0f)
        v += 256.0f;

    return (uint8_t)v;
}

static uint32_t hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

static float hash01(uint32_t x) {
    return (hash32(x) & 0x00FFFFFFu) / 16777215.0f;
}

// 0. Rainbow

static void animation_0(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    ledstrip_setHSV(
        index,
        hue(pos * 10.0f + t * 2.5f),
        255,
        currentConfig.animation_light
    );
}

// 1. Breathing

static void animation_1(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    float brightness = 0.12f +
        wave(t * 0.045f + pos * 0.035f) * 0.88f;

    ledstrip_setHSV(
        index,
        160,
        255,
        currentConfig.animation_light * brightness
    );
}

// 2. Rainbow Wave

static void animation_2(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    float brightness = 0.45f +
        wave(pos * 0.20f - t * 0.045f) * 0.55f;

    ledstrip_setHSV(
        index,
        hue(pos * 10.0f + t * 2.5f),
        255,
        currentConfig.animation_light * brightness
    );
}

// 3. Twinkling Stars

static void animation_3(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    float seed = hash01((uint32_t)index * 73856093u) * PI2;

    float sparkle = powf(
        wave(t * 0.18f + pos * 0.07f + seed),
        12.0f
    );

    float brightness = 0.03f + sparkle * 0.97f;

    ledstrip_setHSV(
        index,
        160,
        80,
        currentConfig.animation_light * brightness
    );
}

// 4. Christmas Lights

static void animation_4(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    int block = (int)(pos / 3.0f);

    uint8_t color;

    switch (block % 3) {
        case 0: color = 0;  break; // Red
        case 1: color = 85; break; // Green
        default: color = 42; break; // Gold
    }

    float seed = hash01((uint32_t)index * 92821u) * PI2;

    float sparkle = wave(t * 0.20f + block * 1.7f + seed);

    float brightness = 0.6f + sparkle * 0.4f;
    uint8_t saturation = 255;

    // White sparkle
    if (sparkle > 0.985f) {
        saturation = 0;
        brightness = 1.0f;
    }

    ledstrip_setHSV(
        index,
        color,
        saturation,
        currentConfig.animation_light * brightness
    );
}

// 5. Snowfall

static void animation_5(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    float seed = hash01((uint32_t)index * 1234567u) * PI2;

    float snow = powf(
        wave(t * 0.07f - pos * 0.25f + seed),
        16.0f
    );

    float brightness = 0.015f + snow * 0.985f;

    ledstrip_setHSV(
        index,
        150,
        35,
        currentConfig.animation_light * brightness
    );
}

// 6. Fire

static void animation_6(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    float flicker =
        0.5f +
        0.25f * sinf(t * 0.65f + pos * 1.7f) +
        0.25f * sinf(t * 1.13f + pos * 0.63f + 2.1f);

    float brightness = 0.25f + flicker * 0.75f;
    uint8_t color = hue(5.0f + flicker * 32.0f);

    ledstrip_setHSV(
        index,
        color,
        255,
        currentConfig.animation_light * brightness
    );
}

// 7. Running Comet

static void animation_7(size_t index) {
    float scale = get_scale_factor();
    float pos = (float)index * scale;
    float t = get_animation_time();

    float length = (float)currentConfig.led_count * scale;

    if (length <= 0.0f)
        return;

    float head = fmodf(t * 0.8f, length);

    float distance = head - pos;

    if (distance < 0.0f)
        distance += length;

    float brightness = 0.02f +
        0.98f * expf(-distance * 0.8f);

    ledstrip_setHSV(
        index,
        145,
        255,
        currentConfig.animation_light * brightness
    );
}

// 8. Police Lights

static void animation_8(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    int block = (int)(pos / 4.0f);

    float phase = fmodf(
        t * 0.12f + (block % 2) * 0.5f,
        1.0f
    );

    bool on =
        phase < 0.16f ||
        (phase >= 0.28f && phase < 0.44f);

    uint8_t color = (block % 2) ? 170 : 0;

    ledstrip_setHSV(
        index,
        color,
        255,
        currentConfig.animation_light * (on ? 1.0f : 0.02f)
    );
}

// 9. Strobe

static void animation_9(size_t index) {
    float pos = get_pos(index);
    float t = get_animation_time();

    float phase = fmodf(
        t * 0.08f + pos * 0.04f,
        1.0f
    );

    float brightness = (phase < 0.12f) ? 1.0f : 0.0f;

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
