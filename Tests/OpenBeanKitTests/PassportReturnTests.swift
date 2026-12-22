// SPDX-License-Identifier: Apache-2.0
import OpenBeanKit
import Testing

struct PassportReturnTests {
    @Test func onlyDedicatedReturnEvent() {
        let event: [UInt8] = [9, 255, 0, 0, 1, 1, 0xF1, 11, 0, 13]
        var assembler = FrameAssembler()
        let bytes = event + [Frame.checksum(event[...])]
        #expect(assembler.feed(Array(bytes.prefix(6))).isEmpty)
        #expect(assembler.feed(Array(bytes.dropFirst(6))).first?.isPassportReturn == true)
        for i in [4, 5, 6, 9] {
            var other = event
            other[i] = 0
            #expect(assembler.feed(other + [Frame.checksum(other[...])]).first?.isPassportReturn == false)
        }
        #expect(assembler.feed(event + [0]).isEmpty)
    }
}
