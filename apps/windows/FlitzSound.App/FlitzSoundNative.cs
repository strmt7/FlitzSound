using System;
using System.Runtime.InteropServices;

namespace FlitzSound.App;

/// <summary>
/// P/Invoke surface over the shared C++ codec core's stable C ABI
/// (core/include/flitzsound/flitzsound_c.h). The native library is
/// built from core/ and shipped beside the app; playback code must
/// treat any non-zero status as "no samples", never partial audio.
/// </summary>
internal static partial class FlitzSoundNative
{
    private const string Library = "flitzsound_core";

    [StructLayout(LayoutKind.Sequential)]
    internal struct StreamInfo
    {
        public ushort FormatMajor;
        public ushort FormatMinor;
        public uint SampleRate;
        public byte Channels;
        public byte BitsPerSample;
        public uint ChannelMask;
        public ulong TotalSamples;
        public uint FrameSamples;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct Audio
    {
        public uint SampleRate;
        public byte Channels;
        public byte BitsPerSample;
        public uint ChannelMask;
        public ulong TotalSamples;
        public IntPtr Planar; // int32, channel-major; free with FreeAudio
    }

    [LibraryImport(Library, EntryPoint = "fs_abi_version")]
    internal static partial int AbiVersion();

    [LibraryImport(Library, EntryPoint = "fs_probe")]
    internal static partial int Probe(
        ReadOnlySpan<byte> data, nuint size, out StreamInfo info);

    [LibraryImport(Library, EntryPoint = "fs_decode_range")]
    internal static partial int DecodeRange(
        ReadOnlySpan<byte> data, nuint size, ulong start, ulong count, out Audio audio);

    [LibraryImport(Library, EntryPoint = "fs_free_audio")]
    internal static partial void FreeAudio(ref Audio audio);

    [LibraryImport(Library, EntryPoint = "fs_last_error", StringMarshalling = StringMarshalling.Utf8)]
    internal static partial string LastError();
}
