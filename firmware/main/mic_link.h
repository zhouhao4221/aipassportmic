// BLE interval units are 1.25 ms. Only the core task owns this policy.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define MIC_LINK_TARGET 12
#define MIC_LINK_ATTEMPTS 6
#define MIC_IDLE_LATENCY 4

typedef struct {
    int64_t next_ms;
    unsigned attempts;
    int64_t sample_ms;
    uint32_t file, sent, retries;
    int64_t recover_after;
    unsigned recoveries;
} mic_link_retry_t;

static inline mic_link_retry_t mic_link_connected(int64_t now)
{
    return (mic_link_retry_t){.next_ms = now + 500};
}

// Keep a working connection across idle/live transitions. A latency allowance
// permits skipping idle events but does not require skipping events with data.
static inline bool mic_link_request_due(mic_link_retry_t *r, int64_t now, uint16_t interval,
                                        uint16_t latency)
{
    if (interval && interval <= MIC_LINK_TARGET && latency <= MIC_IDLE_LATENCY) {
        r->attempts = 0;
        r->next_ms = 0;
        return false;
    }
    if (now < r->next_ms || r->attempts >= MIC_LINK_ATTEMPTS) return false;
    r->next_ms = now + (500LL << r->attempts++);
    return true;
}

static inline void mic_link_recording(mic_link_retry_t *r)
{
    if (r->attempts >= MIC_LINK_ATTEMPTS) {
        r->attempts = 0;
        r->next_ms = 0;
    }
}

// Measure throughput, not just total silence. A trickle of callbacks can keep
// the Mac watchdog alive even while the controller queue is effectively stuck.
static inline bool mic_link_stalled(mic_link_retry_t *r, int64_t now, uint32_t file,
                                    uint32_t sent, uint32_t retries)
{
    if (!file || file != r->file || sent < r->sent || retries < r->retries) {
        r->file = file;
        r->sample_ms = now;
        r->sent = sent;
        r->retries = retries;
        r->recoveries = 0;
        return false;
    }
    int64_t elapsed = now - r->sample_ms;
    if (elapsed < 500) return false;
    uint32_t frames = sent - r->sent;
    uint32_t busy = retries - r->retries;
    r->sample_ms = now;
    r->sent = sent;
    r->retries = retries;
    // Healthy capture is 50 fps. Require both <20 fps and repeated TX pressure.
    if (frames * 1000LL >= 20 * elapsed || busy < 30 ||
        now < r->recover_after || r->recoveries >= 3) return false;
    r->recover_after = now + (2000LL << r->recoveries++);
    return true;
}
