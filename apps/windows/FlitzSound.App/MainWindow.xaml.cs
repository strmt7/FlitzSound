using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Windows.Media;
using Windows.Media.Core;
using Windows.Media.Playback;
using Windows.Storage;
using Windows.Storage.Pickers;
using Windows.Storage.Search;
using Windows.Storage.Streams;
using WinRT.Interop;

namespace FlitzSound.App;

public sealed partial class MainWindow : Window
{
    private readonly MediaPlayer _player = new();
    private readonly SystemMediaTransportControls _smtc;
    private readonly List<StorageFile> _queue = new();
    private readonly List<StorageFile> _library = new();
    private static readonly string[] AudioExtensions =
        { ".fls", ".flsound", ".flac", ".mp3", ".wav", ".m4a", ".aac", ".ogg", ".opus", ".wma" };
    private int _queueIndex = -1;
    // Kept alive while SMTC may read the thumbnail stream.
    private InMemoryRandomAccessStream? _thumbnailStream;
    private bool _playing;

    public MainWindow()
    {
        InitializeComponent();
        ExtendsContentIntoTitleBar = true;

        // Manual SMTC integration (media keys / system flyout): the
        // automatic CommandManager cannot know our queue or the tags
        // inside .fls files, so we drive buttons and metadata
        // ourselves. Documented pattern: disable CommandManager,
        // enable the buttons we support, handle ButtonPressed.
        _player.CommandManager.IsEnabled = false;
        _smtc = _player.SystemMediaTransportControls;
        _smtc.IsEnabled = true;
        _smtc.IsPlayEnabled = true;
        _smtc.IsPauseEnabled = true;
        _smtc.ButtonPressed += OnSmtcButtonPressed;
        _player.MediaEnded += OnMediaEnded;
        UpdateTransport();
    }

    private async void OnOpenClicked(object sender, RoutedEventArgs e)
    {
        var picker = new FileOpenPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        foreach (string ext in AudioExtensions)
            picker.FileTypeFilter.Add(ext);
        IReadOnlyList<StorageFile> files = await picker.PickMultipleFilesAsync();
        if (files.Count == 0) return;
        _queue.Clear();
        _queue.AddRange(files);
        await PlayQueueItemAsync(0);
    }

    private async void OnOpenFolderClicked(object sender, RoutedEventArgs e)
    {
        var picker = new FolderPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        picker.SuggestedStartLocation = PickerLocationId.MusicLibrary;
        picker.FileTypeFilter.Add("*");
        StorageFolder? folder = await picker.PickSingleFolderAsync();
        if (folder == null) return;
        try
        {
            StatusText.Text = $"Scanning {folder.Name}…";
            // Deep query through the Storage broker: the picked folder
            // grants access, including in the packaged (MSIX) app where
            // raw path access outside the container is not guaranteed.
            var options = new QueryOptions(CommonFileQuery.OrderByName, AudioExtensions)
            {
                FolderDepth = FolderDepth.Deep,
            };
            IReadOnlyList<StorageFile> files =
                await folder.CreateFileQueryWithOptions(options).GetFilesAsync();
            var sorted = new List<StorageFile>(files);
            sorted.Sort((a, b) => string.Compare(
                a.Path, b.Path, StringComparison.OrdinalIgnoreCase));
            _library.Clear();
            _library.AddRange(sorted);
            LibraryList.ItemsSource = null;
            LibraryList.ItemsSource = _library;
            StatusText.Text = _library.Count == 0
                ? $"No audio files found in {folder.Name}."
                : $"{_library.Count} audio files in {folder.Name}. Click one to play.";
        }
        catch (Exception ex)
        {
            StatusText.Text = $"Could not scan {folder.Name}: {ex.Message}";
        }
    }

