using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace FlitzSound.App.Tests;

/// <summary>
/// WasapiFormatCandidates pure-logic tests (wave171 §4.3,
/// candidate-only split of patch 06): candidate order/dedup/
/// mask, IsExact only on the native representation,
/// accepted-variant wording vs the track channel mask
/// (patch 07), invalid-input totality, period conversion,
/// and the 40-byte WAVEFORMATEXTENSIBLE layout. Listing a
/// candidate says nothing about device acceptance; that is
/// checklist B1/B4 on named endpoints.
/// </summary>
internal static class CandidateTests
{
    private static IReadOnlyList<WasapiFormatCandidates.Candidate>
        Build(uint rate, ushort channels, ushort bits, uint mask = 0) =>
        WasapiFormatCandidates.Build(rate, channels, bits, mask);

    public static void Register(
        List<(string Name, Action Run)> tests)
    {
        tests.Add(("candidates/24-96-stereo-order",
                   Order24Stereo));
        tests.Add(("candidates/8-bit-mono-order", Order8Mono));
        tests.Add(("candidates/32-bit-and-multichannel",
                   Order32AndMultichannel));
        tests.Add(("candidates/dedup-16-bit", Dedup16));
        tests.Add(("candidates/invalid-inputs-empty",
                   InvalidInputs));
        tests.Add(("candidates/channel-mask-defaulting",
                   ChannelMask));
        tests.Add(("candidates/period-ms", PeriodMs));
        tests.Add(("candidates/struct-layout-40-bytes",
                   StructLayout));
        tests.Add(("candidates/format-field-arithmetic",
                   FieldArithmetic));
        tests.Add(("candidates/describe-mask-equal",
                   DescribeMaskEqual));
        tests.Add(("candidates/describe-mask-substituted",
                   DescribeMaskSubstituted));
    }

    private static void CheckVariants(
        IReadOnlyList<WasapiFormatCandidates.Candidate> candidates,
        string[] expectedVariants, string what)
    {
        Check.Equal(expectedVariants.Length, candidates.Count,
                    $"{what}: candidate count");
        for (int i = 0; i < expectedVariants.Length; i++)
        {
            Check.Equal(expectedVariants[i], candidates[i].Variant,
                        $"{what}: variant[{i}]");
            // Exactness is metadata, not string parsing: only
            // the first (native) candidate may be exact.
            Check.Equal(i == 0, candidates[i].IsExact,
                        $"{what}: IsExact[{i}]");
        }
    }

    private static void Order24Stereo()
    {
        var c = Build(96000, 2, 24);
        CheckVariants(c, new[]
        {
            "exact 24-bit",
            "24-in-32-bit container",
            "24-bit plain PCM",
        }, "24/96 stereo");
        Check.Equal(WasapiFormatCandidates.WaveFormatExtensibleTag,
                    c[0].Format.FormatTag, "exact is extensible");
        Check.Equal(WasapiFormatCandidates.WaveFormatPcm,
                    c[2].Format.FormatTag, "plain is PCM tag");
        Check.Equal((ushort)24, c[1].Format.ValidBitsPerSample,
                    "container preserves valid bits");
        Check.Equal((ushort)32, c[1].Format.BitsPerSample,
                    "container bits");
    }

    private static void Order8Mono()
    {
        var c = Build(44100, 1, 8);
        CheckVariants(c, new[]
        {
            "exact 8-bit",
            "8-in-32-bit container",
            "8-in-16-bit container",
            "8-bit plain PCM",
        }, "8-bit mono");
        Check.Equal(0x4u, c[0].Format.ChannelMask,
                    "mono default mask is front center");
    }

    private static void Order32AndMultichannel()
    {
        CheckVariants(Build(48000, 2, 32), new[]
        {
            "exact 32-bit",
            "32-bit plain PCM",
        }, "32-bit stereo (no container above 32)");

        // Multichannel: no plain-PCM candidate (mono/stereo
        // only), container still offered.
        CheckVariants(Build(48000, 6, 16), new[]
        {
            "exact 16-bit",
            "16-in-32-bit container",
        }, "16-bit 6-channel");
    }

    private static void Dedup16()
    {
        // 16-bit stereo would naively add exact-extensible,
        // 16-in-32, and plain; no duplicate (tag, container,
        // valid) triple may survive.
        var c = Build(44100, 2, 16);
        CheckVariants(c, new[]
        {
            "exact 16-bit",
            "16-in-32-bit container",
            "16-bit plain PCM",
        }, "16-bit stereo");
        var seen = new HashSet<(ushort, ushort, ushort)>();
        foreach (var candidate in c)
        {
            var key = (candidate.Format.FormatTag,
                       candidate.Format.BitsPerSample,
                       candidate.Format.ValidBitsPerSample);
            Check.True(seen.Add(key),
                       $"no duplicate representation {key}");
        }
    }

    private static void InvalidInputs()
    {
        Check.Equal(0, Build(0, 2, 16).Count, "zero rate");
        Check.Equal(0, Build(44100, 0, 16).Count, "zero channels");
        Check.Equal(0, Build(44100, 33, 16).Count,
                    "channels above 32");
        Check.Equal(0, Build(44100, 2, 12).Count,
                    "unsupported depth 12");
        Check.Equal(0, Build(44100, 2, 64).Count,
                    "unsupported depth 64");
    }

