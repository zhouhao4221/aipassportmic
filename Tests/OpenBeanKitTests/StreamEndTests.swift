// SPDX-License-Identifier: Apache-2.0
import OpenBeanKit
import Testing

@Suite("AI Passport live stream completion")
struct StreamEndTests {
    @Test func parseCompletion() {
        let bytes: [UInt8] = [0xff, 1, 2, 3, 4]
        let payload = bytes.dropFirst()
        #expect(StreamEnd.fileID(type: 26, id: 10, success: true, payload: payload) == 0x04030201)
        #expect(StreamEnd.fileID(type: 26, id: 10, success: true, payload: bytes[...]) == nil)
        #expect(StreamEnd.fileID(type: 26, id: 10, success: true, payload: payload.dropFirst()) == nil)
        #expect(StreamEnd.fileID(type: 26, id: 10, success: false, payload: payload) == nil)
        #expect(StreamEnd.fileID(type: 26, id: 7, success: true, payload: payload) == nil)
        #expect(StreamEnd.fileID(type: 26, id: 10, success: true, payload: [0,0,0,0]) == nil)
    }

    @Test func ignoreStaleOrUnconfirmedStop() {
        #expect(StreamEnd.shouldFinish(active: 42, ended: 42, recording: false))
        #expect(!StreamEnd.shouldFinish(active: nil, ended: 42, recording: false))
        #expect(!StreamEnd.shouldFinish(active: 43, ended: 42, recording: false))
        #expect(!StreamEnd.shouldFinish(active: 42, ended: 42, recording: true))
        #expect(!StreamEnd.shouldFinish(active: 42, ended: 42, recording: nil))
    }
}
