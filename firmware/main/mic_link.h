// BLE interval units are 1.25 ms. Only the core task owns the retry timer.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define MIC_LINK_TARGET 12
#define MIC_LINK_ATTEMPTS 6

typedef struct {
    int64_t next_ms;
    unsigned attempts;
} mic_link_retry_t;

static inline mic_link_retry_t mic_link_connected(int64_t now)
{
    // Let the initial PHY and data length exchanges finish before requesting an update.
    return (mic_link_retry_t){.next_ms = now + 500};
}

static inline bool mic_link_request_due(mic_link_retry_t *retry, int64_t now, uint16_t interval)
{
    // A queued request can still fail asynchronously. Trust only the negotiated interval.
    if (interval && interval <= MIC_LINK_TARGET) {
        *retry = (mic_link_retry_t){0};
        return false;
    }
    if (now < retry->next_ms || retry->attempts >= MIC_LINK_ATTEMPTS) return false;
    retry->next_ms = now + (500LL << retry->attempts);
    retry->attempts++;
    return true;
}

// A new recording can retry a previously exhausted negotiation without
// shortening the backoff of an in-flight request.
static inline void mic_link_recording(mic_link_retry_t *retry)
{
    if (retry->attempts >= MIC_LINK_ATTEMPTS) *retry = (mic_link_retry_t){0};
}
