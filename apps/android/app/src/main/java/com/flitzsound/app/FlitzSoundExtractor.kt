package com.flitzsound.app

import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.common.Metadata
import androidx.media3.common.MimeTypes
import androidx.media3.common.util.ParsableByteArray
import androidx.media3.common.util.UnstableApi
import androidx.media3.extractor.Extractor
import androidx.media3.extractor.ExtractorInput
import androidx.media3.extractor.ExtractorOutput
import androidx.media3.extractor.PositionHolder
import androidx.media3.extractor.SeekMap
import androidx.media3.extractor.SeekPoint
import androidx.media3.extractor.TrackOutput
import androidx.media3.extractor.metadata.flac.PictureFrame
import androidx.media3.extractor.metadata.vorbis.VorbisComment
import java.io.EOFException

/**
 * Media3 extractor for .fls with bounded memory: only the header
 * (tags/picture/seek table, capped) is held; audio is decoded by
 * feeding ExtractorInput chunks to the core streaming decoder and
 * emitting PCM slices of completed frames. Seeking uses the header
 * seek table: the loader repositions to a frame's byte offset, a
 * fresh decoder is primed with the cached header, and samples
 * before the target inside that frame are discarded. Files without
 * a seek table seek by restarting at 0 and discarding (bounded
 * memory, linear time). Frame CRCs are verified by the core; the
 * whole-file PCM SHA-256 is verified at EOF when playback started
 * at sample 0 without seeking.
 *
 * Samples are emitted at the file's native depth (8/16/24/32-bit,
 * see NativePcm), never shifted up to PCM32: the declared format
 * must be the format an AudioTrack can be opened with unchanged,
 * or an exact bit-perfect USB mixer match is impossible by
 * construction and the default sink silently converts depth.
 */
@UnstableApi
class FlitzSoundExtractor : Extractor {
    private var output: ExtractorOutput? = null
    private var track: TrackOutput? = null

    private var headerBytes: ByteArray? = null
    private var sampleRate = 0
    private var channels = 0
    private var bitsPerSample = 0
    private var totalSamples = 0L
    // Seek table entries: sample offset / byte offset (from file
    // start) / frame length in samples.
    private var seekSamples = LongArray(0)
    private var seekBytes = LongArray(0)

    private var decoder = 0L
    private var hashValid = false // decoding continuously from sample 0
    private var nextSample = 0L // sample index of next decoded frame
    private var discard = 0L // samples to drop from upcoming audio
    private var inputEof = false
    private var expectedInputPos = -1L

    // One decoded chunk being emitted in slices.
    private var pending: IntArray? = null
    private var pendingSamples = 0
    private var pendingOffset = 0 // samples already emitted/discarded
    private var pendingStart = 0L // sample index of pending[0]

    private var seekPending = false
    private var seekTargetSample = 0L

    private val readBuffer = ByteArray(READ_CHUNK_BYTES)

    override fun sniff(input: ExtractorInput): Boolean {
        val header = ByteArray(8)
        val peeked = input.peekFully(header, 0, header.size, true)
        if (!peeked) return false
        // "FLSND\0\0\1"
        return header[0] == 'F'.code.toByte() && header[1] == 'L'.code.toByte() &&
            header[2] == 'S'.code.toByte() && header[3] == 'N'.code.toByte() &&
            header[4] == 'D'.code.toByte()
    }

    override fun init(output: ExtractorOutput) {
        this.output = output
        track = output.track(0, C.TRACK_TYPE_AUDIO)
    }

