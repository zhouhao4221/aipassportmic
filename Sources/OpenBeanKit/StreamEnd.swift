// SPDX-License-Identifier: Apache-2.0
// Passport emits a four-byte little-endian file ID when the live stream drains.
package enum StreamEnd {
    package static func fileID(type: UInt8, id: UInt8, success: Bool, payload: ArraySlice<UInt8>) -> UInt32? {
        guard type == 0x1a, id == 0x0a, success, payload.count == 4 else { return nil }
        let value = payload.reversed().reduce(UInt32(0)) { ($0 << 8) | UInt32($1) }
        return value == 0 ? nil : value
    }

    package static func shouldFinish(active: UInt32?, ended: UInt32, recording: Bool?) -> Bool {
        active == ended && recording == false
    }
}
