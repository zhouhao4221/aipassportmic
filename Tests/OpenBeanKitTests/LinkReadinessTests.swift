// SPDX-License-Identifier: Apache-2.0
import OpenBeanKit
import Testing

@Suite("Reconnect before opening a stalled audio link")
struct LinkReadinessTests {
    @Test func observedLinks() {
        var check = LinkReadiness()
        let slow = check.needsReconnect(firmware: "01.00", recording: false, elapsed: 3.358)
        #expect(slow)
        let healthy = check.needsReconnect(firmware: "01.00", recording: false, elapsed: 0.388)
        #expect(!healthy)
    }

    @Test func preserveRecordingAndLimitRetries() {
        var check = LinkReadiness()
        let other = check.needsReconnect(firmware: "05.00", recording: false, elapsed: 3)
        #expect(!other)
        let active = check.needsReconnect(firmware: "01.00", recording: true, elapsed: 3)
        #expect(!active)
        let unknown = check.needsReconnect(firmware: "01.00", recording: nil, elapsed: 3)
        #expect(!unknown)
        for expected in [true, true, false] {
            #expect(check.needsReconnect(firmware: "01.00", recording: false, elapsed: 3) == expected)
        }
    }
}