    override fun read(input: ExtractorInput, seekPosition: PositionHolder): Int {
        if (headerBytes == null) {
            if (input.position != 0L) {
                seekPosition.position = 0
                return Extractor.RESULT_SEEK
            }
            readHeader(input)
        }
        if (seekPending) {
            val frameIndex = frameIndexForSample(seekTargetSample)
            val desiredPos = if (frameIndex >= 0) seekBytes[frameIndex] else 0L
            if (input.position != desiredPos) {
                seekPosition.position = desiredPos
                return Extractor.RESULT_SEEK
            }
            startDecoding(
                frameSample = if (frameIndex >= 0) seekSamples[frameIndex] else 0L,
                discardSamples = seekTargetSample -
                    (if (frameIndex >= 0) seekSamples[frameIndex] else 0L),
                continuous = frameIndex < 0 && seekTargetSample == 0L,
            )
            expectedInputPos = input.position
            seekPending = false
        } else if (expectedInputPos >= 0 && input.position != expectedInputPos) {
            // Loader repositioned without seek() (e.g. retry): restart
            // at the frame starting at this byte offset, if known.
            val frameIndex = seekBytes.indexOf(input.position)
            if (input.position == 0L) {
                seekPosition.position = headerBytes!!.size.toLong()
                startDecoding(0L, 0L, continuous = true)
                expectedInputPos = seekPosition.position
                return Extractor.RESULT_SEEK
            }
            if (frameIndex < 0) {
                seekPosition.position = 0
                seekPending = true
                seekTargetSample = 0
                return Extractor.RESULT_SEEK
            }
            startDecoding(seekSamples[frameIndex], 0L, continuous = false)
            expectedInputPos = input.position
        }

        while (true) {
            val chunk = pending
            if (chunk != null && pendingOffset < pendingSamples) {
                emitSlice(chunk)
                return Extractor.RESULT_CONTINUE
            }
            pending = null
            if (inputEof) {
                if (hashValid && decoder != 0L) {
                    hashValid = false // finish exactly once
                    if (!FlitzSoundNative.decoderFinish(decoder)) {
                        throw EOFException("fls: truncated or corrupt stream")
                    }
                }
                return Extractor.RESULT_END_OF_INPUT
            }
            val read = input.read(readBuffer, 0, readBuffer.size)
            if (read == C.RESULT_END_OF_INPUT) {
                inputEof = true
                continue
            }
            expectedInputPos = input.position
            val planar = FlitzSoundNative.decoderFeed(decoder, readBuffer, read)
                ?: throw EOFException("fls: decode failed near sample $nextSample")
            if (planar.isNotEmpty()) {
                pending = planar
                pendingSamples = planar.size / channels
                pendingOffset = 0
                pendingStart = nextSample
                nextSample += pendingSamples
                if (discard > 0) {
                    val drop = minOf(discard, pendingSamples.toLong())
                    pendingOffset += drop.toInt()
                    discard -= drop
                }
            }
        }
    }

    override fun seek(position: Long, timeUs: Long) {
        seekTargetSample = if (sampleRate > 0) timeUs * sampleRate / 1_000_000 else 0
        if (seekTargetSample < 0) seekTargetSample = 0
        if (totalSamples > 0 && seekTargetSample > totalSamples) {
            seekTargetSample = totalSamples
        }
        seekPending = true
        pending = null
    }

    override fun release() {
        if (decoder != 0L) {
            FlitzSoundNative.decoderDestroy(decoder)
            decoder = 0
        }
        headerBytes = null
        pending = null
    }

    private fun readHeader(input: ExtractorInput) {
        val prefix = ByteArray(HEADER_PREFIX_BYTES)
        input.readFully(prefix, 0, prefix.size)
        val headerLen = u32le(prefix, 20)
        if (headerLen < HEADER_PREFIX_BYTES || headerLen > MAX_HEADER_BYTES) {
            throw EOFException("fls: invalid header length $headerLen")
        }
        val header = ByteArray(headerLen.toInt())
        prefix.copyInto(header)
        if (headerLen > HEADER_PREFIX_BYTES) {
            input.readFully(
                header, HEADER_PREFIX_BYTES, headerLen.toInt() - HEADER_PREFIX_BYTES,
            )
        }
        val probe = FlitzSoundNative.probe(header)
            ?: throw EOFException("fls: probe failed")
        sampleRate = probe[0].toInt()
        channels = probe[1].toInt()
        bitsPerSample = probe[2].toInt()
        totalSamples = probe[4]
        headerBytes = header
        parseSeekTable(header)
        output?.seekMap(object : SeekMap {
            override fun isSeekable(): Boolean = true
            override fun getDurationUs(): Long =
                if (sampleRate > 0 && totalSamples > 0) {
                    totalSamples * 1_000_000 / sampleRate
                } else {
                    C.TIME_UNSET
                }

            override fun getSeekPoints(timeUs: Long): SeekMap.SeekPoints {
                val target = if (sampleRate > 0) timeUs * sampleRate / 1_000_000 else 0
                val index = frameIndexForSample(target)
                if (index < 0) return SeekMap.SeekPoints(SeekPoint(0, 0))
                val frameTimeUs = seekSamples[index] * 1_000_000 / sampleRate
                return SeekMap.SeekPoints(SeekPoint(frameTimeUs, seekBytes[index]))
            }
        })
        sendFormat(header)
        startDecoding(0L, 0L, continuous = true)
        expectedInputPos = input.position
    }

