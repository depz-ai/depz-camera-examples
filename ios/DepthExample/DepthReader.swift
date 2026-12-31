// The camera or the recording, read on a thread of its own: straightened left picture, depth, the distance in the middle.
import CoreGraphics
import DepzCameraSdk
import Foundation
import SwiftUI

/// What the screen shows of one frame.
struct Shown: @unchecked Sendable {   // a CGImage never changes
    let left: CGImage?, depth: CGImage?, line: String
}

/// One start, up to its stop.
final class Run: @unchecked Sendable {
    private let lock = NSLock()
    private var stopped = false
    let done = DispatchSemaphore(value: 0)
    var isStopped: Bool { lock.withLock { stopped } }
    func stop() { lock.withLock { stopped = true } }
}

@MainActor
final class DepthReader: ObservableObject {
    enum Origin: Sendable { case camera, recording(String) }

    @Published private(set) var left: CGImage?
    @Published private(set) var depth: CGImage?
    @Published private(set) var line = "Connect a DEPZ camera, or play the sample recording."
    private var run: Run?

    func openCamera() async {
        // On an iPad the system asks the person once; the reason is NSCameraUsageDescription in Info.plist.
        // At an iPhone the camera sends its pictures over USB MIDI 2.0: no permission is needed.
        if UIDevice.current.userInterfaceIdiom != .phone {
            guard await requestCameraAccess() else {
                line = "This app may not use the camera. Allow it in Settings."
                return
            }
        }
        start(.camera)
    }

    func openSample() {
        guard let path = Bundle.main.path(forResource: "sample_stereo", ofType: "mkv") else { return }
        start(.recording(path))
    }

    func stop() {
        run?.stop()
        run = nil
        line = "Stopped."
    }

    private func start(_ origin: Origin) {
        let before = run, now = Run()
        before?.stop()
        run = now
        line = "Starting. The first time the depth model is loaded."
        let thread = Thread { [weak self] in
            before?.done.wait()   // the camera is let go before it is opened again
            var last = "The recording ended."
            do throws(DepzError) {
                try Self.read(origin, now) { shown in
                    Task { @MainActor [weak self] in self?.show(shown, of: now) }
                }
            } catch {
                last = "\(error.code.name): \(error.message)"
            }
            now.done.signal()
            let text = last
            Task { @MainActor [weak self] in self?.show(Shown(left: nil, depth: nil, line: text), of: now) }
        }
        thread.qualityOfService = .userInitiated
        thread.stackSize = 4 << 20
        thread.start()
    }

    private func show(_ s: Shown, of run: Run) {
        guard run === self.run else { return }   // of a start that is over
        if let image = s.left { left = image }
        if let image = s.depth { depth = image }
        line = s.line
    }

    /// Everything of the SDK stays on this one thread. Looking for a camera and loading the model may wait for the network.
    nonisolated private static func read(_ origin: Origin, _ run: Run, _ show: (Shown) -> Void) throws(DepzError) {
        let source: FrameSource
        switch origin {
        case .camera: source = try CameraSource(findCamera())
        case .recording(let path): source = try MkvSource(path, loop: true)
        }
        // No engine is named: the SDK takes the first that fits this device.
        let model = try buildInference("lite-any-stereo", "v2-s-320x192")
        let pipeline = try Pipeline(source: source, stages: [DepthStage(model)],
                                    config: PipelineConfig(streams: [.rectified, .depth]))
        try pipeline.start()
        while !run.isStopped {
            guard let frame = try pipeline.get(timeout: .milliseconds(300)) else {
                // No frame yet, or none any more: a cable that was pulled is told here.
                if let problem = try pipeline.lastError() { throw DepzError(problem.code, problem.message) }
                continue
            }
            guard let depth = try frame.depth(), let metres = depth.floats() else { continue }
            let width = Int(depth.width), height = Int(depth.height)
            let middle = metres[height / 2 * width + width / 2]
            let text = middle > 0 ? String(format: "%.2f m in the middle", middle) : "no depth in the middle"
            show(Shown(left: try frame.rectifiedLeft()?.cgImage(), depth: colours(metres, width, height), line: text))
        }
        try pipeline.stop()
    }

    /// Near is red, far is blue, from 0.3 m to 3 m; dark: no depth there.
    nonisolated private static func colours(_ metres: [Float], _ width: Int, _ height: Int) -> CGImage? {
        var rgba = [UInt8](repeating: 255, count: width * height * 4)
        for i in 0..<(width * height) {
            let on = metres[i] > 0
            let far = on ? min(1, max(0, log10(metres[i] / 0.3))) : 0
            rgba[4 * i] = on ? UInt8(255 * (1 - far)) : 13
            rgba[4 * i + 1] = on ? 80 : 13
            rgba[4 * i + 2] = on ? UInt8(255 * far) : 13
        }
        guard let data = CGDataProvider(data: Data(rgba) as CFData) else { return nil }
        return CGImage(width: width, height: height, bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: width * 4,
                       space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipLast.rawValue),
                       provider: data, decode: nil, shouldInterpolate: false, intent: .defaultIntent)
    }
}
