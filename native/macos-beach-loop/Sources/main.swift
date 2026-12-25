// BeachLoop -- native macOS Metal application (Shuttleforge).
// Swift + AppKit + MetalKit. The scene shader is Metal Shading Language
// (Sources/Shader.metal), compiled by the Metal framework at launch.
// No web layer, no network, no credentials anywhere in this application.
//
// Keys: Esc quit | Space pause | R record one full 16 s loop to MP4 |
//       Q quality (top / balanced) | H hide HUD | F fullscreen toggle

import AppKit
import Metal
import MetalKit
import AVFoundation
import CoreVideo

// Must match `struct Uniforms` in Shader.metal byte for byte (32 bytes):
// float time(0) float resX(4) float resY(8) float pad0(12)
// int marchSteps(16) int lightSteps(20) int pad1(24) int pad2(28)
struct Uniforms {
    var time: Float = 0
    var resX: Float = 2880
    var resY: Float = 1800
    var pad0: Float = 0
    var marchSteps: Int32 = 64
    var lightSteps: Int32 = 8
    var pad1: Int32 = 0
    var pad2: Int32 = 0
}

final class Renderer: NSObject, MTKViewDelegate {
    let device: MTLDevice
    let queue: MTLCommandQueue
    var pipeline: MTLRenderPipelineState?
    var shaderError: String?

    var loopTime: Double = 0          // 0 ..< 16, seamless loop clock
    var paused = false
    var topQuality = true             // top: cloud 64/8 (promo preset), balanced: 32/6
    var hudVisible = true
    var recording = false
    var recordStatus = ""

    private var lastDate = Date()
    private var fpsEMA: Double = 60
    private var frameCount = 0
    private var scaleIndex = 0
    private let renderScales: [Double] = [1.0, 0.85, 0.70, 0.55, 0.42]
    private var adaptCooldown = 0
    weak var hud: NSTextField?
    weak var view: MTKView?

    init?(device: MTLDevice) {
        self.device = device
        guard let q = device.makeCommandQueue() else { return nil }
        self.queue = q
        super.init()
        do {
            pipeline = try makePipeline()
        } catch {
            shaderError = "\(error)"
            NSLog("BeachLoop shader compile failed: \(error)")
        }
    }

    private func makePipeline() throws -> MTLRenderPipelineState {
        guard let url = Bundle.main.url(forResource: "Shader", withExtension: "metal") else {
            throw NSError(domain: "BeachLoop", code: 1,
                          userInfo: [NSLocalizedDescriptionKey: "Shader.metal not found in app bundle"])
        }
        let source = try String(contentsOf: url, encoding: .utf8)
        let library = try device.makeLibrary(source: source, options: nil)
        guard let vertexFn = library.makeFunction(name: "beach_vertex"),
              let fragmentFn = library.makeFunction(name: "beach_fragment") else {
            throw NSError(domain: "BeachLoop", code: 2,
                          userInfo: [NSLocalizedDescriptionKey: "beach_vertex / beach_fragment entry point missing"])
        }
        let desc = MTLRenderPipelineDescriptor()
        desc.vertexFunction = vertexFn
        desc.fragmentFunction = fragmentFn
        desc.colorAttachments[0].pixelFormat = .bgra8Unorm
        return try device.makeRenderPipelineState(descriptor: desc)
    }

    private func uniforms(time: Double, width: Int, height: Int) -> Uniforms {
        var u = Uniforms()
        u.time = Float(time)
        u.resX = Float(width)
        u.resY = Float(height)
        u.marchSteps = topQuality ? 64 : 32
        u.lightSteps = topQuality ? 8 : 6
        return u
    }

    // Encode one fullscreen-triangle scene pass into `texture`.
    private func encode(into texture: MTLTexture, time: Double,
                        commandBuffer: MTLCommandBuffer) {
        guard let pipeline = pipeline else { return }
        let pass = MTLRenderPassDescriptor()
        pass.colorAttachments[0].texture = texture
        pass.colorAttachments[0].loadAction = .clear
        pass.colorAttachments[0].clearColor = MTLClearColor(red: 0.02, green: 0.03, blue: 0.06, alpha: 1)
        pass.colorAttachments[0].storeAction = .store
        guard let encoder = commandBuffer.makeRenderCommandEncoder(descriptor: pass) else { return }
        encoder.setRenderPipelineState(pipeline)
        var u = uniforms(time: time, width: texture.width, height: texture.height)
        encoder.setFragmentBytes(&u, length: MemoryLayout<Uniforms>.stride, index: 0)
        encoder.drawPrimitives(type: .triangle, vertexStart: 0, vertexCount: 3)
        encoder.endEncoding()
    }

