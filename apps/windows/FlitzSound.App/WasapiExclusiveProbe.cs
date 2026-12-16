using System;
using System.Runtime.InteropServices;

namespace FlitzSound.App;

/// <summary>
/// WASAPI exclusive-mode capability probe.
///
/// Research conclusion (Microsoft Learn, checked 2026-12-16):
/// neither MediaPlayer nor AudioGraph exposes an exclusive-mode
/// switch; MediaPlayer.AudioCategory/AudioDeviceType only describe
/// the stream for shared-mode routing/policy. True exclusive output
/// requires owning the render pipeline: activate IAudioClient on an
/// endpoint (MMDeviceEnumerator in this full-trust packaged app, or
/// ActivateAudioInterfaceAsync for a sandboxed UWP process), call
/// IAudioClient::Initialize with AUDCLNT_SHAREMODE_EXCLUSIVE, and
/// feed IAudioRenderClient buffers from our own decoder thread.
/// That pipeline must also handle exact-format negotiation (the
/// device either accepts the format or Initialize fails),
/// AUDCLNT_E_DEVICE_IN_USE / AUDCLNT_E_EXCLUSIVE_MODE_NOT_ALLOWED,
/// device invalidation, MMCSS thread priority, and relinquishing
/// the endpoint when not actively playing, with shared-mode
/// fallback. It cannot be attached to the MediaPlayer pipeline.
///
/// This probe therefore does the honest, conservative part: it asks
/// the default render endpoint, via
/// IAudioClient::IsFormatSupported(AUDCLNT_SHAREMODE_EXCLUSIVE),
/// whether it would accept the current track's exact PCM format
/// (plus the usual 24-in-32 container variant). It never calls
/// Initialize, so it never seizes the device or silences other
/// apps. Playback remains shared-mode until the exclusive render
/// pipeline lands; the UI says so plainly.
/// </summary>
internal static class WasapiExclusiveProbe
{
    internal readonly record struct Result(bool Supported, string Message);

    private const int ShareModeExclusive = 1; // AUDCLNT_SHAREMODE_EXCLUSIVE
    private const int DataFlowRender = 0;     // EDataFlow.eRender
    private const int RoleMultimedia = 1;     // ERole.eMultimedia
    private const uint ClsCtxAll = 0x17;      // CLSCTX_ALL
    private const ushort WaveFormatPcm = 0x0001;
    private const ushort WaveFormatExtensibleTag = 0xFFFE;
    private const int AudclntUnsupportedFormat = unchecked((int)0x88890008);

    private static readonly Guid ClsidMmDeviceEnumerator =
        new("BCDE0395-E52F-467C-8E3D-C4579291692E");
    private static readonly Guid IidMmDeviceEnumerator =
        new("A95664D2-9614-4F35-A746-DE8DB63617E6");
    private static readonly Guid IidAudioClient =
        new("1CB9AD4C-DBFA-4C32-B178-C2F568A703B2");
    // KSDATAFORMAT_SUBTYPE_PCM
    private static readonly Guid SubtypePcm =
        new("00000001-0000-0010-8000-00AA00389B71");

    [DllImport("ole32.dll", PreserveSig = true)]
    private static extern int CoCreateInstance(
        ref Guid clsid, IntPtr outer, uint clsContext,
        ref Guid iid, out IMMDeviceEnumerator enumerator);

