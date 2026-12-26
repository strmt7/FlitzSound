using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace FlitzSound.App;

/// <summary>
/// Pure format-candidate logic for WASAPI exclusive mode, extracted
/// from <see cref="WasapiExclusiveProbe"/> (wave161/170 step 1) so
/// the probe and the future exclusive renderer negotiate from one
/// candidate list instead of two copies that can drift. No COM, no
/// I/O, no device access: building the list never seizes an
/// endpoint, and a candidate being listed says nothing about
/// whether a device accepts it.
///
/// Candidate order is normative and unchanged from the probe:
/// exact native representation first, then lossless container
/// variants (valid bits preserved, zero-padded), then plain
/// WAVE_FORMAT_PCM for mono/stereo. Only the first candidate is
/// the exact format; container and plain-PCM variants are
/// sample-unaltered but are never the exact representation, so
/// claim wording must key on <see cref="Candidate.IsExact"/> (and,
/// for the exact candidate, on the channel mask actually used --
/// see <see cref="DefaultChannelMask"/>), never on acceptance
/// alone.
/// </summary>
internal static class WasapiFormatCandidates
{
    internal const ushort WaveFormatPcm = 0x0001;
    internal const ushort WaveFormatExtensibleTag = 0xFFFE;

    // KSDATAFORMAT_SUBTYPE_PCM
    private static readonly Guid SubtypePcm =
        new("00000001-0000-0010-8000-00AA00389B71");

    /// <summary>
    /// WAVEFORMATEXTENSIBLE layout (mmreg.h): 18-byte
    /// WAVEFORMATEX + 22-byte extension = 40 bytes, Pack = 1 so no
    /// padding is inserted between the fields. The plain-PCM
    /// candidate reuses the same struct with Size = 0, exactly as
    /// the probe always has; IsFormatSupported reads only the
    /// WAVEFORMATEX part for that tag.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    internal struct WaveFormatExtensible
    {
        public ushort FormatTag;
        public ushort Channels;
        public uint SamplesPerSec;
        public uint AvgBytesPerSec;
        public ushort BlockAlign;
        public ushort BitsPerSample;
        public ushort Size; // cbSize: 22 for extensible, 0 for plain PCM
        public ushort ValidBitsPerSample;
        public uint ChannelMask;
        public Guid SubFormat;
    }

    /// <param name="Variant">
    /// Human-readable representation name, e.g. "exact 24-bit" vs
    /// "24-in-32-bit container", for UI/reporting. Wording only;
    /// never parse it back into a claim.
    /// </param>
    /// <param name="IsExact">
    /// True only for the track's native representation (extensible
    /// tag, container bits == valid bits == source bits). Even
    /// then, exactness of the channel mask depends on whether
    /// <see cref="DefaultChannelMask"/> substituted a default for
    /// the track mask; callers making an exact-format claim must
    /// compare the negotiated mask against the source mask.
    /// </param>
    internal readonly record struct Candidate(
        WaveFormatExtensible Format, string Variant, bool IsExact);

    /// <summary>
    /// Build the ordered candidate list for one PCM format.
    /// Returns an empty list for a format no renderer could
    /// initialize (zero rate, zero or &gt;32 channels, unsupported
    /// depth); the probe keeps its own user-facing validation
    /// message, this guard only keeps the pure function total.
    /// </summary>
    internal static IReadOnlyList<Candidate> Build(
        uint sampleRate, ushort channels, ushort bitsPerSample,
        uint channelMask)
    {
        if (sampleRate == 0 || channels == 0 || channels > 32 ||
            bitsPerSample is not (8 or 16 or 24 or 32))
        {
            return Array.Empty<Candidate>();
        }

        uint mask = DefaultChannelMask(channels, channelMask);
        var attempts = new List<Candidate>();

        void Add(ushort containerBits, bool extensible, string variant,
                 bool isExact)
        {
            WaveFormatExtensible format = MakeFormat(
                sampleRate, channels, containerBits, bitsPerSample,
                mask, extensible);
            foreach (Candidate existing in attempts)
            {
                if (existing.Format.FormatTag == format.FormatTag &&
                    existing.Format.BitsPerSample == format.BitsPerSample &&
                    existing.Format.ValidBitsPerSample ==
                        format.ValidBitsPerSample)
                    return; // duplicate representation
            }
            attempts.Add(new Candidate(format, variant, isExact));
        }

        Add(bitsPerSample, extensible: true,
            $"exact {bitsPerSample}-bit", isExact: true);
        if (bitsPerSample < 32)
            Add(32, extensible: true,
                $"{bitsPerSample}-in-32-bit container", isExact: false);
        if (bitsPerSample == 8)
            Add(16, extensible: true, "8-in-16-bit container",
                isExact: false);
        if (channels <= 2)
            Add(bitsPerSample, extensible: false,
                $"{bitsPerSample}-bit plain PCM", isExact: false);
        return attempts;
    }

