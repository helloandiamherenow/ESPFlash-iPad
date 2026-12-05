import SwiftUI

@main
struct ESPFlashApp: App {
    var body: some Scene {
        WindowGroup { DiagnosticsView() }
    }
}

struct DiagnosticsView: View {
    @State private var inDownloadMode = false
    @State private var runningSync = false
    @State private var hardwareLog = "Not checked"
    @State private var log = "ROM not checked."

    var body: some View {
        NavigationStack {
            Form {
                Section("Target") {
                    LabeledContent("Board", value: "T-Embed CC1101 Plus")
                    LabeledContent("Chip", value: "ESP32-S3")
                    LabeledContent("Expected USB ID", value: "303A:1001")
                    LabeledContent("Hardware", value: hardwareLog)
                }
                Section("Driver diagnostics") {
                    Button("Check driver connection") { checkDriver() }.disabled(runningSync)
                    Text("Requires an installed, enabled, signed USB driver. A successful check is an IPC ping, not ROM communication.")
                        .font(.footnote)
                }
                Section("Protocol diagnostics") {
                    Toggle("Board is in ROM download mode", isOn: $inDownloadMode)
                    Button("Send real ROM SYNC") { runRealSync() }
                        .disabled(!inDownloadMode || runningSync)
                    Button("Run simulated ROM SYNC") { runSimulation() }
                        .disabled(runningSync)
                    Text(log)
                        .font(.system(.footnote, design: .monospaced))
                        .textSelection(.enabled)
                }
                Section("Safety") {
                    Text("Only the fixed ROM SYNC command is enabled. Flash erase, writes and arbitrary USB commands are disabled.")
                }
            }
            .navigationTitle("ESPFlash")
        }
    }

    private func checkDriver() {
        var version: UInt64 = 0
        var osStatus: Int32 = 0
        let result = espflash_probe(&version, &osStatus)
        let code = String(format: "0x%08X", UInt32(bitPattern: osStatus))
        switch result {
        case 0: hardwareLog = "Driver IPC v\(version) OK; ROM not checked"
        case 1: hardwareLog = "Driver service absent"
        case 2: hardwareLog = "Cannot open driver: " + code
        case 3: hardwareLog = "IPC call failed: " + code
        default: hardwareLog = "Unexpected driver response"
        }
    }

    private func runRealSync() {
        runningSync = true
        log = "Sending fixed ROM SYNC..."
        DispatchQueue.global(qos: .userInitiated).async {
            var bytes = [UInt8](repeating: 0, count: 512)
            var count = bytes.count
            var osStatus: Int32 = 0
            let result = bytes.withUnsafeMutableBufferPointer {
                espflash_sync($0.baseAddress, &count, &osStatus)
            }
            let message: String
            if result != 0 || count < 1 || count > bytes.count {
                message = "REAL USB SYNC failed: stage \(result), OS status " +
                    String(format: "0x%08X", UInt32(bitPattern: osStatus))
            } else {
                let rx = Array(bytes.prefix(count))
                var decoder = SLIP.Decoder()
                let frames = decoder.feed(rx)
                let valid = frames.contains { (try? ROMProtocol.validateSyncResponse($0)) != nil }
                let hex = rx.map { String(format: "%02X", Int($0)) }.joined(separator: " ")
                message = (valid ? "REAL USB: valid ROM SYNC response" :
                    "REAL USB: bytes received; no valid ROM SYNC frame") + "\nRX: " + hex
            }
            DispatchQueue.main.async {
                log = message
                runningSync = false
                inDownloadMode = false
            }
        }
    }

    private func runSimulation() {
        let tx = ROMProtocol.syncRequest()
        let synthetic: [UInt8] = [1, 8, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0]
        let rx = SLIP.encode(synthetic)
        var decoder = SLIP.Decoder()
        do {
            guard let packet = decoder.feed(rx).first else {
                log = "SIMULATION: no response frame"
                return
            }
            try ROMProtocol.validateSyncResponse(packet)
            log = "SIMULATION ONLY\nTX: " + hex(tx) + "\nRX: " + hex(rx) + "\nROM SYNC parser passed. No physical device contacted."
        } catch {
            log = "SIMULATION FAILED: " + String(describing: error)
        }
    }

    private func hex(_ bytes: [UInt8]) -> String {
        bytes.map { String(format: "%02X", Int($0)) }.joined(separator: " ")
    }
}
