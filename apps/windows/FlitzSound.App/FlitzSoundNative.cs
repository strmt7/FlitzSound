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

    [LibraryImport(Library, EntryPoint = "fs_read_tags")]
    internal static partial int ReadTags(
        ReadOnlySpan<byte> data, nuint size, out IntPtr tags, out nuint count);

    [LibraryImport(Library, EntryPoint = "fs_free_tags")]
    internal static partial void FreeTags(IntPtr tags, nuint count);

    /// <summary>Reads "NAME=value" tags; empty array on any error.</summary>
    internal static string[] ReadAllTags(byte[] data)
    {
        if (ReadTags(data, (nuint)data.Length, out IntPtr tags, out nuint count) != 0)
            return Array.Empty<string>();
        try
        {
            var result = new string[(int)count];
            for (int i = 0; i < result.Length; i++)
            {
                IntPtr ptr = Marshal.ReadIntPtr(tags, i * IntPtr.Size);
                result[i] = Marshal.PtrToStringUTF8(ptr) ?? "";
            }
            return result;
        }
        finally
        {
            FreeTags(tags, count);
        }
    }
}