    /// <summary>
    /// The mask actually probed/initialized for a track mask: the
    /// track mask itself when its speaker count matches the
    /// channel count, otherwise a substituted default. A
    /// substituted mask is not the source mask, so an
    /// exact-format claim must not be made when the returned mask
    /// differs from a nonzero track mask.
    /// </summary>
    internal static uint DefaultChannelMask(ushort channels, uint trackMask)
    {
        // A mask whose speaker count disagrees with the channel
        // count is malformed for WAVEFORMATEXTENSIBLE; fall back to
        // the default mask instead of probing a format no renderer
        // could ever initialize.
        if (trackMask != 0 && PopCount(trackMask) == channels)
            return trackMask;
        return channels switch
        {
            1 => 0x4, // SPEAKER_FRONT_CENTER
            2 => 0x3, // SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT
            _ => channels >= 32 ? 0xFFFFFFFFu : (1u << channels) - 1,
        };
    }

    /// <summary>
    /// Wording for an accepted candidate. The exact candidate is
    /// only the track's exact format when the mask actually used
    /// is the track mask; when <see cref="DefaultChannelMask"/>
    /// substituted a default (track mask unknown, or its speaker
    /// count disagrees with the channel count) the word "exact"
    /// must not appear, and the substitution is stated instead.
    /// Non-exact variants keep their name and gain the same note,
    /// so no accepted variant silently implies the track mask was
    /// probed when it was not. Pure wording: candidate order,
    /// formats and negotiation are unchanged.
    /// </summary>
    internal static string DescribeAcceptedVariant(
        Candidate candidate, ushort bitsPerSample, uint trackMask)
    {
        if (candidate.Format.ChannelMask == trackMask)
            return candidate.Variant;
        string maskNote = trackMask == 0
            ? "default channel mask; track mask unknown"
            : "default channel mask; track mask mismatched";
        return candidate.IsExact
            ? $"{bitsPerSample}-bit ({maskNote})"
            : $"{candidate.Variant} ({maskNote})";
    }

    /// <summary>
    /// REFERENCE_TIME (100 ns units) device period to milliseconds;
    /// null for a non-positive period, which no renderer may size
    /// a buffer from. Aligned-buffer sizing
    /// (AUDCLNT_E_BUFFER_SIZE_NOT_ALIGNED retry) deliberately does
    /// not live here yet: it needs the frame count an actual
    /// Initialize/GetBufferSize round-trip returns, so it belongs
    /// with the renderer (step 4), not in this pure extraction.
    /// </summary>
    internal static double? PeriodMs(long referenceTime) =>
        referenceTime > 0 ? referenceTime / 10000.0 : null;

    private static WaveFormatExtensible MakeFormat(
        uint sampleRate, ushort channels, ushort containerBits,
        ushort validBits, uint channelMask, bool extensible)
    {
        ushort blockAlign = (ushort)(channels * (containerBits / 8));
        return new WaveFormatExtensible
        {
            FormatTag = extensible ? WaveFormatExtensibleTag : WaveFormatPcm,
            Channels = channels,
            SamplesPerSec = sampleRate,
            AvgBytesPerSec = sampleRate * blockAlign,
            BlockAlign = blockAlign,
            BitsPerSample = containerBits,
            Size = extensible ? (ushort)22 : (ushort)0,
            ValidBitsPerSample = validBits,
            ChannelMask = channelMask,
            SubFormat = SubtypePcm,
        };
    }

    private static int PopCount(uint value)
    {
        int count = 0;
        while (value != 0)
        {
            count += (int)(value & 1);
            value >>= 1;
        }
        return count;
    }
}
