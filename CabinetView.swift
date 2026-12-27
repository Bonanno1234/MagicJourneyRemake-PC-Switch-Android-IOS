import UIKit

class CabinetView: UIView {
    private static let virtW: CGFloat = 1280
    private static let virtH: CGFloat = 720
    private static let viewX: CGFloat = 128
    private static let viewY: CGFloat = 58
    private static let viewW: CGFloat = 1024
    private static let viewH: CGFloat = 550
    private static let fbW = 512
    private static let fbH = 275

    private struct SideBtn {
        let rect: CGRect
        let keyHint: String
        let label: String
        let actionId: Int
    }

    #if LANG_EN
    private let isEn = true
    private let marqueeTitle = "MAGIC JOURNEY"
    private let marqueeSub = "Remastered by Bonano"
    private let bigLabels = ["LEFT", "RIGHT", "CANCEL", "START"]
    #else
    private let isEn = false
    private let marqueeTitle = "TIÊN ĐÀO DIỄN NGHĨA"
    private let marqueeSub = "Bản làm lại bởi Bonano"
    private let bigLabels = ["TRÁI", "PHẢI", "HỦY CƯỢC", "BẮT ĐẦU"]
    #endif

    private let betLabels = ["A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "R"]
    private lazy var sideBtns: [SideBtn] = [
        SideBtn(rect: CGRect(x: 12, y: 70, width: 104, height: 64),   keyHint: isEn ? "COIN" : "XU",      label: isEn ? "INSERT" : "THẢ XU",   actionId: 300),
        SideBtn(rect: CGRect(x: 12, y: 150, width: 104, height: 64),  keyHint: "KEY IN",                  label: isEn ? "CREDIT" : "NẠP ĐIỂM", actionId: 301),
        SideBtn(rect: CGRect(x: 12, y: 230, width: 104, height: 64),  keyHint: "KEY OUT",                 label: isEn ? "PAYOUT" : "XẢ ĐIỂM",  actionId: 302),
        SideBtn(rect: CGRect(x: 1164, y: 70, width: 104, height: 64), keyHint: "TEST",                    label: isEn ? "SETUP" : "CÀI ĐẶT",   actionId: 303),
        SideBtn(rect: CGRect(x: 1164, y: 150, width: 104, height: 64),keyHint: isEn ? "AUDIO" : "LOA",    label: isEn ? "MUTE" : "TẮT TIẾNG",  actionId: 401)
    ]

    private let screenBetRects: [CGRect] = (0..<16).map { i in
        CGRect(x: 128 + 18 + CGFloat(i) * 61.75, y: 58 + 412, width: 59.75, height: 94)
    }
    private let bottomBetRects: [CGRect] = (0..<16).map { i in
        CGRect(x: 128 + CGFloat(i) * 64 + 2, y: 614, width: 60, height: 40)
    }
    private let bigBtnRects: [CGRect] = (0..<4).map { q in
        CGRect(x: 128 + CGFloat(q) * 256 + 6, y: 660, width: 244, height: 52)
    }

    private var rgbaBuf = [UInt8](repeating: 0, count: 512 * 275 * 4)
    private var gameImage: CGImage?
    private let colorSpace = CGColorSpaceCreateDeviceRGB()

    private var touchActions: [ObjectIdentifier: Int] = [:]
    private var latchedUntil: [Int: TimeInterval] = [:]
    private var pulseSys1Mask: UInt8 = 0
    private var pulseSys1Until: TimeInterval = 0
    private var pulseSys2Mask: UInt8 = 0
    private var pulseSys2Until: TimeInterval = 0

    var volume: Float = 1.0
    var muted: Bool = false

    private var toastMsg: String = ""
    private var toastUntil: TimeInterval = 0
    private var lastSave: TimeInterval = CACurrentMediaTime()

    private var drawScale: CGFloat = 1
    private var drawOffsetX: CGFloat = 0
    private var drawOffsetY: CGFloat = 0

    override init(frame: CGRect) {
        super.init(frame: frame)
        isMultipleTouchEnabled = true
        backgroundColor = UIColor(red: 14/255, green: 17/255, blue: 23/255, alpha: 1)
        toastMsg = isEn ? "Magic Journey — Ready!" : "Tiên Đào Diễn Nghĩa — Sẵn sàng!"
        toastUntil = CACurrentMediaTime() + 2.5
    }

    required init?(coder: NSCoder) { fatalError("init(coder:) not implemented") }

    override func layoutSubviews() {
        super.layoutSubviews()
        drawScale = min(bounds.width / Self.virtW, bounds.height / Self.virtH)
        drawOffsetX = (bounds.width - Self.virtW * drawScale) * 0.5
        drawOffsetY = (bounds.height - Self.virtH * drawScale) * 0.5
    }

    func stepAndRender() {
        let now = CACurrentMediaTime()
        var doorMask: UInt32 = 0
        var bigMask: UInt32 = 0
        var sys1Mask: UInt8 = 0
        var sys2Mask: UInt8 = 0

        for act in touchActions.values {
            if act >= 0 && act < 16 { doorMask |= (1 << UInt32(act)) }
            else if act >= 200 && act < 204 { bigMask |= (1 << UInt32(act - 200)) }
        }
        for (act, until) in latchedUntil {
            if now < until {
                if act >= 0 && act < 16 { doorMask |= (1 << UInt32(act)) }
                else if act >= 200 && act < 204 { bigMask |= (1 << UInt32(act - 200)) }
            } else {
                latchedUntil.removeValue(forKey: act)
            }
        }
        if now < pulseSys1Until { sys1Mask |= pulseSys1Mask }
        if now < pulseSys2Until { sys2Mask |= pulseSys2Mask }

        rgbaBuf.withUnsafeMutableBytes { ptr in
            guard let base = ptr.baseAddress?.assumingMemoryBound(to: UInt8.self) else { return }
            PeachBridge.stepFrame(intoRgba: base, doorMask: doorMask, bigMask: bigMask, sys1Clear: sys1Mask, sys2Clear: sys2Mask)
        }

        let data = Data(rgbaBuf)
        if let provider = CGDataProvider(data: data as CFData) {
            let info = CGBitmapInfo(rawValue: CGImageAlphaInfo.premultipliedLast.rawValue | CGBitmapInfo.byteOrder32Big.rawValue)
            gameImage = CGImage(
                width: Self.fbW, height: Self.fbH,
                bitsPerComponent: 8, bitsPerPixel: 32, bytesPerRow: Self.fbW * 4,
                space: colorSpace, bitmapInfo: info, provider: provider,
                decode: nil, shouldInterpolate: false, intent: .defaultIntent
            )
        }

        if now - lastSave > 10.0 {
            PeachBridge.saveNvram()
            lastSave = now
        }
        setNeedsDisplay()
    }

    private func hitTestVirt(_ p: CGPoint) -> Int {
        for sb in sideBtns { if sb.rect.contains(p) { return sb.actionId } }
        for q in 0..<4 { if bigBtnRects[q].contains(p) { return 200 + q } }
        for i in 0..<16 { if bottomBetRects[i].contains(p) { return i } }
        for i in 0..<16 { if screenBetRects[i].contains(p) { return i } }
        if p.y >= Self.viewY + 512 && p.y < Self.viewY + 550 && p.x >= Self.viewX + 18 && p.x < Self.viewX + 1006 {
            let q = Int((p.x - (Self.viewX + 18)) / 247)
            if q >= 0 && q < 4 { return 200 + q }
        }
        return -1
    }

    private func triggerSide(_ act: Int) {
        let now = CACurrentMediaTime()
        switch act {
        case 300: pulseSys1Mask = 0x10; pulseSys1Until = now + 0.12
        case 301: pulseSys2Mask = 0x10; pulseSys2Until = now + 0.12
        case 302: pulseSys2Mask = 0x20; pulseSys2Until = now + 0.12
        case 303: pulseSys1Mask = 0x02; pulseSys1Until = now + 0.12
        case 401:
            muted.toggle()
            toastMsg = isEn ? (muted ? "Audio Muted" : "Audio Unmuted") : (muted ? "Đã tắt âm thanh" : "Đã bật âm thanh")
            toastUntil = now + 1.8
        default: break
        }
    }

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        let now = CACurrentMediaTime()
        for t in touches {
            let loc = t.location(in: self)
            let vp = CGPoint(x: (loc.x - drawOffsetX) / drawScale, y: (loc.y - drawOffsetY) / drawScale)
            let act = hitTestVirt(vp)
            if act >= 300 {
                triggerSide(act)
            } else if act >= 0 {
                touchActions[ObjectIdentifier(t)] = act
                latchedUntil[act] = now + 0.09
            }
        }
    }

    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) {
        for t in touches { touchActions.removeValue(forKey: ObjectIdentifier(t)) }
    }

    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) {
        for t in touches { touchActions.removeValue(forKey: ObjectIdentifier(t)) }
    }

    private func drawCentered(_ text: String, in rect: CGRect, size: CGFloat, color: UIColor) {
        let style = NSMutableParagraphStyle()
        style.alignment = .center
        let attrs: [NSAttributedString.Key: Any] = [
            .font: UIFont.boldSystemFont(ofSize: size),
            .foregroundColor: color,
            .paragraphStyle: style
        ]
        let sz = (text as NSString).size(withAttributes: attrs)
        let r = CGRect(x: rect.minX, y: rect.midY - sz.height * 0.5, width: rect.width, height: sz.height)
        (text as NSString).draw(in: r, withAttributes: attrs)
    }

    override func draw(_ rect: CGRect) {
        guard let ctx = UIGraphicsGetCurrentContext() else { return }
        UIColor(red: 14/255, green: 17/255, blue: 23/255, alpha: 1).setFill()
        ctx.fill(bounds)

        ctx.saveGState()
        ctx.translateBy(x: drawOffsetX, y: drawOffsetY)
        ctx.scaleBy(x: drawScale, y: drawScale)

        let cBg = UIColor(red: 14/255, green: 17/255, blue: 23/255, alpha: 1)
        let cShell = UIColor(red: 23/255, green: 33/255, blue: 54/255, alpha: 1)
        let cGold = UIColor(red: 1, green: 210/255, blue: 63/255, alpha: 1)
        let cCyan = UIColor(red: 34/255, green: 211/255, blue: 238/255, alpha: 1)

        // 1. Cabinet shell
        cShell.setFill()
        ctx.fill(CGRect(x: 4, y: 4, width: Self.virtW - 8, height: Self.virtH - 8))

        // 2. Top Marquee
        let mq = CGRect(x: 12, y: 6, width: Self.virtW - 24, height: 46)
        cBg.setFill(); ctx.fill(mq)
        cGold.setStroke(); ctx.setLineWidth(2); ctx.stroke(mq)
        cCyan.setStroke(); ctx.stroke(mq.insetBy(dx: 3, dy: 3))
        drawCentered(marqueeTitle, in: CGRect(x: 0, y: 8, width: Self.virtW, height: 24), size: 21, color: cGold)
        drawCentered(marqueeSub, in: CGRect(x: 0, y: 31, width: Self.virtW, height: 18), size: 13, color: UIColor(white: 0.94, alpha: 1))

        // 3. CRT Game Screen
        let frameRect = CGRect(x: Self.viewX - 4, y: Self.viewY - 4, width: Self.viewW + 8, height: Self.viewH + 8)
        cBg.setFill(); ctx.fill(frameRect)
        cCyan.setStroke(); ctx.stroke(frameRect)
        cGold.setStroke(); ctx.stroke(frameRect.insetBy(dx: 2, dy: 2))

        if let img = gameImage {
            ctx.saveGState()
            ctx.interpolationQuality = .none
            let dst = CGRect(x: Self.viewX, y: Self.viewY, width: Self.viewW, height: Self.viewH)
            ctx.translateBy(x: 0, y: dst.minY + dst.maxY)
            ctx.scaleBy(x: 1, y: -1)
            ctx.draw(img, in: dst)
            ctx.restoreGState()
        }

        let activeSet = Set(touchActions.values)
        let now = CACurrentMediaTime()

        // 4. Side buttons
        for sb in sideBtns {
            let prs = (sb.actionId == 300 && now < pulseSys1Until && (pulseSys1Mask & 0x10) != 0) ||
                      (sb.actionId == 301 && now < pulseSys2Until && (pulseSys2Mask & 0x10) != 0) ||
                      (sb.actionId == 302 && now < pulseSys2Until && (pulseSys2Mask & 0x20) != 0) ||
                      (sb.actionId == 303 && now < pulseSys1Until && (pulseSys1Mask & 0x02) != 0) ||
                      (sb.actionId == 401 && muted)
            (prs ? cCyan : cBg).setFill(); ctx.fill(sb.rect)
            if !prs {
                UIColor(red: 36/255, green: 46/255, blue: 66/255, alpha: 1).setFill()
                ctx.fill(CGRect(x: sb.rect.minX + 1, y: sb.rect.minY + 1, width: sb.rect.width - 2, height: 24))
            }
            (prs ? cGold : UIColor(red: 56/255, green: 70/255, blue: 96/255, alpha: 1)).setStroke()
            ctx.stroke(sb.rect)
            drawCentered(sb.keyHint, in: CGRect(x: sb.rect.minX, y: sb.rect.minY + 3, width: sb.rect.width, height: 20), size: 13, color: prs ? cBg : cGold)
            drawCentered(sb.label, in: CGRect(x: sb.rect.minX, y: sb.rect.minY + 30, width: sb.rect.width, height: 26), size: 13, color: prs ? cBg : .white)
        }

        // 5. Bottom 16 bet doors
        for i in 0..<16 {
            let r = bottomBetRects[i]
            let prs = activeSet.contains(i)
            (prs ? cCyan : UIColor(red: 28/255, green: 37/255, blue: 56/255, alpha: 1)).setFill(); ctx.fill(r)
            (prs ? UIColor.white : UIColor(red: 75/255, green: 90/255, blue: 120/255, alpha: 1)).setStroke(); ctx.stroke(r)
            drawCentered(betLabels[i], in: r, size: 18, color: prs ? cBg : UIColor(white: 0.92, alpha: 1))
        }

        // 6. Bottom 4 big buttons
        for q in 0..<4 {
            let r = bigBtnRects[q]
            let prs = activeSet.contains(200 + q)
            let bg: UIColor = prs ? (q == 3 ? cGold : cCyan) : (q == 3 ? UIColor(red: 36/255, green: 78/255, blue: 62/255, alpha: 1) : UIColor(red: 30/255, green: 42/255, blue: 68/255, alpha: 1))
            bg.setFill(); ctx.fill(r)
            (prs ? UIColor.white : (q == 3 ? cGold : cCyan)).setStroke(); ctx.stroke(r)
            drawCentered(bigLabels[q], in: r, size: 19, color: prs ? cBg : .white)
        }

        // 7. Toast
        if now < toastUntil && !toastMsg.isEmpty {
            let tr = CGRect(x: Self.virtW * 0.5 - 220, y: Self.viewY + 12, width: 440, height: 38)
            cBg.setFill(); ctx.fill(tr)
            cGold.setStroke(); ctx.stroke(tr)
            drawCentered(toastMsg, in: tr, size: 17, color: cGold)
        }

        ctx.restoreGState()
    }
}
