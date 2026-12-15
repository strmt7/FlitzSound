package com.flitzsound.app

import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.common.Metadata
import androidx.media3.common.MimeTypes
import androidx.media3.common.util.UnstableApi
import androidx.media3.extractor.Extractor
import androidx.media3.extractor.ExtractorInput
import androidx.media3.extractor.ExtractorOutput
import androidx.media3.extractor.PositionHolder
import androidx.media3.common.util.ParsableByteArray
import androidx.media3.extractor.SeekMap
import androidx.media3.extractor.SeekPoint
import androidx.media3.extractor.TrackOutput
import androidx.media3.extractor.metadata.flac.PictureFrame
import androidx.media3.extractor.metadata.vorbis.VorbisComment
import java.io.EOFException
import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * Media3 extractor for .fls: sniffs the magic, probes via the
 * native core, then emits decoded PCM in frame-sized samples using
 * sample-accurate decodeRange (seek = set the sample cursor).
 * Whole-file bytes are held in memory for now; streaming feed via
 * the C ABI decoder replaces this for large files.
 */
@UnstableApi
class FlitzSoundExtractor : Extractor {
    private var output: ExtractorOutput? = null
    private var track: TrackOutput? = null
    private var fileBytes: ByteArray? = null
    private var sampleRate = 0
    private var channels = 0
    private var bitsPerSample = 0
    private var totalSamples = 0L
    private var cursor = 0L
    private var formatSent = false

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
        if (fileBytes == null) {
            val length = input.length
            if (length == C.LENGTH_UNSET.toLong() || length > Int.MAX_VALUE) {
                throw EOFException("flsound: unknown or oversized input")
            }
            val bytes = ByteArray(length.toInt())
            input.readFully(bytes, 0, bytes.size)
            val probe = FlitzSoundNative.probe(bytes)
                ?: throw EOFException("flsound: probe failed")
            sampleRate = probe[0].toInt()
            channels = probe[1].toInt()
            bitsPerSample = probe[2].toInt()
            totalSamples = probe[4]
            fileBytes = bytes
            output?.seekMap(object : SeekMap {
                override fun isSeekable(): Boolean = true
                override fun getDurationUs(): Long =
                    if (sampleRate > 0) totalSamples * 1_000_000 / sampleRate else 0
                override fun getSeekPoints(timeUs: Long): SeekMap.SeekPoints =
                    SeekMap.SeekPoints(SeekPoint(0, 0))
            })
        }
        if (!formatSent) {
            // Surface .fls tags as VorbisComment metadata entries;
            // the player maps TITLE/ARTIST/ALBUM onto MediaMetadata.
            val entries = mutableListOf<Metadata.Entry>()
            FlitzSoundNative.readTags(fileBytes!!).forEach { tag ->
                val eq = tag.indexOf('=')
                if (eq > 0) {
                    entries += VorbisComment(tag.substring(0, eq), tag.substring(eq + 1))
                }
            }
            // Embedded artwork: PictureFrame.populateMediaMetadata sets
            // artworkData/artworkDataType, so the media session and
            // notification show the cover. Type 3 = front cover;
            // dimensions unknown (0), core already validated the image.
            FlitzSoundNative.readPicture(fileBytes!!)?.let { picture ->
                entries += PictureFrame(
                    3, picture.mimeType, "", 0, 0, 0, 0, picture.bytes,
                )
            }
            track?.format(
                Format.Builder()
                    .setSampleMimeType(MimeTypes.AUDIO_RAW)
                    .setChannelCount(channels)
                    .setSampleRate(sampleRate)
                    .setPcmEncoding(C.ENCODING_PCM_32BIT)
                    .setMetadata(if (entries.isEmpty()) null else Metadata(entries))
                    .build()
            )
            output?.endTracks()
            formatSent = true
        }
        if (cursor >= totalSamples) return Extractor.RESULT_END_OF_INPUT
        val chunk = minOf(CHUNK_SAMPLES, totalSamples - cursor)
        val planar = FlitzSoundNative.decodeRange(fileBytes!!, cursor, chunk)
            ?: throw EOFException("flsound: decode failed at $cursor")
        val buffer = ByteBuffer.allocate((chunk * channels * 4).toInt())
            .order(ByteOrder.LITTLE_ENDIAN)
        for (n in 0 until chunk.toInt()) {
            for (ch in 0 until channels) {
                // Native samples are signed at native depth; scale to
                // full-range int32 for the PCM renderer.
                val shift = 32 - bitsPerSample
                buffer.putInt(planar[ch * chunk.toInt() + n] shl shift)
            }
        }
        buffer.flip()
        track?.sampleData(ParsableByteArray(buffer.array()), buffer.remaining())
        val timeUs = if (sampleRate > 0) cursor * 1_000_000 / sampleRate else 0
        track?.sampleMetadata(timeUs, C.BUFFER_FLAG_KEY_FRAME, buffer.capacity(), 0, null)
        cursor += chunk
        return Extractor.RESULT_CONTINUE
    }

    override fun seek(position: Long, timeUs: Long) {
        cursor = if (sampleRate > 0) timeUs * sampleRate / 1_000_000 else 0
        if (cursor < 0) cursor = 0
        if (cursor > totalSamples) cursor = totalSamples
    }

    override fun release() {
        fileBytes = null
    }

    companion object {
        private const val CHUNK_SAMPLES = 16384L
    }
}
