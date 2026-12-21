#include "mic_link.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    mic_link_retry_t retry = mic_link_connected(0);
    assert(!mic_link_request_due(&retry, 250, 24));
    assert(mic_link_request_due(&retry, 500, 24));
    // Failed update (status 554), still at 30 ms.
    assert(!mic_link_request_due(&retry, 750, 24));
    assert(mic_link_request_due(&retry, 1000, 24));
    assert(!mic_link_request_due(&retry, 1250, 12));
    assert(!mic_link_request_due(&retry, 13000, 12));
    assert(!mic_link_request_due(&retry, 13250, 9));
    // Peer later slows down. No storm if updates are rejected indefinitely.
    int requests = 0;
    for (int t = 13500; t < 120000; t += 250)
        requests += mic_link_request_due(&retry, t, 24);
    assert(requests == 6);
    mic_link_retry_t idle = retry;
    mic_link_recording(&idle);
    assert(mic_link_request_due(&idle, 120000, 24));
    mic_link_recording(&idle);
    assert(!mic_link_request_due(&idle, 120250, 24));
    retry = mic_link_connected(120000);
    assert(mic_link_request_due(&retry, 120500, 0));
    assert(!mic_link_request_due(&retry, 121000, 12));
    puts("BLE reconnect interval retries: PASS");
}
