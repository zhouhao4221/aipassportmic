// SPDX-License-Identifier: Apache-2.0
import OpenBeanKit
import Testing

@Suite("Passport gauge and legacy recorder battery")
struct PassportBatteryTests {
    private func info(_ mic: UInt8, _ box: UInt8, passport: Bool = true) -> DeviceInfo? {
        var frame = [UInt8](repeating: 0, count: 67)
        frame[10] = mic
        frame[47] = box
        if passport { frame.replaceSubrange(17..<21, with: "apd3".utf8) }
        return DeviceInfo(frame: frame)
    }

    @Test func percentages() {
        for value in UInt8(0)...100 {
            let rec: UInt8 = value < 10 ? 0 : value
            let box = value | 0x80
            let device = info(rec, box)
            #expect(device?.micBattery == Int(value))
            #expect(device?.caseBattery == nil)
            let packet = Packet(raw: [9,255,0,0,1,1,3,12,0,rec,box,0])
            guard case let .battery(level, chargingCase) = DeviceEvent(packet: packet, passport: true) else {
                Issue.record("Missing battery event")
                return
            }
            #expect(level == Int(value))
            #expect(chargingCase == nil)
        }
    }

    @Test func invalidAndLegacy() {
        #expect(info(255, 254)?.micBattery == nil)
        #expect(info(0, 228)?.micBattery == nil)
        #expect(info(9, 9)?.micBattery == 100)
        #expect(info(0, 7, passport: false)?.micBattery == 10)
        #expect(info(0, 7, passport: false)?.caseBattery == 80)
    }
}
