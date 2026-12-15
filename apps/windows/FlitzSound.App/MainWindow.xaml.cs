using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.UI.Xaml;
using Windows.Media.Core;
using Windows.Media.Playback;
using Windows.Storage.Pickers;
using Windows.Storage.Streams;
using WinRT.Interop;

namespace FlitzSound.App;

public sealed partial class MainWindow : Window
{
    private readonly MediaPlayer _player = new();
    private bool _playing;

    public MainWindow()
    {
        InitializeComponent();
        ExtendsContentIntoTitleBar = true;
    }

    private async void OnOpenClicked(object sender, RoutedEventArgs e)
    {
        var picker = new FileOpenPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        foreach (string ext in new[]
                 { ".flsound", ".flac", ".mp3", ".wav", ".m4a", ".aac", ".ogg", ".opus", ".wma" })
            picker.FileTypeFilter.Add(ext);
        var file = await picker.PickSingleFileAsync();
        if (file == null) return;
        try
        {
            if (!file.Name.EndsWith(".flsound", StringComparison.OrdinalIgnoreCase))
            {
                // Common formats: OS Media Foundation decoders.
                _player.Source = MediaSource.CreateFromUri(new Uri(file.Path));
                _player.Play();
                _playing = true;
                PlayPauseButton.Content = "Pause";
                StatusText.Text = file.Name;
                return;
            }
            byte[] bytes = await File.ReadAllBytesAsync(file.Path);
            int status = FlitzSoundNative.Probe(bytes, (nuint)bytes.Length, out var info);
            if (status != 0)
            {
                StatusText.Text =
                    $"{file.Name}: not a valid FlitzSound file ({FlitzSoundNative.LastError()})";
                return;
            }
            StatusText.Text =
                $"{file.Name}: {info.SampleRate} Hz, {info.Channels} ch, " +
                $"{info.BitsPerSample}-bit, {info.TotalSamples} samples";
            // Decode whole file via the native core and hand the OS
            // player an in-memory WAV stream. Streaming decode_range
            // chunks replace this once the queue lands (M3).
            status = FlitzSoundNative.DecodeRange(
                bytes, (nuint)bytes.Length, 0, info.TotalSamples, out var audio);
            if (status != 0)
            {
                StatusText.Text += $" — decode failed ({FlitzSoundNative.LastError()})";
                return;
            }
            try
            {
                byte[] wav = BuildWav(audio);
                var stream = new InMemoryRandomAccessStream();
                using (var writer = new DataWriter(stream))
                {
                    writer.WriteBytes(wav);
                    await writer.StoreAsync();
                    writer.DetachStream();
                }
                stream.Seek(0);
                _player.Source = MediaSource.CreateFromStream(stream, "audio/wav");
                _player.Play();
                _playing = true;
                PlayPauseButton.Content = "Pause";
            }
            finally
            {
                FlitzSoundNative.FreeAudio(ref audio);
            }
        }
        catch (Exception ex)
        {
            StatusText.Text = $"{file.Name}: {ex.Message}";
        }
    }

    private static byte[] BuildWav(FlitzSoundNative.Audio audio)
    {
        int channels = audio.Channels;
        int bits = audio.BitsPerSample;
        int bytesPerSample = bits / 8;
        long frames = (long)audio.TotalSamples;
        long dataBytes = frames * channels * bytesPerSample;
        using var ms = new MemoryStream();
        using var w = new BinaryWriter(ms);
        w.Write("RIFF"u8);
        w.Write((uint)(36 + dataBytes));
        w.Write("WAVE"u8);
        w.Write("fmt "u8);
        w.Write(16u);
        w.Write((ushort)1); // PCM
        w.Write((ushort)channels);
        w.Write(audio.SampleRate);
        w.Write(audio.SampleRate * (uint)(channels * bytesPerSample));
        w.Write((ushort)(channels * bytesPerSample));
        w.Write((ushort)bits);
        w.Write("data"u8);
        w.Write((uint)dataBytes);
        for (long i = 0; i < frames; i++)
        {
            for (int ch = 0; ch < channels; ch++)
            {
                int sample = Marshal.ReadInt32(
                    audio.Planar, (int)((ch * frames + i) * 4));
                for (int b = 0; b < bytesPerSample; b++)
                    w.Write((byte)(sample >> (8 * b)));
            }
        }
        w.Flush();
        return ms.ToArray();
    }

    private void OnPlayPauseClicked(object sender, RoutedEventArgs e)
    {
        if (_playing) _player.Pause(); else _player.Play();
        _playing = !_playing;
        PlayPauseButton.Content = _playing ? "Pause" : "Play";
    }
}
