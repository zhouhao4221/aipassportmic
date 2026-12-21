// Validate paired CW2017 samples independently of USB and the BLE connection.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int previous;
    bool sampled;
    int displayed;
    int protection;
} mic_battery_t;

static inline void mic_battery_sample(mic_battery_t *b, int soc, int mv, int64_t uptime_ms)
{
    // Charging-path readings (e.g. 5055 mV at 0%) are not cell measurements.
    // Never infer a percentage from voltage or treat a missing sample as full.
    bool valid = soc >= 0 && soc <= 100 && mv >= 2500 && mv <= 4400;
    bool conflict = soc >= 0 && soc <= 2 && mv >= 3900;
    int sample = valid && !conflict ? soc : -1;
    int delta = sample - b->previous;
    bool stable = b->sampled && b->previous >= 0 && delta >= -2 && delta <= 2;
    b->displayed = stable ? sample : -1;
    b->sampled = true;
    b->previous = sample;
    // Give contradictory boot samples a bounded settling window. Never smooth
    // a real low reading or let display filtering suppress shutdown indefinitely.
    b->protection = conflict && uptime_ms < 5000 ? -1 : soc;
}
