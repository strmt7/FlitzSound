using System;
using System.Collections.Generic;
using System.IO;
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
    // One prepared queue entry: everything needed to play it and to
    // describe it in the UI/SMTC, built before it enters the
    // MediaPlaybackList so queue advance never waits on file I/O,
    // probing, or tag/picture reads.
    private sealed class PreparedTrack
    {
        public required int QueueIndex { get; init; }
        public required StorageFile File { get; init; }
        public required MediaPlaybackItem Item { get; init; }
        // Kept alive while the player may request samples from it.
        public FlitzStreamSource? StreamSource { get; init; }
        public required string Title { get; init; }
        public required string Artist { get; init; }
        public byte[]? Picture { get; init; }
        public required string Status { get; init; }
        // .fls PCM format, for the WASAPI exclusive probe.
        public uint SampleRate { get; init; }
        public ushort Channels { get; init; }
        public ushort BitsPerSample { get; init; }
        public uint ChannelMask { get; init; }
    }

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

    // Gapless queue advance: the queue plays through a
    // MediaPlaybackList, which Microsoft documents as rendering
    // items gaplessly (with encoder delay/padding compensation for
    // MP3/AAC; lossless formats need none). The list is a rolling
    // window - previous, current, and the preloaded next track -
    // rather than the whole queue, because a prepared .fls track
    // holds its compressed bytes for decode_range seeking; holding
    // a whole library in memory is not acceptable. The next track
    // is prepared and appended while the current one plays, so the
    // end-of-track transition is the system's gapless advance, not
    // an app-level MediaEnded -> open-next race. Manual navigation
    // outside the window rebuilds the list (not gapless, and not
    // claimed to be).
    private MediaPlaybackList? _playbackList;
    private readonly List<PreparedTrack> _listTracks = new();
    private int _generation; // invalidates stale async preloads
    private bool _restoringOutputSetting;

    public MainWindow()
    {
        InitializeComponent();
        ExtendsContentIntoTitleBar = true;

        // Shared-mode routing/policy description: this is media
        // playback on the multimedia endpoint. It is NOT exclusive
        // mode - no MediaPlayer setting selects that (see
        // WasapiExclusiveProbe).
        _player.AudioCategory = MediaPlayerAudioCategory.Media;
        _player.AudioDeviceType = MediaPlayerAudioDeviceType.Multimedia;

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
        RestoreOutputSetting();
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

    // Builds a playable item for a queue entry without touching the
    // player. Returns null and sets error when the file cannot be
    // played (invalid .fls, unknown-length .fls, I/O failure).
    private async Task<PreparedTrack?> PrepareTrackAsync(
        int index, Action<string> setError)
    {
        StorageFile file = _queue[index];
        string title = Path.GetFileNameWithoutExtension(file.Name);
        string artist = "";
        try
        {
            if (!file.Name.EndsWith(".fls", StringComparison.OrdinalIgnoreCase) &&
                !file.Name.EndsWith(".flsound", StringComparison.OrdinalIgnoreCase))
            {
                // Common formats: OS Media Foundation decoders.
                return new PreparedTrack
                {
                    QueueIndex = index,
                    File = file,
                    Item = new MediaPlaybackItem(
                        MediaSource.CreateFromUri(new Uri(file.Path))),
                    Title = title,
                    Artist = artist,
                    Status = file.Name,
                };
            }

            byte[] bytes = await File.ReadAllBytesAsync(file.Path);
            int status = FlitzSoundNative.Probe(bytes, (nuint)bytes.Length, out var info);
            if (status != 0)
            {
                setError($"{file.Name}: not a valid FlitzSound file " +
                         $"({FlitzSoundNative.LastError()})");
                return null;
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
            byte[]? picture = null;
            if (FlitzSoundNative.TryReadPicture(bytes, out byte[] embedded))
                picture = embedded;
            string statusLine =
                $"{file.Name}: {info.SampleRate} Hz, {info.Channels} ch, " +
                $"{info.BitsPerSample}-bit, {info.TotalSamples} samples";
            if (info.TotalSamples == 0)
            {
                // Unknown-length (streaming-encoded) file: chunked
                // decode_range needs a total to bound requests.
                // fs_decoder_* feeding is the follow-up for these.
                setError(statusLine +
                         " — unknown-length .fls not yet playable");
                return null;
            }
            // Streaming: MediaStreamSource pulls bounded PCM chunks
            // decoded on demand via fs_decode_range (see
            // FlitzStreamSource); no whole-file WAV.
            var streamSource = new FlitzStreamSource(bytes, info);
            return new PreparedTrack
            {
                QueueIndex = index,
                File = file,
                Item = new MediaPlaybackItem(
                    MediaSource.CreateFromMediaStreamSource(
                        streamSource.Source)),
                StreamSource = streamSource,
                Title = title,
                Artist = artist,
                Picture = picture,
                Status = statusLine,
                SampleRate = info.SampleRate,
                Channels = info.Channels,
                BitsPerSample = info.BitsPerSample,
                ChannelMask = info.ChannelMask,
            };
        }
        catch (Exception ex)
        {
            setError($"{file.Name}: {ex.Message}");
            return null;
        }
    }

    private PreparedTrack? FindInList(int queueIndex)
    {
        foreach (PreparedTrack track in _listTracks)
            if (track.QueueIndex == queueIndex)
                return track;
        return null;
    }

    // Starts playback at a queue index with a fresh playback list
    // (manual navigation / new queue), then preloads the next
    // track into the list for gapless advance.
    private async Task PlayQueueItemAsync(int index)
    {
        if (index < 0 || index >= _queue.Count) return;
        int generation = ++_generation;
        string? error = null;
        PreparedTrack? track = await PrepareTrackAsync(
            index, message => error = message);
        if (generation != _generation) return; // superseded
        if (track == null)
        {
            StatusText.Text = error ?? "Could not play that file.";
            _playing = false;
            UpdateTransport();
            return;
        }

        var list = new MediaPlaybackList
        {
            AutoRepeatEnabled = false,
            // Keep the previous item open for instant MovePrevious;
            // older items are pruned from the window below.
            MaxPlayedItemsToKeepOpen = 1,
            // Let the system open/prefetch the next item ahead of
            // the transition; that prefetch is what makes the
            // advance gapless rather than merely fast.
            MaxPrefetchTime = TimeSpan.FromSeconds(10),
        };
        list.Items.Add(track.Item);
        list.CurrentItemChanged += OnCurrentItemChanged;
        list.ItemFailed += OnItemFailed;
        if (_playbackList != null)
        {
            _playbackList.CurrentItemChanged -= OnCurrentItemChanged;
            _playbackList.ItemFailed -= OnItemFailed;
        }
        _playbackList = list;
        _listTracks.Clear();
        _listTracks.Add(track);
        _queueIndex = index;
        _player.Source = list;
        _player.Play();
        _playing = true;
        StatusText.Text = track.Status;
        await UpdateSmtcMetadataAsync(track);
        UpdateTransport();
        StartPreloadNext(generation);
    }

    private void StartPreloadNext(int generation)
    {
        _ = PreloadNextAsync(generation);
    }

    // Prepares the track after the current one and appends it to
    // the playback list while the current track plays. Failures are
    // left unappended: MediaEnded then falls back to a direct play
    // attempt, which surfaces the error in the status line.
    private async Task PreloadNextAsync(int generation)
    {
        try
        {
            int nextIndex = _queueIndex + 1;
            if (nextIndex >= _queue.Count) return;
            if (FindInList(nextIndex) != null) return;
            PreparedTrack? track = await PrepareTrackAsync(
                nextIndex, _ => { });
            if (track == null) return;
            if (generation != _generation || _playbackList == null)
                return; // queue rebuilt while preparing; discard
            if (FindInList(nextIndex) != null) return;
            _listTracks.Add(track);
            _playbackList.Items.Add(track.Item);
        }
        catch
        {
            // Preload must never disturb current playback.
        }
    }

    // Keeps the rolling window at previous/current/next so prepared
    // .fls bytes do not accumulate over a long queue. Only
    // non-current items are removed.
    private void PruneListWindow()
    {
        if (_playbackList == null) return;
        while (_listTracks.Count > 0 &&
               _listTracks[0].QueueIndex < _queueIndex - 1)
        {
            _playbackList.Items.RemoveAt(0);
            _listTracks.RemoveAt(0);
        }
        while (_listTracks.Count > 0 &&
               _listTracks[^1].QueueIndex > _queueIndex + 1)
        {
            _playbackList.Items.RemoveAt(_listTracks.Count - 1);
            _listTracks.RemoveAt(_listTracks.Count - 1);
        }
    }

    private void OnCurrentItemChanged(
        MediaPlaybackList sender,
        CurrentMediaPlaybackItemChangedEventArgs args)
    {
        // Raised off the UI thread; marshal before touching state.
        DispatcherQueue.TryEnqueue(async () =>
        {
            if (!ReferenceEquals(sender, _playbackList)) return;
            PreparedTrack? track = null;
            foreach (PreparedTrack candidate in _listTracks)
                if (ReferenceEquals(candidate.Item, args.NewItem))
                    track = candidate;
            if (track == null) return;
            _queueIndex = track.QueueIndex;
            if (args.Reason == MediaPlaybackItemChangedReason.EndOfStream)
                _playing = true; // gapless advance keeps playing
            StatusText.Text = track.Status;
            await UpdateSmtcMetadataAsync(track);
            PruneListWindow();
            UpdateTransport();
            StartPreloadNext(_generation);
        });
    }

    private void OnItemFailed(
        MediaPlaybackList sender, MediaPlaybackItemFailedEventArgs args)
    {
        DispatcherQueue.TryEnqueue(() =>
        {
            if (!ReferenceEquals(sender, _playbackList)) return;
            foreach (PreparedTrack candidate in _listTracks)
            {
                if (!ReferenceEquals(candidate.Item, args.Item)) continue;
                StatusText.Text =
                    $"{candidate.File.Name}: playback failed to open";
                if (candidate.QueueIndex == _queueIndex)
                {
                    _playing = false;
                    UpdateTransport();
                }
            }
        });
    }

    private async Task UpdateSmtcMetadataAsync(PreparedTrack track)
    {
        SystemMediaTransportControlsDisplayUpdater updater = _smtc.DisplayUpdater;
        // Clear first so a track without artwork never inherits the
        // previous track's thumbnail.
        updater.ClearAll();
        updater.Type = MediaPlaybackType.Music;
        updater.MusicProperties.Title = track.Title;
        updater.MusicProperties.Artist = track.Artist;
        _thumbnailStream?.Dispose();
        _thumbnailStream = null;
        if (track.Picture is { Length: > 0 } picture)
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

    private async Task MoveToQueueItemAsync(int index)
    {
        if (index < 0 || index >= _queue.Count) return;
        // Inside the rolling window: switch within the playback
        // list (the preloaded next item is already open).
        if (_playbackList != null && FindInList(index) is { } track)
        {
            int listIndex = _listTracks.IndexOf(track);
            _playbackList.MoveTo((uint)listIndex);
            _player.Play();
            _playing = true;
            UpdateTransport();
            return;
        }
        await PlayQueueItemAsync(index);
    }

    private async void OnPreviousClicked(object sender, RoutedEventArgs e) =>
        await MoveToQueueItemAsync(_queueIndex - 1);

    private async void OnNextClicked(object sender, RoutedEventArgs e) =>
        await MoveToQueueItemAsync(_queueIndex + 1);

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
                    await MoveToQueueItemAsync(_queueIndex + 1);
                    break;
                case SystemMediaTransportControlsButton.Previous:
                    await MoveToQueueItemAsync(_queueIndex - 1);
                    break;
            }
        });
    }

    private void OnMediaEnded(MediaPlayer sender, object args)
    {
        DispatcherQueue.TryEnqueue(async () =>
        {
            // With a preloaded next item the list advances gaplessly
            // and MediaEnded only fires at the end of the queue.
            // Reaching here with a next queue item means preload had
            // not appended it (prepare failure, or a track shorter
            // than its successor's prepare time): fall back to a
            // direct play, which also surfaces prepare errors.
            if (_queueIndex < _queue.Count - 1 &&
                FindInList(_queueIndex + 1) == null)
            {
                await PlayQueueItemAsync(_queueIndex + 1);
            }
            else if (_queueIndex >= _queue.Count - 1)
            {
                _playing = false;
                UpdateTransport();
            }
        });
    }

    // --- WASAPI exclusive option (probe only; see
    // WasapiExclusiveProbe for the research and the honest limits).

    private void RestoreOutputSetting()
    {
        try
        {
            object? saved = ApplicationData.Current.LocalSettings
                .Values["WasapiExclusiveProbe"];
            if (saved is bool enabled && enabled)
            {
                _restoringOutputSetting = true;
                ExclusiveToggle.IsOn = true;
                _restoringOutputSetting = false;
                RunExclusiveProbe();
            }
        }
        catch
        {
            // Unpackaged/debug runs may have no LocalSettings;
            // the option simply does not persist there.
        }
    }

    private void OnExclusiveToggled(object sender, RoutedEventArgs e)
    {
        if (_restoringOutputSetting) return;
        try
        {
            ApplicationData.Current.LocalSettings
                .Values["WasapiExclusiveProbe"] = ExclusiveToggle.IsOn;
        }
        catch
        {
            // Persistence is best-effort; see RestoreOutputSetting.
        }
        if (ExclusiveToggle.IsOn)
            RunExclusiveProbe();
        else
            OutputText.Text = "Output: WASAPI shared (MediaPlayer).";
    }

    private void RunExclusiveProbe()
    {
        PreparedTrack? current = FindInList(_queueIndex);
        bool haveTrackFormat = current is { SampleRate: > 0 };
        WasapiExclusiveProbe.Result result = WasapiExclusiveProbe.Probe(
            haveTrackFormat ? current!.SampleRate : 48000,
            haveTrackFormat ? current!.Channels : (ushort)2,
            haveTrackFormat ? current!.BitsPerSample : (ushort)16,
            haveTrackFormat ? current!.ChannelMask : 0);
        OutputText.Text = result.Supported
            ? $"Exclusive probe: {result.Message}. Playback remains " +
              "shared until the exclusive render pipeline lands."
            : $"Exclusive probe: {result.Message}. Playback remains shared.";
    }
}
