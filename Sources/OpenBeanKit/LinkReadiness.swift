// SPDX-License-Identifier: Apache-2.0

/// Detect the recurring three-second notification backlog before opening audio.
/// A bounded retry avoids an endless reconnect loop on a persistently slow host.
public struct LinkReadiness {
    private var retries = 0
    public init() {}

    public mutating func needsReconnect(firmware: String, recording: Bool?, elapsed: Double) -> Bool {
        guard firmware == "01.00", recording == false, elapsed >= 2, retries < 2 else {
            return false
        }
        retries += 1
        return true
    }
}
