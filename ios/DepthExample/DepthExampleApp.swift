// Depth on an iPad or iPhone: a DEPZ camera on an iPad with USB-C, or a recording on both.
import SwiftUI

@main
struct DepthExampleApp: App {
    var body: some Scene {
        WindowGroup { ContentView() }
    }
}

struct ContentView: View {
    @StateObject private var reader = DepthReader()
    @Environment(\.scenePhase) private var phase

    var body: some View {
        VStack(spacing: 12) {
            ViewThatFits {
                HStack { pictures }
                VStack { pictures }
            }
            Text(reader.line).font(.callout.monospacedDigit()).multilineTextAlignment(.center)
            HStack {
                Button("Camera") { Task { await reader.openCamera() } }
                Button("Sample recording") { reader.openSample() }
                Button("Stop") { reader.stop() }
            }
            .buttonStyle(.bordered)
        }
        .padding()
        // iOS stops the camera of an app that left the screen: let it go, and start again by hand.
        .onChange(of: phase) { _, now in if now == .background { reader.stop() } }
    }

    @ViewBuilder private var pictures: some View {
        picture(reader.left, "Left eye")
        picture(reader.depth, "Depth")
    }

    private func picture(_ image: CGImage?, _ name: String) -> some View {
        ZStack {
            Color.black
            if let image { Image(decorative: image, scale: 1).resizable().scaledToFit() } else { Text(name).foregroundStyle(.gray) }
        }
        .aspectRatio(16 / 9, contentMode: .fit)
        .frame(minWidth: 280)
    }
}
