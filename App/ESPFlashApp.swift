import SwiftUI

@main
struct ESPFlashApp: App {
    var body: some Scene {
        WindowGroup { DiagnosticsView() }
    }
}

struct DiagnosticsView: View {
    @State private var log = "USB driver not implemented. Offline test only."

    var body: some View {
        NavigationStack {
            Form {
                Section("Target") {
                    LabeledContent("Board", value: "T-Embed CC1101 Plus")
                    LabeledContent("Chip", value: "ESP32-S3")
                    LabeledContent("Expected USB ID", value: "303A:1001")
                    LabeledContent("Hardware", value: "Not connected / not checked")
                }
                Section("Protocol diagnostics") {
                    Button("Run simulated ROM SYNC") { runSimulation() }
                    Text(log)
                        .font(.system(.footnote, design: .monospaced))
                        .textSelection(.enabled)
                }
                Section("Safety") {
                    Text("No USB transfers, flash erase or flash write are enabled in this prototype.")
                }
            }
            .navigationTitle("ESPFlash")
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
