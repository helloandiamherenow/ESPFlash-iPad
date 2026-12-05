import SwiftUI

@main
struct ESPFlashApp: App {
    var body: some Scene {
        WindowGroup { DiagnosticsView() }
    }
}

struct DiagnosticsView: View {
    @State private var hardwareLog = "Not checked"
    @State private var log = "USB driver not implemented. Offline test only."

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
                    Button("Check driver connection") { checkDriver() }
                    Text("Requires an installed, enabled, signed USB driver. A successful check is an IPC ping, not ROM communication.")
                        .font(.footnote)
                }
                Section("Protocol diagnostics") {
                    Button("Run simulated ROM SYNC") { runSimulation() }
                    Text(log)
                        .font(.system(.footnote, design: .monospaced))
                        .textSelection(.enabled)
                }
                Section("Safety") {
                    Text("No USB data transfers, flash erase or flash write are enabled in this prototype.")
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
