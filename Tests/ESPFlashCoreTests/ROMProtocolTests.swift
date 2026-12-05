import XCTest
@testable import ESPFlashCore

final class ROMProtocolTests: XCTestCase {
    func testExactSyncPacket() {
        let expected: [UInt8] = [0xC0, 0, 8, 36, 0, 0, 0, 0, 0, 7, 7, 0x12, 0x20]
            + Array(repeating: 0x55, count: 32) + [0xC0]
        XCTAssertEqual(ROMProtocol.syncRequest(), expected)
    }

    func testSLIPRoundTripAcrossChunks() {
        let data: [UInt8] = [1, 0xC0, 0xDB, 2]
        var decoder = SLIP.Decoder()
        let wire = SLIP.encode(data)
        XCTAssertEqual(wire, [0xC0, 1, 0xDB, 0xDC, 0xDB, 0xDD, 2, 0xC0])
        XCTAssertEqual(decoder.feed([0x42] + Array(wire.prefix(3))), [])
        XCTAssertEqual(decoder.feed(Array(wire.dropFirst(3))), [data])
    }

    func testMalformedAndOversizeRecovery() {
        var decoder = SLIP.Decoder(maxFrameLength: 2)
        XCTAssertEqual(decoder.feed([0xC0, 0xDB, 0x01, 0xC0, 1, 2, 3, 0xC0, 9, 0xC0]), [[9]])
    }

    func testMultipleFrames() {
        var decoder = SLIP.Decoder()
        XCTAssertEqual(decoder.feed(SLIP.encode([1]) + SLIP.encode([2])), [[1], [2]])
    }

    func testValidSyncResponse() throws {
        try ROMProtocol.validateSyncResponse([1, 8, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0])
    }

    func testRejectBadResponses() {
        XCTAssertThrowsError(try ROMProtocol.validateSyncResponse([1, 8, 4, 0, 0, 0, 0, 0]))
        XCTAssertThrowsError(try ROMProtocol.validateSyncResponse([1, 9, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0]))
        XCTAssertThrowsError(try ROMProtocol.validateSyncResponse([1, 8, 4, 0, 0, 0, 0, 0, 1, 5, 0, 0])) {
            XCTAssertEqual($0 as? ROMProtocol.ResponseError, .romFailure(status: 1, code: 5))
        }
    }
}
