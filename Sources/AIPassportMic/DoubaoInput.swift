// SPDX-License-Identifier: Apache-2.0

import AppKit
import Carbon
import CoreAudio
import OpenBeanKit

enum DoubaoInput {
    private static let bundle = "com.bytedance.inputmethod.doubaoime"

    static var selected: Bool {
        guard #available(macOS 14.2, *), let source = TISCopyCurrentKeyboardInputSource()?.takeRetainedValue(),
              let value = TISGetInputSourceProperty(source, kTISPropertyBundleID) else { return false }
        return Unmanaged<CFString>.fromOpaque(value).takeUnretainedValue() as String == bundle
    }

    static func state() -> DictationToggle {
        guard selected, #available(macOS 14.2, *) else { return .unknown }
        let pids = NSRunningApplication.runningApplications(withBundleIdentifier: bundle)
            .map { UInt32($0.processIdentifier) }
        guard !pids.isEmpty, let mic = AudioBridge.device(forUID: AudioBridge.builtInMicUID),
              let processes = values(AudioObjectID(kAudioObjectSystemObject), kAudioHardwarePropertyProcessObjectList)
        else { return .unknown }
        for process in processes {
            guard let pid = values(process, kAudioProcessPropertyPID)?.first, pids.contains(pid) else { continue }
            guard let running = values(process, kAudioProcessPropertyIsRunningInput)?.first else { return .unknown }
            if running == 0 { continue }
            guard let inputs = values(process, kAudioProcessPropertyDevices, scope: kAudioObjectPropertyScopeInput),
                  inputs.contains(mic) else { return .unknown }
            return .active
        }
        return .inactive
    }

    private static func values(_ object: AudioObjectID, _ selector: AudioObjectPropertySelector,
                               scope: AudioObjectPropertyScope = kAudioObjectPropertyScopeGlobal) -> [UInt32]? {
        var address = AudioObjectPropertyAddress(mSelector: selector, mScope: scope, mElement: 0)
        var size: UInt32 = 0
        guard AudioObjectGetPropertyDataSize(object, &address, 0, nil, &size) == noErr,
              size > 0, size % 4 == 0 else { return nil }
        var result = [UInt32](repeating: 0, count: Int(size / 4))
        guard AudioObjectGetPropertyData(object, &address, 0, nil, &size, &result) == noErr else { return nil }
        return Array(result.prefix(Int(size / 4)))
    }
}
