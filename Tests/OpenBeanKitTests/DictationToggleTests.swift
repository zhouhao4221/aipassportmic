// SPDX-License-Identifier: Apache-2.0
import Testing
import OpenBeanKit

struct DictationToggleTests {
    @Test func testAdoptExistingInputAndStopOnce() {
        #expect(!DictationToggle.active.shouldSend(starting: true))
        #expect(DictationToggle.active.shouldSend(starting: false))
        #expect(!DictationToggle.inactive.shouldSend(starting: false))
    }

    @Test func testReconnectNeverStartsIdleOrUnverifiedInput() {
        for state in [DictationToggle.inactive, .unknown, .unmanaged] {
            #expect(!state.shouldSend(starting: false, interrupted: true))
        }
        #expect(DictationToggle.active.shouldSend(starting: false, interrupted: true))
    }

    @Test func testExplicitStartAndOtherBindings() {
        #expect(DictationToggle.inactive.shouldSend(starting: true))
        #expect(DictationToggle.unmanaged.shouldSend(starting: true))
        #expect(DictationToggle.unmanaged.shouldSend(starting: false))
        #expect(!DictationToggle.unknown.shouldSend(starting: false))
    }
}
