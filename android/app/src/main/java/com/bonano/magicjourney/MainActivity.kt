package com.bonano.magicjourney

import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import android.os.Bundle
import android.view.WindowManager
import androidx.appcompat.app.AppCompatActivity
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import java.io.File
import java.io.FileOutputStream

class MainActivity : AppCompatActivity() {

    private lateinit var cabinetView: CabinetView
    private var audioTrack: AudioTrack? = null
    private var audioThread: Thread? = null
    @Volatile private var audioRunning = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        hideSystemBars()

        val pcFile = File(filesDir, "peach.pc")
        val datFile = File(filesDir, "PEACH.DAT")
        if (!pcFile.exists()) copyAssetToFile("peach.pc", pcFile)
        if (!datFile.exists()) copyAssetToFile("peach_default.dat", datFile)

        PeachNative.nativeInit(pcFile.absolutePath, datFile.absolutePath)

        cabinetView = CabinetView(this) { finish() }
        setContentView(cabinetView)
    }

    override fun onResume() {
        super.onResume()
        hideSystemBars()
        startAudio()
        cabinetView.startLoop()
    }

    override fun onPause() {
        cabinetView.stopLoop()
        stopAudio()
        PeachNative.nativeSaveNvram()
        super.onPause()
    }

    override fun onDestroy() {
        PeachNative.nativeDestroy()
        super.onDestroy()
    }

    private fun hideSystemBars() {
        WindowCompat.setDecorFitsSystemWindows(window, false)
        val ctrl = WindowInsetsControllerCompat(window, window.decorView)
        ctrl.hide(WindowInsetsCompat.Type.systemBars())
        ctrl.systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
    }

    private fun copyAssetToFile(assetName: String, dst: File) {
        assets.open(assetName).use { input ->
            FileOutputStream(dst).use { output ->
                input.copyTo(output)
            }
        }
    }

    private fun startAudio() {
        if (audioRunning) return
        val sampleRate = 44100
        val minBuf = AudioTrack.getMinBufferSize(
            sampleRate,
            AudioFormat.CHANNEL_OUT_STEREO,
            AudioFormat.ENCODING_PCM_16BIT
        )
        val bufBytes = maxOf(minBuf, 735 * 4 * 4)
        val track = AudioTrack.Builder()
            .setAudioAttributes(
                AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                    .build()
            )
            .setAudioFormat(
                AudioFormat.Builder()
                    .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                    .setSampleRate(sampleRate)
                    .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
                    .build()
            )
            .setBufferSizeInBytes(bufBytes)
            .setTransferMode(AudioTrack.MODE_STREAM)
            .build()

        audioTrack = track
        audioRunning = true
        track.play()

        audioThread = Thread {
            val chunkFrames = 735
            val pcm = ShortArray(chunkFrames * 2)
            while (audioRunning) {
                PeachNative.nativeMixAudio(pcm, chunkFrames, cabinetView.volume, cabinetView.muted)
                track.write(pcm, 0, pcm.size)
            }
        }.apply {
            priority = Thread.MAX_PRIORITY
            start()
        }
    }

    private fun stopAudio() {
        audioRunning = false
        try { audioThread?.join(300) } catch (_: Exception) {}
        audioThread = null
        audioTrack?.let {
            try { it.stop() } catch (_: Exception) {}
            try { it.release() } catch (_: Exception) {}
        }
        audioTrack = null
    }
}