    func draw(in view: MTKView) {
        let now = Date()
        let dt = min(now.timeIntervalSince(lastDate), 0.1)
        lastDate = now
        if dt > 0 { fpsEMA = fpsEMA * 0.95 + (1.0 / dt) * 0.05 }
        if !paused {
            loopTime = (loopTime + dt).truncatingRemainder(dividingBy: 16.0)
        }
        frameCount += 1
        adaptResolution(view: view)

        guard let drawable = view.currentDrawable,
              let commandBuffer = queue.makeCommandBuffer() else { return }
        encode(into: drawable.texture, time: loopTime, commandBuffer: commandBuffer)
        commandBuffer.present(drawable)
        commandBuffer.commit()
        updateHUD(view: view)
    }

    func mtkView(_ view: MTKView, drawableSizeWillChange size: CGSize) {}

    // Adaptive internal resolution: only the drawable shrinks, the window
    // stays fullscreen; the HUD always states the real render size.
    private func adaptResolution(view: MTKView) {
        guard let window = view.window else { return }
        let backing = window.backingScaleFactor
        let scale = renderScales[scaleIndex]
        let target = CGSize(width: max(320, view.bounds.width * backing * scale),
                            height: max(200, view.bounds.height * backing * scale))
        if abs(view.drawableSize.width - target.width) > 2 ||
           abs(view.drawableSize.height - target.height) > 2 {
            view.drawableSize = target
        }
        if adaptCooldown > 0 { adaptCooldown -= 1; return }
        if frameCount % 90 == 0 {
            if fpsEMA < 45 && scaleIndex < renderScales.count - 1 {
                scaleIndex += 1
                adaptCooldown = 180
            } else if fpsEMA > 58 && scaleIndex > 0 {
                scaleIndex -= 1
                adaptCooldown = 300
            }
        }
    }

    private func updateHUD(view: MTKView) {
        guard let hud = hud else { return }
        hud.isHidden = !hudVisible
        if !hudVisible { return }
        let w = Int(view.drawableSize.width)
        let h = Int(view.drawableSize.height)
        var text: String
        if let err = shaderError {
            text = "Metal 着色器编译失败：\(err)"
        } else if recording {
            text = recordStatus
        } else {
            let quality = topQuality ? "顶级 云64/光8" : "均衡 云32/光6"
            text = "BeachLoop 原生 Metal | 渲染 \(w)×\(h) | \(Int(fpsEMA.rounded())) FPS | \(quality) | 循环 \(String(format: "%.1f", loopTime))/16s\(paused ? " | 已暂停" : "") | Esc退出 空格暂停 R录制一圈 Q画质 H隐藏"
        }
        if hud.stringValue != text { hud.stringValue = text }
        hud.sizeToFit()
    }

