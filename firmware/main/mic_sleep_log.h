#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "mic_policy.h"

// Fixed-width NVS v1 records. A pending record is consumed once at boot.
enum { MIC_HISTORY = 8 };
typedef enum {
    DIAG_PREPARE, DIAG_BUTTON_FAILED, DIAG_DISPLAY_LOCK_FAILED, DIAG_ARMED
} mic_diag_stage_t;

typedef struct {
    int64_t start_ms;
    int64_t elapsed_ms;
    uint32_t seq;
    uint32_t uptime_s;
    uint32_t wake_mask;
    uint32_t confirmed_count;
    int16_t mv;
    int8_t soc;
    int8_t gpio;
    uint8_t reason;
    uint8_t stage;
    uint8_t reset;
    uint8_t complete;
    uint8_t confirmed;
    uint8_t usb;
    uint8_t errors;
    uint8_t reserved[5];
} mic_diag_t;

static inline bool mic_diag_finish(mic_diag_t *r, uint8_t reset, uint32_t wake_mask,
                                   bool deep_reset, int64_t boot_ms)
{
    if (!r->seq || r->complete) return false;
    r->complete = 1;
    r->reset = reset;
    r->wake_mask = wake_mask;
    r->confirmed = deep_reset && r->stage == DIAG_ARMED;
    if (r->confirmed) r->confirmed_count++;
    r->elapsed_ms = r->confirmed && r->start_ms > 0 && boot_ms >= r->start_ms
                  ? boot_ms - r->start_ms : -1;
    return true;
}

void mic_diag_boot(uint32_t wake_mask);
void mic_diag_dump(void);
void mic_diag_begin(mic_sleep_reason_t reason, int soc, int mv, bool usb);
void mic_diag_stage(mic_diag_stage_t stage, int gpio, uint8_t errors);
