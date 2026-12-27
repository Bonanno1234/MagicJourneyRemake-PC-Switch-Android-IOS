package com.bonano.magicjourney

object PeachNative {
    init {
        System.loadLibrary("peach_android")
    }

    const val FB_W = 512
    const val FB_H = 275

    @JvmStatic
    external fun nativeInit(pcPath: String, datPath: String): Boolean

    @JvmStatic
    external fun nativeStepFrame(
        outArgb: IntArray,
        doorMask: Int,
        bigMask: Int,
        sys1ClearMask: Int,
        sys2ClearMask: Int
    )

    @JvmStatic
    external fun nativeMixAudio(
        outPcm: ShortArray,
        numFrames: Int,
        volume: Float,
        muted: Boolean
    )

    @JvmStatic
    external fun nativeSaveNvram()

    @JvmStatic
    external fun nativeDestroy()
}