    // MARK: - Offline recording: render one full 16 s loop frame by frame
    // at 2880x1800 / 30 fps and encode H.264 MP4 with AVAssetWriter.
    func startRecording() {
        guard !recording, pipeline != nil else { return }
        recording = true
        recordStatus = "录制准备中…"
        let width = 2880
        let height = 1800
        let fps: Int32 = 30
        let frameTotal = 16 * Int(fps)   // 480 frames, exactly one loop
        let topQualitySnapshot = topQuality

        DispatchQueue.global(qos: .userInitiated).async { [weak self] in
            guard let self = self else { return }
            let fm = FileManager.default
            let dir = fm.homeDirectoryForCurrentUser
                .appendingPathComponent("Desktop/muse/shuttleforge", isDirectory: true)
            try? fm.createDirectory(at: dir, withIntermediateDirectories: true)
            let stamp = DateFormatter()
            stamp.dateFormat = "yyyyMMdd-HHmmss"
            let outURL = dir.appendingPathComponent(
                "BeachLoop-2880x1800-16s-\(stamp.string(from: Date())).mp4")

            func fail(_ message: String) {
                DispatchQueue.main.async {
                    self.recording = false
                    self.recordStatus = ""
                    let alert = NSAlert()
                    alert.messageText = "录制失败"
                    alert.informativeText = message
                    alert.runModal()
                }
            }

            let writer: AVAssetWriter
            do {
                writer = try AVAssetWriter(outputURL: outURL, fileType: .mp4)
            } catch {
                fail("\(error)")
                return
            }
            let settings: [String: Any] = [
                AVVideoCodecKey: AVVideoCodecType.h264,
                AVVideoWidthKey: width,
                AVVideoHeightKey: height,
                AVVideoCompressionPropertiesKey: [
                    AVVideoAverageBitRateKey: 40_000_000,
                    AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel,
                    AVVideoMaxKeyFrameIntervalKey: Int(fps) * 2
                ]
            ]
            let input = AVAssetWriterInput(mediaType: .video, outputSettings: settings)
            input.expectsMediaDataInRealTime = false
            let adaptor = AVAssetWriterInputPixelBufferAdaptor(
                assetWriterInput: input,
                sourcePixelBufferAttributes: [
                    kCVPixelBufferPixelFormatTypeKey as String: Int(kCVPixelFormatType_32BGRA),
                    kCVPixelBufferWidthKey as String: width,
                    kCVPixelBufferHeightKey as String: height,
                    kCVPixelBufferMetalCompatibilityKey as String: true
                ])
            guard writer.canAdd(input) else {
                fail("AVAssetWriter 无法添加视频轨")
                return
            }
            writer.add(input)
            guard writer.startWriting() else {
                fail("AVAssetWriter 启动失败：\(String(describing: writer.error))")
                return
            }
            writer.startSession(atSourceTime: .zero)

            // Offscreen render target, reused for every frame.
            let texDesc = MTLTextureDescriptor.texture2DDescriptor(
                pixelFormat: .bgra8Unorm, width: width, height: height, mipmapped: false)
            texDesc.usage = [.renderTarget, .shaderRead]
            texDesc.storageMode = .shared
            guard let texture = self.device.makeTexture(descriptor: texDesc),
                  let pool = adaptor.pixelBufferPool else {
                fail("离线渲染纹理或像素缓冲池创建失败")
                writer.cancelWriting()
                return
            }

            let savedQuality = self.topQuality
            self.topQuality = topQualitySnapshot
            for frame in 0..<frameTotal {
                let time = Double(frame) / Double(fps)
                guard let commandBuffer = self.queue.makeCommandBuffer() else {
                    fail("命令缓冲创建失败（帧 \(frame)）")
                    writer.cancelWriting()
                    self.topQuality = savedQuality
                    return
                }
                self.encode(into: texture, time: time, commandBuffer: commandBuffer)
                commandBuffer.commit()
                commandBuffer.waitUntilCompleted()

                var pixelBuffer: CVPixelBuffer?
                let status = CVPixelBufferPoolCreatePixelBuffer(nil, pool, &pixelBuffer)
                guard status == kCVReturnSuccess, let pb = pixelBuffer else {
                    fail("像素缓冲创建失败（帧 \(frame)）")
                    writer.cancelWriting()
                    self.topQuality = savedQuality
                    return
                }
                CVPixelBufferLockBaseAddress(pb, [])
                if let base = CVPixelBufferGetBaseAddress(pb) {
                    let rowBytes = CVPixelBufferGetBytesPerRow(pb)
                    texture.getBytes(base, bytesPerRow: rowBytes,
                                     from: MTLRegionMake2D(0, 0, width, height),
                                     mipmapLevel: 0)
                }
                CVPixelBufferUnlockBaseAddress(pb, [])

                while !input.isReadyForMoreMediaData {
                    Thread.sleep(forTimeInterval: 0.005)
                }
                let pts = CMTime(value: CMTimeValue(frame), timescale: fps)
                if !adaptor.append(pb, withPresentationTime: pts) {
                    fail("写入帧失败（帧 \(frame)）：\(String(describing: writer.error))")
                    writer.cancelWriting()
                    self.topQuality = savedQuality
                    return
                }
                if frame % 15 == 0 || frame == frameTotal - 1 {
                    let pct = Int(Double(frame + 1) / Double(frameTotal) * 100)
                    DispatchQueue.main.async {
                        self.recordStatus = "录制中 2880×1800 30fps 一圈16s：\(pct)%（\(frame + 1)/\(frameTotal) 帧）"
                    }
                }
            }
            self.topQuality = savedQuality
            input.markAsFinished()
            let semaphore = DispatchSemaphore(value: 0)
            writer.finishWriting { semaphore.signal() }
            semaphore.wait()

            DispatchQueue.main.async {
                self.recording = false
                self.recordStatus = ""
                if writer.status == .completed {
                    NSWorkspace.shared.activateFileViewerSelecting([outURL])
                } else {
                    let alert = NSAlert()
                    alert.messageText = "录制未完成"
                    alert.informativeText = "\(String(describing: writer.error))"
                    alert.runModal()
                }
            }
        }
    }
}

