package com.flitzsound.app

/** JNI bridge to the shared C++ codec core via its stable C ABI. */
object FlitzSoundNative {
    init {
        System.loadLibrary("flitzsound_jni")
    }

    external fun abiVersion(): Int

    /**
     * Returns [sampleRate, channels, bitsPerSample, channelMask,
     * totalSamples, frameSamples], or null if the data is not a valid
     * .fls header.
     */
    external fun probe(data: ByteArray): LongArray?

    /**
     * Decodes [start, start + count) samples to planar IntArray
     * (channel-major), or null on corruption. Frame CRCs are verified
     * in the core; corrupt input never yields samples.
     */
    external fun decodeRange(data: ByteArray, start: Long, count: Long): IntArray?

    /** Vorbis-style "NAME=value" tags, empty array if none/invalid. */
    external fun readTags(data: ByteArray): Array<String>

    /** Embedded picture (JPEG/PNG/WebP, core-validated), or null. */
    data class Picture(val bytes: ByteArray, val mimeType: String)

    fun readPicture(data: ByteArray): Picture? {
        val result = readPictureNative(data) ?: return null
        return Picture(result[0] as ByteArray, result[1] as String)
    }

    /** Returns [pictureBytes, mimeType], or null if none/invalid. */
    private external fun readPictureNative(data: ByteArray): Array<Any>?

    // Streaming decoder (bounded memory): create, feed input chunks,
    // receive planar IntArray for completed frames (possibly empty,
    // null on corruption), finish at EOF, destroy. Handle 0 = error.
    external fun decoderCreate(): Long
    external fun decoderDestroy(handle: Long)
    external fun decoderFeed(handle: Long, data: ByteArray, length: Int): IntArray?
    external fun decoderFinish(handle: Long): Boolean
}