    [ComImport]
    [Guid("A95664D2-9614-4F35-A746-DE8DB63617E6")]
    [InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IMMDeviceEnumerator
    {
        [PreserveSig]
        int EnumAudioEndpoints(int dataFlow, uint stateMask, out IntPtr devices);

        [PreserveSig]
        int GetDefaultAudioEndpoint(int dataFlow, int role, out IMMDevice device);
    }

    [ComImport]
    [Guid("D666063F-1587-4E43-81F1-B948E807363F")]
    [InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IMMDevice
    {
        [PreserveSig]
        int Activate(ref Guid iid, uint clsContext, IntPtr activationParams,
                     out IAudioClient audioClient);
    }

    [ComImport]
    [Guid("1CB9AD4C-DBFA-4C32-B178-C2F568A703B2")]
    [InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IAudioClient
    {
        // Vtable order is normative (audioclient.h); unused slots are
        // declared with faithful signatures so IsFormatSupported
        // lands on the correct slot. None of them are called here.
        [PreserveSig]
        int Initialize(int shareMode, uint streamFlags,
                       long bufferDuration, long periodicity,
                       ref WaveFormatExtensible format, IntPtr sessionGuid);

        [PreserveSig]
        int GetBufferSize(out uint bufferFrames);

        [PreserveSig]
        int GetStreamLatency(out long latency);

        [PreserveSig]
        int GetCurrentPadding(out uint paddingFrames);

        [PreserveSig]
        int IsFormatSupported(int shareMode,
                              ref WaveFormatExtensible format,
                              IntPtr closestMatch);
    }

    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    private struct WaveFormatExtensible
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

    private static uint DefaultChannelMask(ushort channels, uint trackMask)
    {
        if (trackMask != 0) return trackMask;
        return channels switch
        {
            1 => 0x4, // SPEAKER_FRONT_CENTER
            2 => 0x3, // SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT
            _ => channels >= 32 ? 0xFFFFFFFFu : (1u << channels) - 1,
        };
    }

    /// <summary>
    /// Asks the default multimedia render endpoint whether it
    /// accepts the given PCM format in exclusive mode. Never
    /// initializes a stream, so the device is never seized.
    /// </summary>
    internal static Result Probe(
        uint sampleRate, ushort channels, ushort bitsPerSample,
        uint channelMask)
    {
        IMMDeviceEnumerator? enumerator = null;
        IMMDevice? device = null;
        IAudioClient? client = null;
        try
        {
            Guid clsid = ClsidMmDeviceEnumerator;
            Guid iid = IidMmDeviceEnumerator;
            int hr = CoCreateInstance(
                ref clsid, IntPtr.Zero, ClsCtxAll, ref iid, out enumerator);
            if (hr < 0 || enumerator == null)
                return new Result(false,
                    $"exclusive probe failed: MMDeviceEnumerator " +
                    $"HRESULT 0x{hr:X8}");

            hr = enumerator.GetDefaultAudioEndpoint(
                DataFlowRender, RoleMultimedia, out device);
            if (hr < 0 || device == null)
                return new Result(false,
                    $"exclusive probe failed: no default render " +
                    $"endpoint (HRESULT 0x{hr:X8})");

            Guid clientIid = IidAudioClient;
            hr = device.Activate(
                ref clientIid, ClsCtxAll, IntPtr.Zero, out client);
            if (hr < 0 || client == null)
                return new Result(false,
                    $"exclusive probe failed: IAudioClient activation " +
                    $"HRESULT 0x{hr:X8}");

            uint mask = DefaultChannelMask(channels, channelMask);
            // Exact format first; then the container variants real
            // endpoints commonly accept (24-in-32, plain PCM for
            // mono/stereo). For exclusive mode ppClosestMatch is
            // documented to be NULL.
            var attempts = new (WaveFormatExtensible Format, string Label)[]
            {
                (MakeFormat(sampleRate, channels, bitsPerSample,
                            bitsPerSample, mask, extensible: true),
                 $"{sampleRate} Hz, {channels} ch, {bitsPerSample}-bit"),
                (MakeFormat(sampleRate, channels, 32, bitsPerSample,
                            mask, extensible: true),
                 $"{sampleRate} Hz, {channels} ch, " +
                 $"{bitsPerSample}-in-32-bit"),
                (MakeFormat(sampleRate, channels, bitsPerSample,
                            bitsPerSample, mask, extensible: false),
                 $"{sampleRate} Hz, {channels} ch, " +
                 $"{bitsPerSample}-bit plain PCM"),
            };
            int lastHr = AudclntUnsupportedFormat;
            foreach ((WaveFormatExtensible format, string label) in attempts)
            {
                if (format.BitsPerSample == 32 && bitsPerSample == 32 &&
                    label.Contains("in-32"))
                    continue; // duplicate of the exact attempt
                if (!format.FormatTag.Equals(WaveFormatExtensibleTag) &&
                    channels > 2)
                    continue; // plain PCM has no channel mask
                WaveFormatExtensible candidate = format;
                hr = client.IsFormatSupported(
                    ShareModeExclusive, ref candidate, IntPtr.Zero);
                if (hr == 0)
                    return new Result(true,
                        $"default endpoint accepts {label} in " +
                        $"exclusive mode");
                lastHr = hr;
            }
            return new Result(false,
                $"default endpoint does not accept {sampleRate} Hz, " +
                $"{channels} ch, {bitsPerSample}-bit in exclusive " +
                $"mode (HRESULT 0x{lastHr:X8})");
        }
        catch (Exception ex)
        {
            return new Result(false, $"exclusive probe failed: {ex.Message}");
        }
        finally
        {
            if (client != null) Marshal.ReleaseComObject(client);
            if (device != null) Marshal.ReleaseComObject(device);
            if (enumerator != null) Marshal.ReleaseComObject(enumerator);
        }
    }
}