final class BeachView: MTKView {
    var renderer: Renderer?
    override var acceptsFirstResponder: Bool { true }

    override func keyDown(with event: NSEvent) {
        guard let renderer = renderer else { return }
        switch event.keyCode {
        case 53: // Esc
            NSApp.terminate(nil)
        case 49: // Space
            renderer.paused.toggle()
        default:
            switch (event.charactersIgnoringModifiers ?? "").lowercased() {
            case "r":
                renderer.startRecording()
            case "q":
                renderer.topQuality.toggle()
            case "h":
                renderer.hudVisible.toggle()
            case "f":
                window?.toggleFullScreen(nil)
            default:
                super.keyDown(with: event)
            }
        }
    }

    override func mouseDown(with event: NSEvent) {
        window?.makeFirstResponder(self)
    }
}

final class AppDelegate: NSObject, NSApplicationDelegate {
    var window: NSWindow?
    var renderer: Renderer?

    func applicationDidFinishLaunching(_ notification: Notification) {
        guard let device = MTLCreateSystemDefaultDevice() else {
            let alert = NSAlert()
            alert.messageText = "此 Mac 无可用 Metal 设备"
            alert.runModal()
            NSApp.terminate(nil)
            return
        }
        guard let renderer = Renderer(device: device) else {
            let alert = NSAlert()
            alert.messageText = "Metal 命令队列创建失败"
            alert.runModal()
            NSApp.terminate(nil)
            return
        }
        self.renderer = renderer

        let screen = NSScreen.main ?? NSScreen.screens[0]
        let rect = screen.visibleFrame
        let window = NSWindow(contentRect: rect,
                              styleMask: [.titled, .closable, .resizable, .fullSizeContentView],
                              backing: .buffered, defer: false)
        window.title = "BeachLoop — 原生 Metal 观海循环"
        window.isReleasedWhenClosed = false

        let view = BeachView(frame: rect, device: device)
        view.renderer = renderer
        renderer.view = view
        view.delegate = renderer
        view.colorPixelFormat = .bgra8Unorm
        view.framebufferOnly = true
        view.autoResizeDrawable = false
        view.preferredFramesPerSecond = 60
        view.enableSetNeedsDisplay = false
        view.isPaused = false
        // Native drawable: points x backing scale (2880x1800 on the
        // owner's Retina panel); the renderer adapts from there.
        view.drawableSize = CGSize(width: rect.width * screen.backingScaleFactor,
                                   height: rect.height * screen.backingScaleFactor)

        let hud = NSTextField(labelWithString: "BeachLoop 原生 Metal")
        hud.font = NSFont.monospacedSystemFont(ofSize: 13, weight: .regular)
        hud.textColor = .white
        hud.backgroundColor = NSColor.black.withAlphaComponent(0.45)
        hud.drawsBackground = true
        hud.isBezeled = false
        hud.frame = NSRect(x: 12, y: rect.height - 36, width: 900, height: 24)
        hud.autoresizingMask = [.maxXMargin, .minYMargin]
        view.addSubview(hud)
        renderer.hud = hud

        window.contentView = view
        window.makeKeyAndOrderFront(nil)
        window.makeFirstResponder(view)
        self.window = window

        if let err = renderer.shaderError {
            let alert = NSAlert()
            alert.messageText = "Metal 着色器编译失败"
            alert.informativeText = err
            alert.runModal()
        }
        // Enter fullscreen for the screensaver feel (F toggles, Esc quits).
        DispatchQueue.main.async {
            window.toggleFullScreen(nil)
        }
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        true
    }
}

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.activate(ignoringOtherApps: true)
app.run()
