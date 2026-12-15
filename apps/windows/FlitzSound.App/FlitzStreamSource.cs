using System;
using System.Runtime.InteropServices;
using Windows.Media.Core;
using Windows.Media.MediaProperties;
using Windows.Security.Cryptography;
using Windows.Storage.Streams;

namespace FlitzSound.App;

/// <summary>
/// Streaming playback source for .fls files: a MediaStreamSource whose
/// SampleRequested handler decodes one bounded chunk at a time via
/// fs_decode_range, instead of decoding the whole file to an
/// in-memory WAV first. PCM memory is bounded by one chunk
/// (~1.5 s); the compressed file bytes are held for the track's
/// lifetime so decode_range can seek (Starting event) without
/// re-reading the file. Frame CRCs are verified by the core for
/// every decoded chunk; the whole-file PCM SHA-256 cannot be
/// verified for partial ranges (same caveat as fs_decode_range).
/// On any decode error the sample is left unset (end of stream):
/// fail closed, never partial/garbage audio.
/// </summary>
internal sealed class FlitzStreamSource
{
    // Frames per decoded chunk. Large enough that per-chunk
    // decode_range frame re-decode overhead is negligible, small
    // enough that PCM stays bounded (~1.5 s at 44.1 kHz).
    private const ulong ChunkFrames = 65536;

    private readonly byte[] _bytes;
    private readonly FlitzSoundNative.StreamInfo _info;
    private readonly object _gate = new();
    private ulong _nextSample;
    private bool _failed;

    public MediaStreamSource Source { get; }

    public FlitzStreamSource(byte[] bytes, FlitzSoundNative.StreamInfo info)
    {
        _bytes = bytes;
        _info = info;
        var descriptor = new AudioStreamDescriptor(
            AudioEncodingProperties.CreatePcm(
                info.SampleRate, info.Channels, info.BitsPerSample));
        Source = new MediaStreamSource(descriptor)
        {
            CanSeek = info.TotalSamples > 0,
            Duration = info.TotalSamples > 0
                ? TimeSpan.FromSeconds(
                    (double)info.TotalSamples / info.SampleRate)
                : TimeSpan.Zero,
            BufferTime = TimeSpan.FromSeconds(3),
        };
        Source.Starting += OnStarting;
        Source.SampleRequested += OnSampleRequested;
    }

    private void OnStarting(
        MediaStreamSource sender, MediaStreamSourceStartingEventArgs args)
    {
        lock (_gate)
        {
            if (args.Request.StartPosition is TimeSpan position)
            {
                double sample = position.TotalSeconds * _info.SampleRate;
                _nextSample = sample <= 0
                    ? 0
                    : Math.Min((ulong)sample, _info.TotalSamples);
                _failed = false;
            }
            args.Request.SetActualStartPosition(
                TimeSpan.FromSeconds(
                    (double)_nextSample / _info.SampleRate));
        }
    }

    private void OnSampleRequested(
        MediaStreamSource sender,
        MediaStreamSourceSampleRequestedEventArgs args)
    {
        lock (_gate)
        {
            if (_failed || _nextSample >= _info.TotalSamples)
            {
                // End of stream (or failed closed): no sample.
                args.Request.Sample = null;
                return;
            }
            ulong count = Math.Min(
                ChunkFrames, _info.TotalSamples - _nextSample);
            int status = FlitzSoundNative.DecodeRange(
                _bytes, (nuint)_bytes.Length, _nextSample, count,
                out var audio);
            if (status != 0 || audio.TotalSamples == 0)
            {
                _failed = true;
                args.Request.Sample = null;
                return;
            }
            try
            {
                byte[] pcm = Interleave(audio);
                IBuffer buffer =
                    CryptographicBuffer.CreateFromByteArray(pcm);
                var sample = MediaStreamSample.CreateFromBuffer(
                    buffer,
                    TimeSpan.FromSeconds(
                        (double)_nextSample / _info.SampleRate));
                sample.Duration = TimeSpan.FromSeconds(
                    (double)audio.TotalSamples / _info.SampleRate);
                args.Request.Sample = sample;
                _nextSample += audio.TotalSamples;
            }
            finally
            {
                FlitzSoundNative.FreeAudio(ref audio);
            }
        }
    }

    // Planar int32 (channel-major, native depth) -> interleaved PCM
    // at the file's bit depth, little-endian. 8-bit PCM is unsigned
    // in the Windows pipeline; deeper formats are signed.
    private static byte[] Interleave(FlitzSoundNative.Audio audio)
    {
        int channels = audio.Channels;
        int bytesPerSample = audio.BitsPerSample / 8;
        long frames = (long)audio.TotalSamples;
        var pcm = new byte[frames * channels * bytesPerSample];
        int offset = 0;
        for (long i = 0; i < frames; i++)
        {
            for (int ch = 0; ch < channels; ch++)
            {
                int sample = Marshal.ReadInt32(
                    audio.Planar, (int)((ch * frames + i) * 4));
                if (bytesPerSample == 1)
                {
                    pcm[offset++] = (byte)(sample + 128);
                }
                else
                {
                    for (int b = 0; b < bytesPerSample; b++)
                        pcm[offset++] = (byte)(sample >> (8 * b));
                }
            }
        }
        return pcm;
    }
}
