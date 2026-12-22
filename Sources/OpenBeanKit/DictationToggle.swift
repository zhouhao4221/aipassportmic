// SPDX-License-Identifier: Apache-2.0

/// A toggle is safe only when it moves the input method toward the requested state.
public enum DictationToggle {
    case active, inactive, unknown, unmanaged

    public func shouldSend(starting: Bool, interrupted: Bool = false) -> Bool {
        switch self {
        case .active: return !starting
        case .inactive: return starting
        case .unknown: return starting
        case .unmanaged: return !interrupted
        }
    }
}