    private async void OnLibrarySelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        int index = LibraryList.SelectedIndex;
        if (index < 0 || index >= _library.Count) return;
        // The whole library becomes the queue, starting at the
        // clicked track, so Next/Previous/auto-advance walk it.
        _queue.Clear();
        _queue.AddRange(_library);
        await PlayQueueItemAsync(index);
    }

    private async Task PlayQueueItemAsync(int index)
    {
        if (index < 0 || index >= _queue.Count) return;
        _queueIndex = index;
        StorageFile file = _queue[index];
        string title = Path.GetFileNameWithoutExtension(file.Name);
        string artist = "";
        byte[]? picture = null;
        try
        {
            if (!file.Name.EndsWith(".fls", StringComparison.OrdinalIgnoreCase) &&
                !file.Name.EndsWith(".flsound", StringComparison.OrdinalIgnoreCase))
            {
                // Common formats: OS Media Foundation decoders.
                _player.Source = MediaSource.CreateFromUri(new Uri(file.Path));
                StatusText.Text = file.Name;
            }
            else
            {
                byte[] bytes = await File.ReadAllBytesAsync(file.Path);
                int status = FlitzSoundNative.Probe(bytes, (nuint)bytes.Length, out var info);
                if (status != 0)
                {
                    StatusText.Text =
                        $"{file.Name}: not a valid FlitzSound file ({FlitzSoundNative.LastError()})";
                    _playing = false;
                    UpdateTransport();
                    return;
                }
                foreach (string tag in FlitzSoundNative.ReadAllTags(bytes))
                {
                    int eq = tag.IndexOf('=');
                    if (eq <= 0) continue;
                    string name = tag[..eq];
                    string value = tag[(eq + 1)..];
                    if (name.Equals("TITLE", StringComparison.OrdinalIgnoreCase) &&
                        value.Length > 0)
                        title = value;
                    else if (name.Equals("ARTIST", StringComparison.OrdinalIgnoreCase))
                        artist = value;
                }
                if (FlitzSoundNative.TryReadPicture(bytes, out byte[] embedded))
                    picture = embedded;
                StatusText.Text =
                    $"{file.Name}: {info.SampleRate} Hz, {info.Channels} ch, " +
                    $"{info.BitsPerSample}-bit, {info.TotalSamples} samples";
                // Decode whole file via the native core and hand the OS
                // player an in-memory WAV stream. Streaming decode_range
                // chunks replace this in a later M3 step.
                status = FlitzSoundNative.DecodeRange(
                    bytes, (nuint)bytes.Length, 0, info.TotalSamples, out var audio);
                if (status != 0)
                {
                    StatusText.Text += $" — decode failed ({FlitzSoundNative.LastError()})";
                    _playing = false;
                    UpdateTransport();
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
                }
                finally
                {
                    FlitzSoundNative.FreeAudio(ref audio);
                }
            }
            _player.Play();
            _playing = true;
        }
        catch (Exception ex)
        {
            StatusText.Text = $"{file.Name}: {ex.Message}";
            _playing = false;
        }
        await UpdateSmtcMetadataAsync(title, artist, picture);
        UpdateTransport();
    }

    private async Task UpdateSmtcMetadataAsync(
        string title, string artist, byte[]? picture)
    {
        SystemMediaTransportControlsDisplayUpdater updater = _smtc.DisplayUpdater;
        // Clear first so a track without artwork never inherits the
        // previous track's thumbnail.
        updater.ClearAll();
        updater.Type = MediaPlaybackType.Music;
        updater.MusicProperties.Title = title;
        updater.MusicProperties.Artist = artist;
        _thumbnailStream?.Dispose();
        _thumbnailStream = null;
        if (picture is { Length: > 0 })
        {
            var stream = new InMemoryRandomAccessStream();
            using (var writer = new DataWriter(stream))
            {
                writer.WriteBytes(picture);
                await writer.StoreAsync();
                writer.DetachStream();
            }
            stream.Seek(0);
            _thumbnailStream = stream;
            updater.Thumbnail =
                RandomAccessStreamReference.CreateFromStream(stream);
        }
        updater.Update();
    }

    // Reflects queue position and play state in both the in-window
    // buttons and the system transport controls.
    private void UpdateTransport()
    {
        PlayPauseButton.Content = _playing ? "Pause" : "Play";
        PreviousButton.IsEnabled = _queueIndex > 0;
        NextButton.IsEnabled = _queueIndex >= 0 && _queueIndex < _queue.Count - 1;
        QueueText.Text = _queue.Count > 1
            ? $"Track {_queueIndex + 1} of {_queue.Count}"
            : "";
        _smtc.IsPreviousEnabled = PreviousButton.IsEnabled;
        _smtc.IsNextEnabled = NextButton.IsEnabled;
        _smtc.PlaybackStatus = _queueIndex < 0
            ? MediaPlaybackStatus.Stopped
            : _playing ? MediaPlaybackStatus.Playing : MediaPlaybackStatus.Paused;
    }

    private void SetPlaying(bool playing)
    {
        if (_queueIndex < 0) return;
        if (playing) _player.Play(); else _player.Pause();
        _playing = playing;
        UpdateTransport();
    }

    private void OnPlayPauseClicked(object sender, RoutedEventArgs e) =>
        SetPlaying(!_playing);

    private async void OnPreviousClicked(object sender, RoutedEventArgs e) =>
        await PlayQueueItemAsync(_queueIndex - 1);

    private async void OnNextClicked(object sender, RoutedEventArgs e) =>
        await PlayQueueItemAsync(_queueIndex + 1);

    private void OnSmtcButtonPressed(
        SystemMediaTransportControls sender,
        SystemMediaTransportControlsButtonPressedEventArgs args)
    {
        // Raised off the UI thread; marshal before touching UI/player state.
        DispatcherQueue.TryEnqueue(async () =>
        {
            switch (args.Button)
            {
                case SystemMediaTransportControlsButton.Play:
                    SetPlaying(true);
                    break;
                case SystemMediaTransportControlsButton.Pause:
                    SetPlaying(false);
                    break;
                case SystemMediaTransportControlsButton.Next:
                    await PlayQueueItemAsync(_queueIndex + 1);
                    break;
                case SystemMediaTransportControlsButton.Previous:
                    await PlayQueueItemAsync(_queueIndex - 1);
                    break;
            }
        });
    }

    private void OnMediaEnded(MediaPlayer sender, object args)
    {
        DispatcherQueue.TryEnqueue(async () =>
        {
            if (_queueIndex < _queue.Count - 1)
                await PlayQueueItemAsync(_queueIndex + 1);
            else
            {
                _playing = false;
                UpdateTransport();
            }
        });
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
}
