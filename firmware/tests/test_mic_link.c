#include "mic_link.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    mic_link_retry_t retry = mic_link_connected(0);
    assert(!mic_link_request_due(&retry, 250, 24, 0));
    assert(mic_link_request_due(&retry, 500, 24, 0));
    // Failed update (status 554), still at 30 ms.
    assert(!mic_link_request_due(&retry, 750, 24, 0));
    assert(mic_link_request_due(&retry, 1000, 24, 0));
    assert(!mic_link_request_due(&retry, 1250, 12, 0));
    assert(!mic_link_request_due(&retry, 13000, 12, 0));
    assert(!mic_link_request_due(&retry, 13250, 9, 0));
    // Peer later slows down. No storm if updates are rejected indefinitely.
    int requests = 0;
    for (int t = 13500; t < 120000; t += 250)
        requests += mic_link_request_due(&retry, t, 24, 0);
    assert(requests == 6);
    mic_link_retry_t idle = retry;
    mic_link_recording(&idle);
    assert(mic_link_request_due(&idle, 120000, 24, 0));
    mic_link_recording(&idle);
    assert(!mic_link_request_due(&idle, 120250, 24, 0));
    retry = mic_link_connected(120000);
    assert(mic_link_request_due(&retry, 120500, 0, 0));
    assert(!mic_link_request_due(&retry, 121000, 12, 0));
    // Neither opening nor closing the microphone invalidates a working schedule.
    mic_link_recording(&retry);
    assert(!mic_link_request_due(&retry, 140000, 12, MIC_IDLE_LATENCY));
    assert(!mic_link_request_due(&retry, 140250, 12, 0));
    assert(mic_link_request_due(&retry, 141000, 12, 8));

    // Replay of a congested session: 25 packets admitted, 665 retries in 5 s.
    retry = mic_link_connected(0);
    assert(!mic_link_stalled(&retry, 0, 1, 0, 0));
    assert(!mic_link_stalled(&retry, 250, 1, 3, 32));
    assert(mic_link_stalled(&retry, 500, 1, 5, 65));
    assert(!mic_link_stalled(&retry, 1000, 1, 8, 110));
    assert(mic_link_stalled(&retry, 2500, 1, 15, 320));
    assert(!mic_link_stalled(&retry, 5000, 1, 25, 665));
    assert(mic_link_stalled(&retry, 6500, 1, 27, 850));
    assert(!mic_link_stalled(&retry, 15000, 1, 40, 2000));
    // Idle, normal 50 fps, lack of input, or one brief busy burst cannot trigger recovery.
    assert(!mic_link_stalled(&retry, 16000, 0, 40, 2000));
    assert(!mic_link_stalled(&retry, 17000, 2, 0, 0));
    assert(!mic_link_stalled(&retry, 17500, 2, 25, 35));
    assert(!mic_link_stalled(&retry, 18000, 2, 25, 35));
    assert(!mic_link_stalled(&retry, 18500, 2, 30, 45));
    assert(mic_link_stalled(&retry, 19000, 2, 31, 100));
    puts("BLE stable link and bounded congestion recovery: PASS");
}
