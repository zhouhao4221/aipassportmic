#include "mic_link.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    mic_link_retry_t retry = mic_link_connected(0);
    assert(!mic_link_request_due(&retry, 250, 24, 0, false));
    assert(mic_link_request_due(&retry, 500, 24, 0, false));
    // Failed update (status 554), still at 30 ms.
    assert(!mic_link_request_due(&retry, 750, 24, 0, false));
    assert(mic_link_request_due(&retry, 1000, 24, 0, false));
    assert(!mic_link_request_due(&retry, 1250, 12, 0, false));
    assert(!mic_link_request_due(&retry, 13000, 12, 0, false));
    assert(!mic_link_request_due(&retry, 13250, 9, 0, false));
    // Peer later slows down. No storm if updates are rejected indefinitely.
    int requests = 0;
    for (int t = 13500; t < 120000; t += 250)
        requests += mic_link_request_due(&retry, t, 24, 0, false);
    assert(requests == 6);
    mic_link_retry_t idle = retry;
    mic_link_recording(&idle);
    assert(mic_link_request_due(&idle, 120000, 24, 0, false));
    mic_link_recording(&idle);
    assert(!mic_link_request_due(&idle, 120250, 24, 0, false));
    retry = mic_link_connected(120000);
    assert(mic_link_request_due(&retry, 120500, 0, 0, false));
    assert(!mic_link_request_due(&retry, 121000, 12, 0, false));
    assert(mic_link_request_due(&retry, 140000, 12, 0, true));
    assert(!mic_link_request_due(&retry, 140250, 12, MIC_IDLE_LATENCY, true));
    // Opening the mic during idle backoff must immediately request zero latency.
    assert(mic_link_request_due(&retry, 141000, 24, MIC_IDLE_LATENCY, true));
    mic_link_recording(&retry);
    assert(mic_link_request_due(&retry, 141001, 12, MIC_IDLE_LATENCY, false));
    assert(!mic_link_request_due(&retry, 141100, 12, 0, false));
    puts("BLE reconnect interval retries: PASS");
}
