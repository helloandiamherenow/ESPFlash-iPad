import Foundation

// ESP32-S3 ROM only; no stub loader or flash-write commands.
public enum ROMProtocol {
    public static let syncOpcode: UInt8 = 0x08

    public static func syncRequest() -> [UInt8] {
        let payload: [UInt8] = [0x07, 0x07, 0x12, 0x20] + Array(repeating: 0x55, count: 32)
        return SLIP.encode([0, syncOpcode, 36, 0, 0, 0, 0, 0] + payload)
    }

    public enum ResponseError: Error, Equatable {
        case invalidHeader, invalidLength, unexpectedOpcode(UInt8)
        case romFailure(status: UInt8, code: UInt8)
    }

    // Input is the decoded SLIP frame, without delimiters.
    public static func validateSyncResponse(_ bytes: [UInt8]) throws {
        guard bytes.count >= 8, bytes[0] == 1 else { throw ResponseError.invalidHeader }
        guard bytes[1] == syncOpcode else { throw ResponseError.unexpectedOpcode(bytes[1]) }
        let size = Int(bytes[2]) | (Int(bytes[3]) << 8)
        guard size == 4, bytes.count == 8 + size else { throw ResponseError.invalidLength }
        guard bytes[8] == 0 else {
            throw ResponseError.romFailure(status: bytes[8], code: bytes[9])
        }
    }
}

public enum SLIP {
    public static func encode(_ bytes: [UInt8]) -> [UInt8] {
        var result: [UInt8] = [0xC0]
        for byte in bytes {
            switch byte {
            case 0xC0: result += [0xDB, 0xDC]
            case 0xDB: result += [0xDB, 0xDD]
            default: result.append(byte)
            }
        }
        result.append(0xC0)
        return result
    }

    // Stream decoder tolerates split USB reads, noise outside frames, and
    // repeated delimiters. Malformed/oversize frames are discarded.
    public struct Decoder {
        private var frame: [UInt8] = []
        private var active = false
        private var escaped = false
        private var invalid = false
        private let maxFrameLength: Int

        public init(maxFrameLength: Int = 65543) {
            self.maxFrameLength = max(1, maxFrameLength)
        }

        public mutating func feed(_ bytes: [UInt8]) -> [[UInt8]] {
            var result: [[UInt8]] = []
            for byte in bytes {
                if byte == 0xC0 {
                    if active && !invalid && !escaped && !frame.isEmpty { result.append(frame) }
                    frame.removeAll(keepingCapacity: true)
                    active = true
                    escaped = false
                    invalid = false
                    continue
                }
                guard active && !invalid else { continue }
                if escaped {
                    escaped = false
                    switch byte {
                    case 0xDC: frame.append(0xC0)
                    case 0xDD: frame.append(0xDB)
                    default: invalid = true
                    }
                } else if byte == 0xDB {
                    escaped = true
                } else {
                    frame.append(byte)
                }
                if frame.count > maxFrameLength {
                    invalid = true
                    frame.removeAll()
                }
            }
            return result
        }
    }
}
