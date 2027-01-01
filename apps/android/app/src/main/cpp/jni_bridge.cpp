// JNI bridge over the stable C ABI (core/include/flitzsound/flitzsound_c.h).
// Kotlin side: com.flitzsound.app.FlitzSoundNative.
#include <jni.h>

#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

#include "flitzsound/flitzsound_c.h"

namespace {

jintArray make_int_array(JNIEnv* env, const int32_t* data, size_t count) {
    jintArray array = env->NewIntArray(static_cast<jsize>(count));
    if (array && count > 0)
        env->SetIntArrayRegion(array, 0, static_cast<jsize>(count),
                               reinterpret_cast<const jint*>(data));
    return array;
}

// File tags are standard UTF-8, not JNI Modified UTF-8. Decode strict
// Unicode scalar values into length-bearing UTF-16 for JNIEnv::NewString.
// Bound the conversion by the JNI signed size and reject invalid scalars.
bool utf8_to_utf16(const uint8_t* bytes, size_t length, std::vector<jchar>& out) {
    if (!bytes || length > static_cast<size_t>(std::numeric_limits<jsize>::max()))
        return false;
    out.clear();
    out.reserve(length);
    size_t i = 0;
    while (i < length) {
        uint32_t cp = bytes[i++];
        uint32_t minimum = 0;
        size_t extra = 0;
        if (cp < 0x80u) {
            // U+0000 is a real UTF-16 code unit, not a string terminator.
        } else if (cp >= 0xc2u && cp <= 0xdfu) {
            cp &= 0x1fu; minimum = 0x80u; extra = 1;
        } else if (cp >= 0xe0u && cp <= 0xefu) {
            cp &= 0x0fu; minimum = 0x800u; extra = 2;
        } else if (cp >= 0xf0u && cp <= 0xf4u) {
            cp &= 0x07u; minimum = 0x10000u; extra = 3;
        } else {
            return false;
        }
        if (extra > length - i) return false;
        for (size_t n = 0; n < extra; ++n) {
            const uint8_t next = bytes[i++];
            if ((next & 0xc0u) != 0x80u) return false;
            cp = (cp << 6) | (next & 0x3fu);
        }
        if (cp < minimum || cp > 0x10ffffu || (cp >= 0xd800u && cp <= 0xdfffu))
            return false;
        if (cp <= 0xffffu) {
            out.push_back(static_cast<jchar>(cp));
        } else {
            cp -= 0x10000u;
            out.push_back(static_cast<jchar>(0xd800u + (cp >> 10)));
            out.push_back(static_cast<jchar>(0xdc00u + (cp & 0x3ffu)));
        }
    }
    return true;
}

struct SizedTags {
    fs_sized_tag* tags = nullptr;
    size_t count = 0;
    ~SizedTags() { fs_free_sized_tags(tags, count); }
    SizedTags() = default;
    SizedTags(const SizedTags&) = delete;
    SizedTags& operator=(const SizedTags&) = delete;
};

} // namespace