    private static void ChannelMask()
    {
        // Matching track mask is kept verbatim.
        Check.Equal(0x3u,
            WasapiFormatCandidates.DefaultChannelMask(2, 0x3),
            "stereo mask kept");
        Check.Equal(0x3Fu,
            WasapiFormatCandidates.DefaultChannelMask(6, 0x3F),
            "6-channel mask kept");
        // Speaker-count mismatch: substituted default, which
        // callers must not describe as the source mask.
        Check.Equal(0x3u,
            WasapiFormatCandidates.DefaultChannelMask(2, 0x1),
            "mismatched stereo mask substituted");
        Check.Equal(0x3Fu,
            WasapiFormatCandidates.DefaultChannelMask(6, 0x33),
            "mismatched 6-channel mask substituted");
        // No track mask: defaults by channel count.
        Check.Equal(0x4u,
            WasapiFormatCandidates.DefaultChannelMask(1, 0),
            "mono default");
        Check.Equal(0x3u,
            WasapiFormatCandidates.DefaultChannelMask(2, 0),
            "stereo default");
        Check.Equal(0xFFFFFFFFu,
            WasapiFormatCandidates.DefaultChannelMask(32, 0),
            "32-channel default is all bits");
    }

    private static void PeriodMs()
    {
        Check.Equal<double?>(10.0,
            WasapiFormatCandidates.PeriodMs(100000),
            "100000 x 100ns = 10ms");
        Check.Equal<double?>(0.0001,
            WasapiFormatCandidates.PeriodMs(1),
            "single 100ns unit");
        Check.Equal<double?>(null,
            WasapiFormatCandidates.PeriodMs(0),
            "zero period has no buffer size");
        Check.Equal<double?>(null,
            WasapiFormatCandidates.PeriodMs(-100000),
            "negative period has no buffer size");
    }

    private static void StructLayout()
    {
        // 18-byte WAVEFORMATEX + 22-byte extension, Pack=1.
        Check.Equal(40,
            Marshal.SizeOf<
                WasapiFormatCandidates.WaveFormatExtensible>(),
            "WAVEFORMATEXTENSIBLE is 40 bytes");
    }

    private static void FieldArithmetic()
    {
        var exact = Build(96000, 2, 24)[0].Format;
        Check.Equal((ushort)6, exact.BlockAlign,
                    "24-bit stereo block align");
        Check.Equal(96000u * 6, exact.AvgBytesPerSec,
                    "avg bytes per sec");
        Check.Equal((ushort)22, exact.Size,
                    "extensible cbSize");
        Check.Equal(new Guid("00000001-0000-0010-8000-00AA00389B71"),
                    exact.SubFormat, "PCM subtype GUID");

        var plain = Build(96000, 2, 24)[2].Format;
        Check.Equal((ushort)0, plain.Size, "plain PCM cbSize 0");

        var container = Build(96000, 2, 24)[1].Format;
        Check.Equal((ushort)8, container.BlockAlign,
                    "32-bit container block align");
        Check.Equal(96000u * 8, container.AvgBytesPerSec,
                    "container avg bytes per sec");
    }

    private static string Describe(
        IReadOnlyList<WasapiFormatCandidates.Candidate> candidates,
        int index, ushort bits, uint trackMask) =>
        WasapiFormatCandidates.DescribeAcceptedVariant(
            candidates[index], bits, trackMask);

    private static void DescribeMaskEqual()
    {
        // Track mask kept verbatim (popcount matches): wording
        // is the variant name unchanged, "exact" included.
        var c = Build(96000, 2, 24, 0x3);
        Check.Equal("exact 24-bit", Describe(c, 0, 24, 0x3),
                    "exact wording when mask is the track mask");
        Check.Equal("24-in-32-bit container",
                    Describe(c, 1, 24, 0x3),
                    "container wording when mask matches");
        Check.Equal("24-bit plain PCM", Describe(c, 2, 24, 0x3),
                    "plain wording when mask matches");
    }

    private static void DescribeMaskSubstituted()
    {
        // Unknown track mask: a default was probed, so no
        // variant may be called "exact" and the substitution
        // must be stated (patch 07 honest-claim rule).
        var unknown = Build(96000, 2, 24, 0);
        string exactUnknown = Describe(unknown, 0, 24, 0);
        Check.Equal(
            "24-bit (default channel mask; track mask unknown)",
            exactUnknown, "exact candidate, unknown track mask");
        Check.True(!exactUnknown.Contains("exact"),
                   "substituted mask drops the word exact");
        Check.Equal(
            "24-in-32-bit container " +
            "(default channel mask; track mask unknown)",
            Describe(unknown, 1, 24, 0),
            "container, unknown track mask");
        Check.Equal(
            "24-bit plain PCM " +
            "(default channel mask; track mask unknown)",
            Describe(unknown, 2, 24, 0),
            "plain PCM, unknown track mask");

        // Mismatched track mask (1 speaker for 2 channels):
        // same rule, reported as mismatched, not unknown.
        var mismatched = Build(96000, 2, 24, 0x1);
        string exactMismatched = Describe(mismatched, 0, 24, 0x1);
        Check.Equal(
            "24-bit (default channel mask; " +
            "track mask mismatched)",
            exactMismatched, "exact candidate, mismatched mask");
        Check.True(!exactMismatched.Contains("exact"),
                   "mismatched mask drops the word exact");
    }
}
