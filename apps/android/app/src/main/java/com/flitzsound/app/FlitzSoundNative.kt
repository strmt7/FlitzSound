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
     * .flsound header.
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
}