extern "C" {

JNIEXPORT jint JNICALL Java_com_flitzsound_app_FlitzSoundNative_abiVersion(JNIEnv*, jobject) {
    return fs_abi_version();
}

// Returns long[6]: sampleRate, channels, bitsPerSample, channelMask,
// totalSamples, frameSamples; null on error.
JNIEXPORT jlongArray JNICALL Java_com_flitzsound_app_FlitzSoundNative_probe(
    JNIEnv* env, jobject, jbyteArray data) {
    if (!data) return nullptr;
    const jsize size = env->GetArrayLength(data);
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return nullptr;
    fs_stream_info info{};
    const fs_status status =
        fs_probe(reinterpret_cast<const uint8_t*>(bytes), static_cast<size_t>(size), &info);
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (status != FS_OK) return nullptr;
    const jlong values[6] = {info.sample_rate, info.channels, info.bits_per_sample,
                             info.channel_mask, static_cast<jlong>(info.total_samples),
                             info.frame_samples};
    jlongArray array = env->NewLongArray(6);
    if (array) env->SetLongArrayRegion(array, 0, 6, values);
    return array;
}

// Decodes [start, start+count) to planar int32 (channel-major), the
// exact layout Media3's decoder output will consume. Null on error.
JNIEXPORT jintArray JNICALL Java_com_flitzsound_app_FlitzSoundNative_decodeRange(
    JNIEnv* env, jobject, jbyteArray data, jlong start, jlong count) {
    if (!data || start < 0 || count < 0) return nullptr;
    const jsize size = env->GetArrayLength(data);
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return nullptr;
    fs_audio audio{};
    const fs_status status = fs_decode_range(
        reinterpret_cast<const uint8_t*>(bytes), static_cast<size_t>(size),
        static_cast<uint64_t>(start), static_cast<uint64_t>(count), &audio);
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (status != FS_OK) return nullptr;
    jintArray array = make_int_array(
        env, audio.planar,
        static_cast<size_t>(audio.channels) * static_cast<size_t>(audio.total_samples));
    fs_free_audio(&audio);
    return array;
}

JNIEXPORT jobjectArray JNICALL Java_com_flitzsound_app_FlitzSoundNative_readTags(
    JNIEnv* env, jobject, jbyteArray data) {
    jclass string_class = env->FindClass("java/lang/String");
    if (!string_class || env->ExceptionCheck()) return nullptr;
    jobjectArray empty = env->NewObjectArray(0, string_class, nullptr);
    if (!empty || env->ExceptionCheck()) return nullptr;
    if (!data) return empty;
    const jsize size = env->GetArrayLength(data);
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return env->ExceptionCheck() ? nullptr : empty;
    SizedTags owned;
    const fs_status status = fs_read_tags_sized(
        reinterpret_cast<const uint8_t*>(bytes), static_cast<size_t>(size),
        &owned.tags, &owned.count);
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (env->ExceptionCheck()) return nullptr;
    if (status != FS_OK || owned.count == 0) return empty;
    if (!owned.tags ||
        owned.count > static_cast<size_t>(std::numeric_limits<jsize>::max()))
        return empty;
    jobjectArray array =
        env->NewObjectArray(static_cast<jsize>(owned.count), string_class, nullptr);
    if (!array || env->ExceptionCheck()) return env->ExceptionCheck() ? nullptr : empty;
    try {
        std::vector<jchar> utf16;
        for (size_t i = 0; i < owned.count; ++i) {
            const fs_sized_tag& tag = owned.tags[i];
            if (!utf8_to_utf16(tag.bytes, tag.length, utf16)) return empty;
            // Each valid tag includes a nonempty name and '='.
            jstring value = env->NewString(utf16.data(), static_cast<jsize>(utf16.size()));
            if (!value || env->ExceptionCheck()) return env->ExceptionCheck() ? nullptr : empty;
            env->SetObjectArrayElement(array, static_cast<jsize>(i), value);
            env->DeleteLocalRef(value);
            if (env->ExceptionCheck()) return nullptr;
        }
    } catch (...) {
        // C++ allocation/conversion errors never cross the JNI boundary.
        // A pending VM exception is preserved, otherwise fail with no tags.
        return env->ExceptionCheck() ? nullptr : empty;
    }
    return array;
}

// Returns Object[2]: byte[] picture, String mimeType; null if the
// file has no picture or the block is malformed (core validates
// magic bytes, mime match and the 2 MiB cap).
JNIEXPORT jobjectArray JNICALL
Java_com_flitzsound_app_FlitzSoundNative_readPictureNative(JNIEnv* env, jobject,
                                                           jbyteArray data) {
    if (!data) return nullptr;
    const jsize size = env->GetArrayLength(data);
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return nullptr;
    uint8_t* picture = nullptr;
    size_t picture_size = 0;
    char* mime = nullptr;
    const fs_status status = fs_read_picture(
        reinterpret_cast<const uint8_t*>(bytes), static_cast<size_t>(size),
        &picture, &picture_size, &mime);
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (status != FS_OK || !picture) {
        fs_free(picture);
        fs_free(mime);
        return nullptr;
    }
    jbyteArray picture_array = env->NewByteArray(static_cast<jsize>(picture_size));
    if (picture_array && picture_size > 0)
        env->SetByteArrayRegion(picture_array, 0, static_cast<jsize>(picture_size),
                                reinterpret_cast<const jbyte*>(picture));
    jstring mime_string = env->NewStringUTF(mime);
    fs_free(picture);
    fs_free(mime);
    if (!picture_array || !mime_string) return nullptr;
    jclass object_class = env->FindClass("java/lang/Object");
    jobjectArray result = env->NewObjectArray(2, object_class, nullptr);
    if (!result) return nullptr;
    env->SetObjectArrayElement(result, 0, picture_array);
    env->SetObjectArrayElement(result, 1, mime_string);
    return result;
}

} // extern "C"

// Streaming decoder handle (fs_decoder) for bounded-memory playback:
// the extractor feeds ExtractorInput chunks and receives completed
// frames. Handle is the native pointer as jlong; 0 = failure.
JNIEXPORT jlong JNICALL Java_com_flitzsound_app_FlitzSoundNative_decoderCreate(
    JNIEnv*, jobject) {
    fs_decoder* decoder = nullptr;
    if (fs_decoder_create(&decoder) != FS_OK) return 0;
    return reinterpret_cast<jlong>(decoder);
}

JNIEXPORT void JNICALL Java_com_flitzsound_app_FlitzSoundNative_decoderDestroy(
    JNIEnv*, jobject, jlong handle) {
    fs_decoder_destroy(reinterpret_cast<fs_decoder*>(handle));
}

// Feeds data[0..length); returns planar int32 for frames completed by
// this chunk (possibly empty), or null on corruption. Frame CRCs are
// verified in the core as frames complete.
JNIEXPORT jintArray JNICALL Java_com_flitzsound_app_FlitzSoundNative_decoderFeed(
    JNIEnv* env, jobject, jlong handle, jbyteArray data, jint length) {
    auto* decoder = reinterpret_cast<fs_decoder*>(handle);
    if (!decoder || !data || length < 0 || length > env->GetArrayLength(data))
        return nullptr;
    jbyte* bytes = env->GetByteArrayElements(data, nullptr);
    if (!bytes) return nullptr;
    fs_audio audio{};
    const fs_status status = fs_decoder_feed(
        decoder, reinterpret_cast<const uint8_t*>(bytes),
        static_cast<size_t>(length), &audio);
    env->ReleaseByteArrayElements(data, bytes, JNI_ABORT);
    if (status != FS_OK) return nullptr;
    jintArray array = make_int_array(
        env, audio.planar,
        static_cast<size_t>(audio.channels) * static_cast<size_t>(audio.total_samples));
    fs_free_audio(&audio);
    return array;
}

// True when the stream ended cleanly (no truncation; PCM SHA-256
// verified by the core when decoding started at sample 0).
JNIEXPORT jboolean JNICALL Java_com_flitzsound_app_FlitzSoundNative_decoderFinish(
    JNIEnv*, jobject, jlong handle) {
    auto* decoder = reinterpret_cast<fs_decoder*>(handle);
    if (!decoder) return JNI_FALSE;
    return fs_decoder_finish(decoder) == FS_OK ? JNI_TRUE : JNI_FALSE;
}
