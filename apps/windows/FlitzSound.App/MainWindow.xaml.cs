using System;
using System.IO;
using Microsoft.UI.Xaml;
using Windows.Storage.Pickers;
using WinRT.Interop;

namespace FlitzSound.App;

public sealed partial class MainWindow : Window
{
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
        picker.FileTypeFilter.Add(".flsound");
        var file = await picker.PickSingleFileAsync();
        if (file == null) return;
        try
        {
            byte[] bytes = await File.ReadAllBytesAsync(file.Path);
            int status = FlitzSoundNative.Probe(bytes, (nuint)bytes.Length, out var info);
            StatusText.Text = status == 0
                ? $"{file.Name}: {info.SampleRate} Hz, {info.Channels} ch, " +
                  $"{info.BitsPerSample}-bit, {info.TotalSamples} samples"
                : $"{file.Name}: not a valid FlitzSound file ({FlitzSoundNative.LastError()})";
        }
        catch (Exception ex)
        {
            StatusText.Text = $"{file.Name}: {ex.Message}";
        }
    }

    private void OnPlayPauseClicked(object sender, RoutedEventArgs e)
    {
        // Playback pipeline lands in milestone M3 (docs/ROADMAP.md).
        _playing = !_playing;
        PlayPauseButton.Content = _playing ? "Pause" : "Play";
    }
}
