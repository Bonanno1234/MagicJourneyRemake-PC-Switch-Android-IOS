import UIKit
import AVFoundation

class GameViewController: UIViewController {
    private var cabinetView: CabinetView!
    private var displayLink: CADisplayLink?
    private var audioEngine: AVAudioEngine?

    override var prefersStatusBarHidden: Bool { true }
    override var prefersHomeIndicatorAutoHidden: Bool { true }
    override var supportedInterfaceOrientations: UIInterfaceOrientationMask { .landscape }

    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = UIColor(red: 14/255, green: 17/255, blue: 23/255, alpha: 1)

        let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask).first!
        let datUrl = docs.appendingPathComponent("PEACH.DAT")
        let pcUrl = Bundle.main.url(forResource: "peach", withExtension: "pc")!

        if !FileManager.default.fileExists(atPath: datUrl.path),
           let defDat = Bundle.main.url(forResource: "peach_default", withExtension: "dat") {
            try? FileManager.default.copyItem(at: defDat, to: datUrl)
        }

        _ = PeachBridge.initWithPcPath(pcUrl.path, datPath: datUrl.path)

        cabinetView = CabinetView(frame: view.bounds)
        cabinetView.autoresizingMask = [.flexibleWidth, .flexibleHeight]
        view.addSubview(cabinetView)

        setupAudio()
        startLoop()
    }

    override func viewWillDisappear(_ animated: Bool) {
        super.viewWillDisappear(animated)
        PeachBridge.saveNvram()
    }

    private func startLoop() {
        let link = CADisplayLink(target: self, selector: #selector(onTick))
        link.preferredFramesPerSecond = 60
        link.add(to: .main, forMode: .common)
        displayLink = link
    }

    @objc private func onTick() {
        cabinetView.stepAndRender()
    }

    private func setupAudio() {
        let session = AVAudioSession.sharedInstance()
        try? session.setCategory(.playback, mode: .default, options: [.mixWithOthers])
        try? session.setPreferredSampleRate(44100.0)
        try? session.setActive(true)

        let engine = AVAudioEngine()
        guard let fmt = AVAudioFormat(standardFormatWithSampleRate: 44100.0, channels: 2) else { return }
        weak var weakView = cabinetView
        let srcNode = AVAudioSourceNode(format: fmt) { _, _, frameCount, audioBufferList -> OSStatus in
            let abl = UnsafeMutableAudioBufferListPointer(audioBufferList)
            let left = abl[0].mData?.assumingMemoryBound(to: Float.self)
            let right = (abl.count > 1) ? abl[1].mData?.assumingMemoryBound(to: Float.self) : nil
            let vol: Float = weakView?.volume ?? 1.0
            let muted: Bool = weakView?.muted ?? false
            PeachBridge.mixAudioLeft(left!, right: right ?? left!, frames: Int32(frameCount), volume: vol, muted: muted)
            return noErr
        }

        engine.attach(srcNode)
        engine.connect(srcNode, to: engine.mainMixerNode, format: fmt)
        try? engine.start()
        audioEngine = engine
    }
}
