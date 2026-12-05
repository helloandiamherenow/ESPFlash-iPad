// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "ESPFlashCore",
    platforms: [.iOS(.v16), .macOS(.v13)],
    products: [.library(name: "ESPFlashCore", targets: ["ESPFlashCore"])],
    targets: [
        .target(name: "ESPFlashCore"),
        .testTarget(name: "ESPFlashCoreTests", dependencies: ["ESPFlashCore"])
    ]
)