    private fun sendFormat(header: ByteArray) {
        // Surface .fls tags as VorbisComment metadata entries; the
        // player maps TITLE/ARTIST/ALBUM onto MediaMetadata.
        val entries = mutableListOf<Metadata.Entry>()
        FlitzSoundNative.readTags(header).forEach { tag ->
            val eq = tag.indexOf('=')
            if (eq > 0) {
                entries += VorbisComment(tag.substring(0, eq), tag.substring(eq + 1))
            }
        }
        // Embedded artwork: PictureFrame.populateMediaMetadata sets
        // artworkData/artworkDataType, so the media session and
        // notification show the cover. Type 3 = front cover;
        // dimensions unknown (0), core already validated the image.
        FlitzSoundNative.readPicture(header)?.let { picture ->
            entries += PictureFrame(
                3, picture.mimeType, "", 0, 0, 0, 0, picture.bytes,
            )
        }
        val encoding = NativePcm.encodingForBits(bitsPerSample)
            ?: throw EOFException("fls: unsupported bit depth $bitsPerSample")
        val format = Format.Builder()
            .setSampleMimeType(MimeTypes.AUDIO_RAW)
            .setChannelCount(channels)
            .setSampleRate(sampleRate)
            .setPcmEncoding(encoding)
            .setMetadata(if (entries.isEmpty()) null else Metadata(entries))
        // Android channel mask for mono/stereo; multichannel masks
        // are not translated from the WAVE mask in the header, so
        // they stay unset rather than guessed.
        NativePcm.channelMask(channels).takeIf { it != 0 }
            ?.let { format.setChannelMask(it) }
        track?.format(format.build())
        output?.endTracks()
    }

    /** Fresh decoder primed with the cached header. */
    private fun startDecoding(frameSample: Long, discardSamples: Long, continuous: Boolean) {
        if (decoder != 0L) FlitzSoundNative.decoderDestroy(decoder)
        decoder = FlitzSoundNative.decoderCreate()
        if (decoder == 0L) throw EOFException("fls: decoder create failed")
        val header = headerBytes!!
        val planar = FlitzSoundNative.decoderFeed(decoder, header, header.size)
            ?: throw EOFException("fls: header rejected by decoder")
        if (planar.isNotEmpty()) throw EOFException("fls: header produced audio")
        nextSample = frameSample
        discard = discardSamples
        hashValid = continuous
        inputEof = false
        pending = null
    }

    private fun emitSlice(planar: IntArray) {
        val count = minOf(EMIT_SAMPLES, pendingSamples - pendingOffset)
        val bytes = try {
            NativePcm.packPlanar(planar, channels, pendingOffset, count, bitsPerSample)
        } catch (e: IllegalArgumentException) {
            // Core guarantees native-depth range; a violation means
            // corruption, so fail closed instead of wrapping samples.
            throw EOFException("fls: sample out of range: ${e.message}")
        }
        track?.sampleData(ParsableByteArray(bytes), bytes.size)
        val sampleIndex = pendingStart + pendingOffset
        val timeUs = if (sampleRate > 0) sampleIndex * 1_000_000 / sampleRate else 0
        track?.sampleMetadata(timeUs, C.BUFFER_FLAG_KEY_FRAME, bytes.size, 0, null)
        pendingOffset += count
    }

    /** Index of the frame containing [sample], or -1 without a table. */
    private fun frameIndexForSample(sample: Long): Int {
        if (seekSamples.isEmpty()) return -1
        var lo = 0
        var hi = seekSamples.size - 1
        var result = 0
        while (lo <= hi) {
            val mid = (lo + hi) / 2
            if (seekSamples[mid] <= sample) {
                result = mid
                lo = mid + 1
            } else {
                hi = mid - 1
            }
        }
        return result
    }

    /** Parses the seek-table TLV block (type 3) from the header. */
    private fun parseSeekTable(header: ByteArray) {
        var pos = HEADER_PREFIX_BYTES
        while (pos + 8 <= header.size) {
            val type = u32le(header, pos)
            val length = u32le(header, pos + 4)
            pos += 8
            if (length < 0 || pos + length > header.size) return
            if (type == BLOCK_SEEK_TABLE && length >= 4) {
                val count = u32le(header, pos)
                if (count >= 0 && length == 4 + count * 20) {
                    val samples = LongArray(count.toInt())
                    val bytes = LongArray(count.toInt())
                    var p = pos + 4
                    for (i in 0 until count.toInt()) {
                        samples[i] = u64le(header, p)
                        bytes[i] = header.size + u64le(header, p + 8)
                        p += 20
                    }
                    seekSamples = samples
                    seekBytes = bytes
                }
                return
            }
            pos += length.toInt()
        }
    }

    private fun u32le(data: ByteArray, offset: Int): Long =
        (data[offset].toLong() and 0xFF) or
            ((data[offset + 1].toLong() and 0xFF) shl 8) or
            ((data[offset + 2].toLong() and 0xFF) shl 16) or
            ((data[offset + 3].toLong() and 0xFF) shl 24)

    private fun u64le(data: ByteArray, offset: Int): Long =
        u32le(data, offset) or (u32le(data, offset + 4) shl 32)

    companion object {
        private const val HEADER_PREFIX_BYTES = 24
        // Header holds tags + picture (<= 2 MiB) + seek table; 16 MiB
        // is generous for very long files while staying bounded.
        private const val MAX_HEADER_BYTES = 16L * 1024 * 1024
        private const val READ_CHUNK_BYTES = 32 * 1024
        private const val EMIT_SAMPLES = 16384
        private const val BLOCK_SEEK_TABLE = 3L
    }
}
