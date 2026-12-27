package com.bonano.magicjourney

import android.content.Context
import android.graphics.*
import android.os.SystemClock
import android.view.MotionEvent
import android.view.View
import kotlin.math.min

class CabinetView(
    context: Context,
    private val onExitRequested: () -> Unit
) : View(context) {

    private companion object {
        const val VIRT_W = 1280f
        const val VIRT_H = 720f
        const val VIEW_X = 128f
        const val VIEW_Y = 58f
        const val VIEW_W = 1024f
        const val VIEW_H = 550f
    }

    private data class SideBtn(val rect: RectF, val keyHint: String, val label: String, val actionId: Int)

    private val isEn = BuildConfig.IS_EN
    private val marqueeTitle = if (isEn) "MAGIC JOURNEY" else "TIÊN ĐÀO DIỄN NGHĨA"
    private val marqueeSub = if (isEn) "Remastered by Bonano" else "Bản làm lại bởi Bonano"
    private val bigLabels = if (isEn) {
        arrayOf("LEFT", "RIGHT", "CANCEL", "START")
    } else {
        arrayOf("TRÁI", "PHẢI", "HỦY CƯỢC", "BẮT ĐẦU")
    }
    private val betLabels = arrayOf("A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "R")

    private val sideBtns = arrayOf(
        SideBtn(RectF(12f, 70f, 116f, 134f),  if (isEn) "COIN" else "XU",      if (isEn) "INSERT" else "THẢ XU",  300),
        SideBtn(RectF(12f, 150f, 116f, 214f), "KEY IN",                        if (isEn) "CREDIT" else "NẠP ĐIỂM", 301),
        SideBtn(RectF(12f, 230f, 116f, 294f), "KEY OUT",                       if (isEn) "PAYOUT" else "XẢ ĐIỂM",  302),
        SideBtn(RectF(1164f, 70f, 1268f, 134f), "TEST",                        if (isEn) "SETUP" else "CÀI ĐẶT",   303),
        SideBtn(RectF(1164f, 150f, 1268f, 214f), if (isEn) "AUDIO" else "LOA", if (isEn) "MUTE" else "TẮT TIẾNG",  401),
        SideBtn(RectF(1164f, 230f, 1268f, 294f), if (isEn) "EXIT" else "THOÁT", if (isEn) "QUIT" else "ĐÓNG APP",  402)
    )

    private val pixels = IntArray(PeachNative.FB_W * PeachNative.FB_H)
    private val gameBitmap = Bitmap.createBitmap(PeachNative.FB_W, PeachNative.FB_H, Bitmap.Config.ARGB_8888)
    private val bmpPaint = Paint().apply { isFilterBitmap = false }
    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.FILL }
    private val strokePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 2f
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        textAlign = Paint.Align.CENTER
        typeface = Typeface.create(Typeface.SANS_SERIF, Typeface.BOLD)
    }

    private var scale = 1f
    private var offsetX = 0f
    private var offsetY = 0f

    // Multi-touch active actions: pointerId -> actionId, plus 90ms latch so quick taps never drop
    private val pointerActions = HashMap<Int, Int>()
    private val latchedUntil = HashMap<Int, Long>()
    private var pulseSys1Mask = 0
    private var pulseSys1Until = 0L
    private var pulseSys2Mask = 0
    private var pulseSys2Until = 0L

    @Volatile var muted = false
    @Volatile var volume = 1.0f

    private var toastMsg = if (isEn) "Magic Journey — Ready!" else "Tiên Đào Diễn Nghĩa — Sẵn sàng!"
    private var toastUntil = SystemClock.uptimeMillis() + 2500L
    private var lastSaveMs = SystemClock.uptimeMillis()

    private val screenBetRects = Array(16) { i ->
        RectF(VIEW_X + 18f + i * 61.75f, VIEW_Y + 412f, VIEW_X + 18f + (i + 1) * 61.75f - 2f, VIEW_Y + 506f)
    }
    private val bottomBetRects = Array(16) { i ->
        RectF(128f + i * 64f + 2f, 614f, 128f + (i + 1) * 64f - 2f, 654f)
    }
    private val bigBtnRects = Array(4) { q ->
        RectF(128f + q * 256f + 6f, 660f, 128f + (q + 1) * 256f - 6f, 712f)
    }

    private val frameRunnable = object : Runnable {
        override fun run() {
            stepAndDraw()
            postOnAnimation(this)
        }
    }

    fun startLoop() {
        removeCallbacks(frameRunnable)
        postOnAnimation(frameRunnable)
    }

    fun stopLoop() {
        removeCallbacks(frameRunnable)
    }

    private fun stepAndDraw() {
        val now = SystemClock.uptimeMillis()
        var doorMask = 0
        var bigMask = 0
        var sys1Mask = 0
        var sys2Mask = 0

        synchronized(pointerActions) {
            for (act in pointerActions.values) {
                when {
                    act in 0..15 -> doorMask = doorMask or (1 shl act)
                    act in 200..203 -> bigMask = bigMask or (1 shl (act - 200))
                }
            }
            val it = latchedUntil.entries.iterator()
            while (it.hasNext()) {
                val (act, until) = it.next()
                if (now < until) {
                    when {
                        act in 0..15 -> doorMask = doorMask or (1 shl act)
                        act in 200..203 -> bigMask = bigMask or (1 shl (act - 200))
                    }
                } else {
                    it.remove()
                }
            }
        }
        if (now < pulseSys1Until) sys1Mask = sys1Mask or pulseSys1Mask
        if (now < pulseSys2Until) sys2Mask = sys2Mask or pulseSys2Mask

        PeachNative.nativeStepFrame(pixels, doorMask, bigMask, sys1Mask, sys2Mask)
        gameBitmap.setPixels(pixels, 0, PeachNative.FB_W, 0, 0, PeachNative.FB_W, PeachNative.FB_H)

        if (now - lastSaveMs > 10000L) {
            PeachNative.nativeSaveNvram()
            lastSaveMs = now
        }
        invalidate()
    }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        super.onSizeChanged(w, h, oldw, oldh)
        scale = min(w / VIRT_W, h / VIRT_H)
        offsetX = (w - VIRT_W * scale) * 0.5f
        offsetY = (h - VIRT_H * scale) * 0.5f
    }

    private fun hitTest(vx: Float, vy: Float): Int {
        for (sb in sideBtns) {
            if (sb.rect.contains(vx, vy)) return sb.actionId
        }
        for (q in 0..3) {
            if (bigBtnRects[q].contains(vx, vy)) return 200 + q
        }
        for (i in 0..15) {
            if (bottomBetRects[i].contains(vx, vy)) return i
        }
        for (i in 0..15) {
            if (screenBetRects[i].contains(vx, vy)) return i
        }
        if (vy >= VIEW_Y + 512f && vy < VIEW_Y + 550f && vx >= VIEW_X + 18f && vx < VIEW_X + 1006f) {
            val q = ((vx - (VIEW_X + 18f)) / 247f).toInt()
            if (q in 0..3) return 200 + q
        }
        return -1
    }

    private fun triggerSideAction(act: Int) {
        val now = SystemClock.uptimeMillis()
        when (act) {
            300 -> { pulseSys1Mask = 0x10; pulseSys1Until = now + 120L }
            301 -> { pulseSys2Mask = 0x10; pulseSys2Until = now + 120L }
            302 -> { pulseSys2Mask = 0x20; pulseSys2Until = now + 120L }
            303 -> { pulseSys1Mask = 0x02; pulseSys1Until = now + 120L }
            401 -> {
                muted = !muted
                toastMsg = if (isEn) {
                    if (muted) "Audio Muted" else "Audio Unmuted"
                } else {
                    if (muted) "Đã tắt âm thanh" else "Đã bật âm thanh"
                }
                toastUntil = now + 1800L
            }
            402 -> onExitRequested()
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        val actionMasked = event.actionMasked
        val idx = event.actionIndex
        val pid = event.getPointerId(idx)

        when (actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val vx = (event.getX(idx) - offsetX) / scale
                val vy = (event.getY(idx) - offsetY) / scale
                val act = hitTest(vx, vy)
                if (act >= 300) {
                    triggerSideAction(act)
                } else if (act >= 0) {
                    val now = SystemClock.uptimeMillis()
                    synchronized(pointerActions) {
                        pointerActions[pid] = act
                        latchedUntil[act] = now + 90L
                    }
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                synchronized(pointerActions) { pointerActions.remove(pid) }
            }
            MotionEvent.ACTION_CANCEL -> {
                synchronized(pointerActions) { pointerActions.clear() }
            }
        }
        return true
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        canvas.drawColor(Color.rgb(14, 17, 23))

        canvas.save()
        canvas.translate(offsetX, offsetY)
        canvas.scale(scale, scale)

        // 1. Cabinet shell
        fillPaint.color = Color.rgb(23, 33, 54)
        canvas.drawRect(4f, 4f, VIRT_W - 4f, VIRT_H - 4f, fillPaint)
        strokePaint.color = Color.rgb(43, 52, 69)
        canvas.drawRect(4f, 4f, VIRT_W - 4f, VIRT_H - 4f, strokePaint)

        // 2. Top Marquee
        fillPaint.color = Color.rgb(14, 17, 23)
        canvas.drawRect(12f, 6f, VIRT_W - 12f, 52f, fillPaint)
        strokePaint.color = Color.rgb(255, 210, 63)
        canvas.drawRect(12f, 6f, VIRT_W - 12f, 52f, strokePaint)
        strokePaint.color = Color.rgb(34, 211, 238)
        canvas.drawRect(15f, 9f, VIRT_W - 15f, 49f, strokePaint)

        textPaint.textSize = 22f
        textPaint.color = Color.rgb(255, 210, 63)
        canvas.drawText(marqueeTitle, VIRT_W * 0.5f, 29f, textPaint)
        textPaint.textSize = 13f
        textPaint.color = Color.rgb(235, 242, 252)
        canvas.drawText(marqueeSub, VIRT_W * 0.5f, 45f, textPaint)

        // 3. CRT Neon Frame + Game Bitmap
        fillPaint.color = Color.rgb(14, 17, 23)
        canvas.drawRect(VIEW_X - 4f, VIEW_Y - 4f, VIEW_X + VIEW_W + 4f, VIEW_Y + VIEW_H + 4f, fillPaint)
        strokePaint.color = Color.rgb(34, 211, 238)
        canvas.drawRect(VIEW_X - 4f, VIEW_Y - 4f, VIEW_X + VIEW_W + 4f, VIEW_Y + VIEW_H + 4f, strokePaint)
        strokePaint.color = Color.rgb(255, 210, 63)
        canvas.drawRect(VIEW_X - 2f, VIEW_Y - 2f, VIEW_X + VIEW_W + 2f, VIEW_Y + VIEW_H + 2f, strokePaint)

        canvas.drawBitmap(gameBitmap, null, RectF(VIEW_X, VIEW_Y, VIEW_X + VIEW_W, VIEW_Y + VIEW_H), bmpPaint)

        val activeSet = synchronized(pointerActions) { pointerActions.values.toSet() }
        val now = SystemClock.uptimeMillis()

        // 4. Side Buttons
        for (sb in sideBtns) {
            val pressed = (sb.actionId == 300 && now < pulseSys1Until && (pulseSys1Mask and 0x10) != 0) ||
                (sb.actionId == 301 && now < pulseSys2Until && (pulseSys2Mask and 0x10) != 0) ||
                (sb.actionId == 302 && now < pulseSys2Until && (pulseSys2Mask and 0x20) != 0) ||
                (sb.actionId == 303 && now < pulseSys1Until && (pulseSys1Mask and 0x02) != 0) ||
                (sb.actionId == 401 && muted)
            val r = sb.rect
            fillPaint.color = if (pressed) Color.rgb(34, 211, 238) else Color.rgb(14, 17, 23)
            canvas.drawRect(r, fillPaint)
            if (!pressed) {
                fillPaint.color = Color.rgb(36, 46, 66)
                canvas.drawRect(r.left + 1f, r.top + 1f, r.right - 1f, r.top + 25f, fillPaint)
            }
            strokePaint.color = if (pressed) Color.rgb(255, 210, 63) else Color.rgb(56, 70, 96)
            canvas.drawRect(r, strokePaint)

            textPaint.textSize = 14f
            textPaint.color = if (pressed) Color.rgb(14, 17, 23) else Color.rgb(255, 210, 63)
            canvas.drawText(sb.keyHint, r.centerX(), r.top + 19f, textPaint)
            textPaint.color = if (pressed) Color.rgb(14, 17, 23) else Color.rgb(240, 246, 252)
            canvas.drawText(sb.label, r.centerX(), r.top + 49f, textPaint)
        }

        // 5. Bottom 16 Bet Doors
        for (i in 0..15) {
            val r = bottomBetRects[i]
            val prs = activeSet.contains(i)
            fillPaint.color = if (prs) Color.rgb(34, 211, 238) else Color.rgb(28, 37, 56)
            canvas.drawRect(r, fillPaint)
            strokePaint.color = if (prs) Color.WHITE else Color.rgb(75, 90, 120)
            canvas.drawRect(r, strokePaint)
            textPaint.textSize = 18f
            textPaint.color = if (prs) Color.rgb(14, 17, 23) else Color.rgb(225, 232, 245)
            canvas.drawText(betLabels[i], r.centerX(), r.centerY() + 7f, textPaint)
        }

        // 6. Bottom 4 Big Arcade Buttons
        for (q in 0..3) {
            val r = bigBtnRects[q]
            val prs = activeSet.contains(200 + q)
            fillPaint.color = when {
                prs && q == 3 -> Color.rgb(255, 210, 63)
                prs -> Color.rgb(34, 211, 238)
                q == 3 -> Color.rgb(36, 78, 62)
                else -> Color.rgb(30, 42, 68)
            }
            canvas.drawRect(r, fillPaint)
            strokePaint.color = when {
                prs -> Color.WHITE
                q == 3 -> Color.rgb(255, 210, 63)
                else -> Color.rgb(34, 211, 238)
            }
            canvas.drawRect(r, strokePaint)
            textPaint.textSize = 19f
            textPaint.color = if (prs) Color.rgb(14, 17, 23) else Color.rgb(245, 248, 252)
            canvas.drawText(bigLabels[q], r.centerX(), r.centerY() + 7f, textPaint)
        }

        // 7. Toast notification
        if (now < toastUntil && toastMsg.isNotEmpty()) {
            val tr = RectF(VIRT_W * 0.5f - 220f, VIEW_Y + 12f, VIRT_W * 0.5f + 220f, VIEW_Y + 50f)
            fillPaint.color = Color.rgb(14, 17, 23)
            canvas.drawRect(tr, fillPaint)
            strokePaint.color = Color.rgb(255, 210, 63)
            canvas.drawRect(tr, strokePaint)
            textPaint.textSize = 18f
            textPaint.color = Color.rgb(255, 210, 63)
            canvas.drawText(toastMsg, VIRT_W * 0.5f, tr.centerY() + 6f, textPaint)
        }

        canvas.restore()
    }
}
