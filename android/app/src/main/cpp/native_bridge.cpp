#include <jni.h>
#include <mutex>
#include <memory>
#include <cstdint>
#include "peach_core.h"

static std::mutex g_mtx;
static std::unique_ptr<PeachCore> g_core;

static void apply_door(PeachCore& core, int act) {
    if (act >= 0 && act < 16) {
        static constexpr int DOOR_MAP[16][2] = {
            {0, 0x01}, {0, 0x02}, {0, 0x04}, {0, 0x08}, {0, 0x10}, {0, 0x20},
            {1, 0x01}, {1, 0x02}, {1, 0x04}, {1, 0x08}, {1, 0x10}, {1, 0x20},
            {2, 0x01}, {2, 0x02}, {2, 0x04}, {2, 0x08}
        };
        core.key_rows[DOOR_MAP[act][0]] &= ~DOOR_MAP[act][1];
    }
}

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_bonano_magicjourney_PeachNative_nativeInit(
    JNIEnv* env, jclass, jstring jPcPath, jstring jDatPath)
{
    const char* pc = env->GetStringUTFChars(jPcPath, nullptr);
    const char* dat = env->GetStringUTFChars(jDatPath, nullptr);
    std::string pc_s = pc ? pc : "";
    std::string dat_s = dat ? dat : "";
    if (pc) env->ReleaseStringUTFChars(jPcPath, pc);
    if (dat) env->ReleaseStringUTFChars(jDatPath, dat);

    std::lock_guard<std::mutex> lk(g_mtx);
    g_core = std::make_unique<PeachCore>();
    if (!g_core->load_peach_pc(pc_s, dat_s)) {
        g_core.reset();
        return JNI_FALSE;
    }
    g_core->mem[0xE00E] |= 0x01;
    g_core->reset();
    // Skip ~2.5s Z80 power-on self-test silently so first displayed frame is complete
    for (int bf = 0; bf < 150; bf++) {
        g_core->mem[0xE00E] |= 0x01;
        g_core->run_frame();
    }
    for (auto& v : g_core->voices) v.playing = false;
    g_core->lp_prev = 0.0f;
    g_core->palette_dirty = true;
    g_core->update_rgba();
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_bonano_magicjourney_PeachNative_nativeStepFrame(
    JNIEnv* env, jclass, jintArray jOutArgb,
    jint doorMask, jint bigMask, jint sys1ClearMask, jint sys2ClearMask)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    if (!g_core || !g_core->loaded) return;

    for (int i = 0; i < 5; i++) g_core->key_rows[i] = 0xFF;
    g_core->sys1 = (uint8_t)(0xFF & ~sys1ClearMask);
    g_core->sys2 = (uint8_t)(0xFF & ~sys2ClearMask);

    for (int i = 0; i < 16; i++) {
        if (doorMask & (1 << i)) apply_door(*g_core, i);
    }
    if (bigMask & 0x01) g_core->key_rows[3] &= ~0x08; // Left
    if (bigMask & 0x02) g_core->key_rows[3] &= ~0x10; // Right
    if (bigMask & 0x04) g_core->key_rows[3] &= ~0x20; // Cancel
    if (bigMask & 0x08) g_core->key_rows[4] &= ~0x01; // Start

    g_core->mem[0xE00E] |= 0x01;
    g_core->run_frame();

    jint* dst = env->GetIntArrayElements(jOutArgb, nullptr);
    if (dst) {
        const uint32_t* src = g_core->rgba_fb;
        constexpr int N = PeachCore::FB_W * PeachCore::FB_H;
        for (int i = 0; i < N; i++) {
            // Convert 0xAABBGGRR (PeachCore) -> 0xAARRGGBB (Android ARGB_8888)
            uint32_t px = src[i];
            uint32_t r = px & 0xFF;
            uint32_t g = (px >> 8) & 0xFF;
            uint32_t b = (px >> 16) & 0xFF;
            dst[i] = (jint)(0xFF000000u | (r << 16) | (g << 8) | b);
        }
        env->ReleaseIntArrayElements(jOutArgb, dst, 0);
    }
}

JNIEXPORT void JNICALL
Java_com_bonano_magicjourney_PeachNative_nativeMixAudio(
    JNIEnv* env, jclass, jshortArray jOutPcm, jint numFrames, jfloat volume, jboolean muted)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    jshort* dst = env->GetShortArrayElements(jOutPcm, nullptr);
    if (!dst) return;
    if (g_core && g_core->loaded) {
        g_core->mix_audio(reinterpret_cast<int16_t*>(dst), numFrames, volume, muted == JNI_TRUE);
    } else {
        for (int i = 0; i < numFrames * 2; i++) dst[i] = 0;
    }
    env->ReleaseShortArrayElements(jOutPcm, dst, 0);
}

JNIEXPORT void JNICALL
Java_com_bonano_magicjourney_PeachNative_nativeSaveNvram(JNIEnv*, jclass)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_core && g_core->loaded) g_core->save_nvram();
}

JNIEXPORT void JNICALL
Java_com_bonano_magicjourney_PeachNative_nativeDestroy(JNIEnv*, jclass)
{
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_core && g_core->loaded) g_core->save_nvram();
    g_core.reset();
}

} // extern "C"
