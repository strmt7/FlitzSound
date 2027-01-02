using System;
using System.Collections.Generic;
using System.IO;
using System.Threading.Tasks;
using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using Windows.ApplicationModel.DataTransfer;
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
        public string Album { get; init; } = "";
        public int TrackNumber { get; init; }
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
    private readonly List<LibraryEntry> _library = new();
    private enum LibraryView { Library, Albums, Artists, Playlists, Queue }
    private LibraryView _view = LibraryView.Library;
    // Flat Library list sort order; applied to _library itself
    // so the queue follows the order on screen.
    private TrackSortOrder _trackSort = TrackSortOrder.Title;
    private LibraryGroup? _openGroup;
    private List<LibraryGroup> _displayedGroups = new();
    private List<LibraryEntry> _displayedTracks = new();
    private PlaylistTrackIntent<LibraryEntry>? _playlistTrackIntent;
    private string _searchQuery = "";
    private IReadOnlyList<Playlist> _playlists = Array.Empty<Playlist>();
    private static Task<PlaylistPersistenceOwner>? s_playlistOwnerLoad;
    private PlaylistPersistenceOwner? _playlistStore;
    private long _playlistGeneration;
    private bool _playlistWindowClosed;
    private bool _playlistCloseAwaiting;
    private bool _playlistCloseAuthorized;
    private bool _refreshingList;
    // internal: App's file-activation filter checks the
    // same list, so picker, drop and activation agree.
    internal static readonly string[] AudioExtensions =
        { ".fls", ".flsound", ".flac", ".mp3", ".wav", ".m4a", ".aac", ".ogg", ".opus", ".wma" };
    // Open playlist contents: index into _playlists, or -1
    // for the playlist list. A playlist row click opens its
    // tracks (like an album/artist group) instead of playing
    // it sight unseen; Play playlist inside plays it. The
    // snapshot is the paths the displayed rows named when
    // last rebuilt, so Remove re-checks the selected row
    // against the live playlist and fails closed if it
    // changed under the view instead of removing whatever
    // shifted into that index.
    private int _openPlaylistIndex = -1;
    private bool _playlistMutationDialogActive;
    private List<string> _playlistViewPaths = new();
    private int _queueIndex = -1;
    // Queue-view snapshot: the files the displayed rows named
    // when last rebuilt, and the current index then. Play/Remove
    // re-check the selected row against the live queue and fail
    // closed if it changed under the view (play-next/add/open
    // from the buttons above it, a track ending), instead of
    // acting on whatever shifted into that index.
    private List<StorageFile> _queueViewSnapshot = new();
    private int _queueViewCurrentIndex = -2;
    // Kept alive while SMTC may read the thumbnail stream.
    private InMemoryRandomAccessStream? _thumbnailStream;
    // Token of the latest SMTC metadata update; an update that
    // was superseded while writing its thumbnail must not apply
    // (see TransportLogic.ShouldApplyMetadataUpdate).
    // long, not int: an int token wraps negative after 2^31
    // updates and ShouldApplyMetadataUpdate would then
    // fail-close (artwork stops applying) for another 2^31.
    private long _smtcUpdateToken;
    private bool _playing;

    // A-B repeat points (seconds), keyed to the queue index
    // and path they were set on so they never loop a
    // different track that follows. Null = unset. The timer
    // polls the session position while a loop is armed; it
    // is wired lazily on the first Set A so an unused loop
    // costs nothing.
    private double? _abStartSeconds;
    private double? _abEndSeconds;
    private int _abQueueIndex = -1;
    private string _abPath = "";
    private readonly DispatcherTimer _abTimer = new()
    {
        Interval = TimeSpan.FromMilliseconds(250),
    };
    private bool _abTimerWired;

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
    // Seek bar: a timer refreshes position/duration (the
    // session raises no position-changed event to subscribe
    // to); while scrubbing, the timer must not fight the
    // user's drag, and a scrub that started on one track
    // must not seek the next track if the queue advances
    // mid-drag (the Android player's P26 guard, mirrored).
    private readonly DispatcherTimer _seekTimer = new()
    {
        Interval = TimeSpan.FromMilliseconds(500),
    };
    private bool _seekScrubbing;
    // Saved position of a restored queue's current track,
    // applied once the loaded item reports a seekable,
    // known duration (it may not have opened yet when the
    // restore installs it). 0 / -1: nothing pending. Any
    // explicit seek or track change discards it.
    private long _pendingRestorePositionMs;
    private int _pendingRestoreQueueIndex = -1;
    // Ticks of the 500 ms seek timer since the last periodic
    // position save (10 ticks = Android's 5 s cadence).
    private int _positionSaveTicks;
    private bool _updatingSeekSlider;
    private int _scrubQueueIndex = -1;
    private double _scrubSeconds;
    // Last SMTC timeline pushed, so the 500 ms seek timer
    // re-pushes only when the displayed second, duration,
    // presence or seekability actually changes.
    private SmtcTimeline? _lastSmtcTimeline;
    // Repeat/shuffle (the Android player has both; Windows had
    // neither, so playback always stopped at the queue end and
    // always advanced in order). The shuffle pick is chosen once
    // per current track and remembered, so the preloaded next
    // item, the Next button/SMTC command, and the MediaEnded
    // fallback all agree on the same target instead of each
    // rolling its own.
    private TransportLogic.RepeatMode _repeatMode =
        TransportLogic.RepeatMode.Off;
    private bool _shuffleEnabled;
    private int _shuffleNextIndex = -1;
    private int _shuffleForQueueIndex = -1;
    // Play history: queue indices actually played before the
    // current track, most recent last (TransportLogic.
    // PushPlayHistory caps and validates). Previous steps to
    // the top of this stack instead of the queue-previous
    // item, so under shuffle it returns to the track just
    // heard. Cleared whenever the queue is replaced - its
    // indices name the old queue - and popped, not pushed,
    // by a Previous step itself, so repeated Previous walks
    // back through what was played instead of toggling.
    private readonly List<int> _playHistory = new();
    // In-app volume: percent + mute, persisted like
    // repeat/shuffle. Defaults are the pre-control behaviour
    // exactly (100%, unmuted, unity gain); below unity the
    // readout names the output scaled (TransportLogic.
    // VolumeLabel). The guard keeps reflecting the state into
    // the slider from re-entering the change handler.
    private double _volumePercent = 100;
    private bool _muted;
    private bool _updatingVolumeSlider;
    // Sleep timer (Android P59 has one; Windows had none, so a
    // queue -- looping all night under repeat-all -- never
    // paused itself). 0: off, >0: pause after that many
    // minutes, -1: pause when the current track ends
    // automatically. Re-cycling re-arms from now; the timed
    // arm is a DispatcherTimer, so it fires while the window
    // is minimised but not after the app exits.
    private readonly DispatcherTimer _sleepTimer = new();
    private int _sleepMinutes;
    private bool _sleepAtEndOfTrack;
    private int _libraryGeneration; // invalidates stale async library scans
    private bool _restoringOutputSetting;

    public MainWindow()
    {
        InitializeComponent();
        Closed += (_, _) => _playlistWindowClosed = true;
        AppWindow.Closing += OnPlaylistWindowClosing;
        ExtendsContentIntoTitleBar = true;
        // The custom title bar row replaces the hidden system
        // title bar: register it as the drag region, keep its
        // caption-button padding current (insets change with
        // layout direction and display scale), and dim its text
        // while the window is inactive, like a system title bar.
        SetTitleBar(AppTitleBar);
        AppTitleBar.Loaded += OnAppTitleBarLoaded;
        AppTitleBar.SizeChanged += OnAppTitleBarSizeChanged;
        Activated += OnMainWindowActivated;

        // Shared-mode routing/policy description: this is media
        // playback on the multimedia endpoint. It is NOT exclusive
        // mode - no MediaPlayer setting selects that (see
        // WasapiExclusiveProbe).
        // Every start is an explicit Play() below; AutoPlay
        // off is what lets a restored queue load its current
        // track paused instead of sounding on launch (the
        // Android restore policy: always paused).
        _player.AutoPlay = false;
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
        _smtc.PlaybackPositionChangeRequested +=
            OnSmtcPositionChangeRequested;
        _smtc.AutoRepeatModeChangeRequested +=
            OnSmtcAutoRepeatModeChangeRequested;
        _smtc.ShuffleEnabledChangeRequested +=
            OnSmtcShuffleEnabledChangeRequested;
        _player.MediaEnded += OnMediaEnded;
        // handledEventsToo: the Slider marks pointer events
        // handled for its own thumb drag, so plain XAML
        // PointerPressed/Released handlers would never fire.
        SeekSlider.AddHandler(
            UIElement.PointerPressedEvent,
            new PointerEventHandler(OnSeekPointerPressed), true);
        SeekSlider.AddHandler(
            UIElement.PointerReleasedEvent,
            new PointerEventHandler(OnSeekPointerReleased), true);
        SeekSlider.AddHandler(
            UIElement.PointerCaptureLostEvent,
            new PointerEventHandler(OnSeekPointerReleased), true);
        _seekTimer.Tick += (_, _) =>
        {
            ApplyPendingRestorePosition();
            UpdateSeekUi();
            MaybeSaveQueuePosition();
        };
        _seekTimer.Start();
        _sleepTimer.Tick += (_, _) => OnSleepTimerFired();
        RestoreOutputSetting();
        RestoreRepeatShuffle();
        RestoreVolume();
        _ = RestorePlaylistsAsync();
        // Fire-and-forget: resolving paths is async, and the
        // restore yields to any explicit open/play meanwhile
        // (generation guards inside).
        _ = RestoreQueueAsync();
        RefreshLibraryView();
        UpdateTransport();
    }

    private void OnAppTitleBarLoaded(object sender,
                                     RoutedEventArgs e) =>
        UpdateTitleBarPadding();

    private void OnAppTitleBarSizeChanged(object sender,
                                          SizeChangedEventArgs e) =>
        UpdateTitleBarPadding();

    // Reserve exactly the caption-button area on each side of
    // the title text. Insets are physical pixels; XAML layout
    // is in effective pixels, hence the rasterization scale.
    private void UpdateTitleBarPadding()
    {
        if (AppTitleBar.XamlRoot == null) return;
        double scale = AppTitleBar.XamlRoot.RasterizationScale;
        if (scale <= 0) return;
        LeftPaddingColumn.Width =
            new GridLength(AppWindow.TitleBar.LeftInset / scale);
        RightPaddingColumn.Width =
            new GridLength(AppWindow.TitleBar.RightInset / scale);
    }

    private void OnMainWindowActivated(
        object sender, WindowActivatedEventArgs args)
    {
        string key = args.WindowActivationState ==
                WindowActivationState.Deactivated
            ? "WindowCaptionForegroundDisabled"
            : "WindowCaptionForeground";
        TitleBarTextBlock.Foreground =
            (Brush)Application.Current.Resources[key];
    }

    private async void OnOpenClicked(object sender, RoutedEventArgs e)
    {
        var picker = new FileOpenPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        foreach (string ext in AudioExtensions)
            picker.FileTypeFilter.Add(ext);
        IReadOnlyList<StorageFile> files = await picker.PickMultipleFilesAsync();
        await OpenFilesAsync(files);
    }

    // Shared by the file picker, drag-and-drop and file
    // activation (own and common formats)
    // (App.OnLaunched): replace library+queue with these files and
    // play the first. Compile-verified in CI only; activation on a
    // real Windows 11 install is checklist item B3 in
    // docs/PLAYER_OUTPUT.md.
    internal async Task OpenFilesAsync(IReadOnlyList<StorageFile> files)
    {
        if (files.Count == 0) return;
        // Latest library-defining action wins: if a folder scan or
        // another open superseded this one while metadata was being
        // read, discard the stale result instead of overwriting the
        // newer library (and queue) with it.
        int generation = ++_libraryGeneration;
        SetPlaylistTrackIntent(null);
        var entries = await ScanEntriesAsync(files, null, generation);
        if (generation != _libraryGeneration) return;
        _library.Clear();
        _library.AddRange(entries);
        _openGroup = null;
        RefreshLibraryView();
        _queue.Clear();
        _queue.AddRange(files);
        _playHistory.Clear();
        await PlayQueueItemAsync(0, recordHistory: false);
    }

    // Drag-and-drop onto the window (AllowDrop on the root grid
    // in MainWindow.xaml). Only storage items are accepted, and
    // only as a copy: the source files are never moved or
    // modified. Anything else (text, links, images dragged from
    // a browser) is refused here so the drag cursor says so
    // before the drop, not after.
    private void OnDragOver(object sender, DragEventArgs e)
    {
        if (!e.DataView.Contains(StandardDataFormats.StorageItems))
        {
            e.AcceptedOperation = DataPackageOperation.None;
            return;
        }
        e.AcceptedOperation = DataPackageOperation.Copy;
        e.DragUIOverride.Caption = "Play in FlitzSound";
        e.Handled = true;
    }

    // A drop opens exactly like the file picker: the supported
    // audio files (TransportLogic.IsSupportedAudioFileName over
    // the same AudioExtensions the picker filters to) replace
    // library+queue and the first plays, via OpenFilesAsync.
    // Dropped folders expand deep, sorted by path, as the
    // folder picker scans them. Unsupported files are counted
    // and reported, never silently swallowed; a drop with no
    // supported audio at all leaves the queue and the playing
    // track untouched. The deferral keeps the drag data alive
    // across the awaits below.
    private async void OnDrop(object sender, DragEventArgs e)
    {
        DragOperationDeferral deferral = e.GetDeferral();
        try
        {
            if (!e.DataView.Contains(
                    StandardDataFormats.StorageItems))
                return;
            IReadOnlyList<IStorageItem> items =
                await e.DataView.GetStorageItemsAsync();
            var files = new List<StorageFile>();
            int ignored = 0;
            foreach (IStorageItem item in items)
            {
                if (item is StorageFile file)
                {
                    if (TransportLogic.IsSupportedAudioFileName(
                            file.Name, AudioExtensions))
                        files.Add(file);
                    else
                        ignored++;
                }
                else if (item is StorageFolder folder)
                {
                    try
                    {
                        var options = new QueryOptions(
                            CommonFileQuery.OrderByName,
                            AudioExtensions)
                        {
                            FolderDepth = FolderDepth.Deep,
                        };
                        IReadOnlyList<StorageFile> found =
                            await folder
                                .CreateFileQueryWithOptions(options)
                                .GetFilesAsync();
                        var sorted =
                            new List<StorageFile>(found);
                        sorted.Sort((a, b) => string.Compare(
                            a.Path, b.Path,
                            StringComparison.OrdinalIgnoreCase));
                        files.AddRange(sorted);
                    }
                    catch (Exception)
                    {
                        // One unreadable folder must not lose
                        // the rest of the drop; it counts as
                        // ignored and is reported below.
                        ignored++;
                    }
                }
                else
                {
                    ignored++;
                }
            }
            if (files.Count == 0)
            {
                StatusText.Text =
                    "No supported audio files in that drop; " +
                    "queue unchanged.";
                return;
            }
            int generationBefore = _libraryGeneration;
            await OpenFilesAsync(files);
            // Report the ignored count only if this drop is
            // still the latest library-defining action; a newer
            // open/scan owns the status line by then.
            if (ignored > 0 &&
                _libraryGeneration == generationBefore + 1)
                StatusText.Text +=
                    $" ({ignored} unsupported item" +
                    (ignored == 1 ? "" : "s") + " ignored.)";
        }
        finally
        {
            deferral.Complete();
        }
    }

    // Append picked files to the end of the queue. Every other
    // way in (Open, folder, row click, playlist, and on the
    // post-form-2 stack drag-and-drop/file activation) replaces
    // the queue, so there was no way to line up more music
    // without interrupting what is playing. Append-only: no
    // existing queue index moves, so the current track and the
    // preloaded next item stay valid untouched. The library is
    // deliberately not changed; these files join the queue
    // only, and the status line says so.
    private async void OnAddToQueueClicked(
        object sender, RoutedEventArgs e)
    {
        var picker = new FileOpenPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        foreach (string ext in AudioExtensions)
            picker.FileTypeFilter.Add(ext);
        IReadOnlyList<StorageFile> files =
            await picker.PickMultipleFilesAsync();
        if (files.Count == 0) return; // picker cancelled
        int firstAppended = _queue.Count;
        TransportLogic.QueueAppendOutcome outcome =
            TransportLogic.OnQueueAppend(
                _queueIndex, _queue.Count);
        _queue.AddRange(files);
        if (outcome ==
            TransportLogic.QueueAppendOutcome.AppendAndPlay)
        {
            // Nothing current (empty queue, or a stale index
            // from a replaced queue whose first track failed):
            // appended tracks would be unreachable, since Play
            // requires a current track and clicking a row
            // replaces the queue. Play the first appended
            // track; PlayQueueItemAsync sets the status line.
            await PlayQueueItemAsync(firstAppended);
            return;
        }
        StatusText.Text =
            $"Added {files.Count} file(s) to the end of " +
            $"the queue ({_queue.Count} tracks); " +
            "library unchanged.";
        UpdateTransport();
        // If an appended track became the effective next (the
        // current track was last), preload it so the advance
        // stays gapless; otherwise the preload guards (already
        // following / already in list) make this a no-op.
        StartPreloadNext(_generation);
    }

    // Insert picked files right after the current track.
    // Every other way in replaces the queue (Open, folder, row
    // click, playlist), and add-to-end only appends, so there
    // was no way to say "this one after the current track"
    // without destroying or waiting out the queue. Unlike an
    // append, an insert shifts every later queue index, so
    // the preloaded following item (whose PreparedTrack still
    // names its old index, and which gapless advance would
    // otherwise play before the inserted files) is evicted
    // from the rolling window and the generation bumped to
    // discard a preload still in flight; a fresh preload then
    // prepares the real next track. The kept-open previous
    // item and the current track sit at or before the insert
    // point, so their indices do not move. The library is
    // deliberately not changed; these files join the queue
    // only, and the status line says so. Wording is "queued
    // after the current track", not "will play next": on the
    // post-form-2 stack shuffle/repeat-one can legitimately
    // reorder what actually plays next.
    private async void OnPlayNextClicked(
        object sender, RoutedEventArgs e)
    {
        var picker = new FileOpenPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        foreach (string ext in AudioExtensions)
            picker.FileTypeFilter.Add(ext);
        IReadOnlyList<StorageFile> files =
            await picker.PickMultipleFilesAsync();
        if (files.Count == 0) return; // picker cancelled
        int? insertAt = TransportLogic.PlayNextInsertIndex(
            _queueIndex, _queue.Count);
        if (insertAt == null)
        {
            // Nothing current (empty queue, or a stale index
            // from a replaced queue): there is no track to
            // follow, and inserted files would be unreachable
            // since Play requires a current track. Append and
            // play the first picked file instead;
            // PlayQueueItemAsync sets the status line.
            int firstAppended = _queue.Count;
            _queue.AddRange(files);
            await PlayQueueItemAsync(firstAppended);
            return;
        }
        _queue.InsertRange(insertAt.Value, files);
        if (_playbackList != null)
        {
            int position = -1;
            for (int i = 0; i < _listTracks.Count; i++)
                if (ReferenceEquals(
                        _listTracks[i].Item,
                        _playbackList.CurrentItem))
                    position = i;
            while (position >= 0 &&
                   _listTracks.Count > position + 1)
            {
                _playbackList.Items.RemoveAt(
                    _listTracks.Count - 1);
                _listTracks.RemoveAt(_listTracks.Count - 1);
            }
        }
        ++_generation;
        StatusText.Text =
            $"Queued {files.Count} file(s) after the " +
            $"current track ({_queue.Count} tracks); " +
            "library unchanged.";
        UpdateTransport();
        StartPreloadNext(_generation);
    }

    private async void OnOpenFolderClicked(object sender, RoutedEventArgs e)
    {
        var picker = new FolderPicker();
        InitializeWithWindow.Initialize(picker, WindowNative.GetWindowHandle(this));
        picker.SuggestedStartLocation = PickerLocationId.MusicLibrary;
        picker.FileTypeFilter.Add("*");
        StorageFolder? folder = await picker.PickSingleFolderAsync();
        if (folder == null) return;
        int generation = ++_libraryGeneration;
        SetPlaylistTrackIntent(null);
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
            if (generation != _libraryGeneration) return;
            var sorted = new List<StorageFile>(files);
            sorted.Sort((a, b) => string.Compare(
                a.Path, b.Path, StringComparison.OrdinalIgnoreCase));
            var entries = await ScanEntriesAsync(sorted, folder.Name, generation);
            if (generation != _libraryGeneration) return;
            _library.Clear();
            _library.AddRange(entries);
            _openGroup = null;
            RefreshLibraryView();
            StatusText.Text = _library.Count == 0
                ? $"No audio files found in {folder.Name}."
                : $"{_library.Count} audio files in {folder.Name}. Click one to play.";
        }
        catch (Exception ex)
        {
            // A superseded scan must not clobber the newer action's
            // status line with its own failure.
            if (generation == _libraryGeneration)
                StatusText.Text = $"Could not scan {folder.Name}: {ex.Message}";
        }
    }

    // Reads display metadata for library entries: .fls tags from
    // the header only (never the whole file), shell music
    // properties for common formats. Per-file failures keep the
    // filename title; grouping then shows Unknown artist/album
    // honestly rather than guessing.
    private async Task<List<LibraryEntry>> ScanEntriesAsync(
        IReadOnlyList<StorageFile> files, string? progressLabel,
        int generation)
    {
        var entries = new List<LibraryEntry>(files.Count);
        for (int i = 0; i < files.Count; i++)
        {
            // Superseded: stop reading metadata nobody will show;
            // the caller discards the partial result.
            if (generation != _libraryGeneration) return entries;
            StorageFile file = files[i];
            string title = Path.GetFileNameWithoutExtension(file.Name);
            string artist = "", album = "", albumArtist = "";
            int trackNumber = 0, discNumber = 0;
            try
            {
                if (file.Name.EndsWith(".fls", StringComparison.OrdinalIgnoreCase) ||
                    file.Name.EndsWith(".flsound", StringComparison.OrdinalIgnoreCase))
                {
                    byte[]? header = await ReadFlitzHeaderAsync(file);
                    if (header != null)
                    {
                        FlitzTags tags = FlitzTags.Parse(
                            FlitzSoundNative.ReadAllTags(header), title);
                        title = tags.Title;
                        artist = tags.Artist;
                        album = tags.Album;
                        albumArtist = tags.AlbumArtist;
                        trackNumber = tags.TrackNumber;
                        discNumber = tags.DiscNumber;
                    }
                }
                else
                {
                    var props = await file.Properties.GetMusicPropertiesAsync();
                    if (!string.IsNullOrWhiteSpace(props.Title))
                        title = props.Title;
                    artist = props.Artist ?? "";
                    album = props.Album ?? "";
                    albumArtist = props.AlbumArtist ?? "";
                    trackNumber = (int)props.TrackNumber;
                }
            }
            catch
            {
                // Metadata must never block the library; filename
                // title and Unknown grouping remain.
            }
            entries.Add(new LibraryEntry(
                file, title, artist, album, albumArtist,
                trackNumber, discNumber));
            if (progressLabel != null &&
                generation == _libraryGeneration && (i + 1) % 200 == 0)
                StatusText.Text =
                    $"Scanning {progressLabel}… {i + 1} of {files.Count}";
        }
        return entries;
    }

    // .fls header (tags/picture/seek table) without reading audio:
    // 24-byte prefix carries the header length at offset 20.
    private static async Task<byte[]?> ReadFlitzHeaderAsync(StorageFile file)
    {
        using Stream stream = await file.OpenStreamForReadAsync();
        var prefix = new byte[24];
        if (await stream.ReadAsync(prefix, 0, prefix.Length) < prefix.Length)
            return null;
        uint headerLength = BitConverter.ToUInt32(prefix, 20);
        if (headerLength < prefix.Length || headerLength > 16 * 1024 * 1024)
            return null;
        var header = new byte[headerLength];
        prefix.CopyTo(header, 0);
        int offset = prefix.Length;
        while (offset < header.Length)
        {
            int read = await stream.ReadAsync(
                header, offset, header.Length - offset);
            if (read == 0) return null;
            offset += read;
        }
        return header;
    }

    private void OnNavSelectionChanged(
        NavigationView sender, NavigationViewSelectionChangedEventArgs args)
    {
        if (args.SelectedItem is not NavigationViewItem item) return;
        _view = (item.Tag as string) switch
        {
            "Albums" => LibraryView.Albums,
            "Artists" => LibraryView.Artists,
            "Playlists" => LibraryView.Playlists,
            "Queue" => LibraryView.Queue,
            _ => LibraryView.Library,
        };
        _openGroup = null;
        _openPlaylistIndex = -1;
        RefreshLibraryView();
    }

    private void OnBackClicked(object sender, RoutedEventArgs e)
    {
        _openGroup = null;
        _openPlaylistIndex = -1;
        RefreshLibraryView();
    }

    private void OnSearchTextChanged(
        object sender, TextChangedEventArgs e)
    {
        _searchQuery = SearchBox.Text;
        // An open group came from the previous filter; close it
        // so the list always shows the current search.
        _openGroup = null;
        RefreshLibraryView();
    }

    private void OnClearSearchClicked(object sender, RoutedEventArgs e)
    {
        // Clearing the text fires OnSearchTextChanged, which
        // refreshes with the full library.
        SearchBox.Text = "";
    }

    // Rebuilds the list for the current view. Display strings and
    // the parallel entry/group lists are rebuilt together so a
    // selection index always maps to what the user sees.
    private void OnSortSelectionChanged(
        object sender, SelectionChangedEventArgs e)
    {
        // Selection can fire during InitializeComponent, before
        // LibraryList exists; RefreshLibraryView guards that,
        // and sorting a still-empty library is a no-op. Read the
        // index from the sender: the named field may not be
        // assigned yet at that point.
        _trackSort = ((ComboBox)sender).SelectedIndex switch
        {
            1 => TrackSortOrder.Artist,
            2 => TrackSortOrder.Album,
            _ => TrackSortOrder.Title,
        };
        List<LibraryEntry> sorted =
            LibraryGrouping.Sorted(_library, _trackSort);
        _library.Clear();
        _library.AddRange(sorted);
        RefreshLibraryView();
    }

    private bool IsPlaylistTrackView() =>
        (_view == LibraryView.Library && _openGroup == null) ||
        (_openGroup != null &&
            (_view is LibraryView.Albums or LibraryView.Artists));

    private void SetPlaylistTrackIntent(PlaylistTrackIntent<LibraryEntry>? intent)
    {
        _playlistTrackIntent = intent;
        if (AddToPlaylistButton == null || AddToPlaylistLabel == null)
            return;
        LibraryEntry? entry = intent?.Track;
        AddToPlaylistButton.IsEnabled = entry != null && PlaylistMutationsReady;
        AddToPlaylistLabel.Text = entry == null
            ? "Add clicked track to playlist\u2026"
            : $"Add \"{entry.DisplayTitle}\" to playlist\u2026";
        ToolTipService.SetToolTip(AddToPlaylistButton, entry == null
            ? "Click a library track to add it to a playlist"
            : $"Choose a playlist for \"{entry.DisplayTitle}\"");
    }

    private void RefreshLibraryView()
    {
        SetPlaylistTrackIntent(null);
        // NavigationView selection can fire during InitializeComponent,
        // before the named content elements exist.
        if (LibraryList == null || BackButton == null ||
            SearchBox == null || SearchCountText == null ||
            RenamePlaylistButton == null || AddToPlaylistButton == null ||
            AddToPlaylistLabel == null || NewPlaylistButton == null ||
            MovePlaylistButton == null || ReorderTracksButton == null ||
            DuplicatePlaylistButton == null || DeletePlaylistButton == null ||
            ClearSearchButton == null ||
            ViewTitleText == null)
            return;
        var items = new List<string>();
        RenamePlaylistButton.Visibility =
            _view == LibraryView.Playlists && _openGroup == null
                ? Visibility.Visible : Visibility.Collapsed;
        _displayedGroups = new List<LibraryGroup>();
        _displayedTracks = new List<LibraryEntry>();
        if (_openPlaylistIndex >= _playlists.Count)
            _openPlaylistIndex = -1;
        BackButton.Visibility =
            _openGroup != null || _openPlaylistIndex >= 0
                ? Visibility.Visible : Visibility.Collapsed;
        NewPlaylistButton.Visibility =
            _view == LibraryView.Playlists && _openGroup == null &&
            _openPlaylistIndex < 0
                ? Visibility.Visible : Visibility.Collapsed;
        if (QueuePlayButton != null && QueueRemoveButton != null)
        {
            Visibility queueButtons =
                _view == LibraryView.Queue && _openGroup == null
                    ? Visibility.Visible : Visibility.Collapsed;
            QueuePlayButton.Visibility = queueButtons;
            QueueRemoveButton.Visibility = queueButtons;
        }
        MovePlaylistButton.Visibility = NewPlaylistButton.Visibility;
        ReorderTracksButton.Visibility = NewPlaylistButton.Visibility;
        DuplicatePlaylistButton.Visibility = NewPlaylistButton.Visibility;
        UpdatePlaylistMutationControls();
        DeletePlaylistButton.Visibility = NewPlaylistButton.Visibility;
        List<LibraryEntry> filtered =
            LibraryGrouping.Search(_library, _searchQuery);
        bool searching = !string.IsNullOrWhiteSpace(_searchQuery);
        ClearSearchButton.Visibility = searching
            ? Visibility.Visible : Visibility.Collapsed;
        SearchCountText.Visibility = searching
            ? Visibility.Visible : Visibility.Collapsed;
        SearchCountText.Text = searching
            ? $"{filtered.Count} of {_library.Count} tracks match"
            : "";

        if (_openGroup != null)
        {
            ViewTitleText.Text = $"{_openGroup.Title} — {_openGroup.Subtitle}";
            _displayedTracks = new List<LibraryEntry>(_openGroup.Tracks);
            foreach (LibraryEntry entry in _displayedTracks)
            {
                string number = entry.TrackNumber > 0
                    ? $"{entry.TrackNumber}. " : "";
                items.Add(
                    $"{number}{entry.DisplayTitle} — {entry.DisplayArtist}");
            }
        }
        else if (_view == LibraryView.Playlists &&
                 _openPlaylistIndex >= 0)
        {
            Playlist playlist = _playlists[_openPlaylistIndex];
            ViewTitleText.Text = playlist.Paths.Count == 0
                ? $"{playlist.Name} (empty)"
                : $"{playlist.Name} ({playlist.Paths.Count} tracks)";
            _playlistViewPaths = new List<string>(playlist.Paths);
            // Row labels use the library entry's title/artist
            // when the path is in the loaded library (one path
            // lookup for the whole rebuild, first entry wins),
            // else the filename the playlist actually holds:
            // playlist paths need not be in the library, and
            // nothing is guessed beyond the filename.
            var libraryByPath =
                new Dictionary<string, string>(
                    StringComparer.OrdinalIgnoreCase);
            foreach (LibraryEntry entry in _library)
                if (!string.IsNullOrEmpty(entry.File.Path) &&
                    !libraryByPath.ContainsKey(entry.File.Path))
                    libraryByPath[entry.File.Path] =
                        $"{entry.DisplayTitle} — {entry.DisplayArtist}";
            for (int i = 0; i < playlist.Paths.Count; i++)
            {
                string path = playlist.Paths[i];
                string label;
                if (!string.IsNullOrEmpty(path) &&
                    libraryByPath.TryGetValue(path, out string? tagged))
                {
                    label = tagged;
                }
                else
                {
                    string fileName = Path.GetFileName(path);
                    label = !string.IsNullOrEmpty(fileName)
                        ? fileName
                        : string.IsNullOrEmpty(path)
                            ? "(no path)" : path;
                }
                items.Add($"{i + 1}. {label}");
            }
        }
        else
        {
            switch (_view)
            {
                case LibraryView.Albums:
                    ViewTitleText.Text = "Albums";
                    _displayedGroups = LibraryGrouping.Albums(filtered);
                    foreach (LibraryGroup group in _displayedGroups)
                        items.Add(
                            $"{group.Title} — {group.Subtitle} " +
                            $"({group.Tracks.Count} tracks)");
                    break;
                case LibraryView.Artists:
                    ViewTitleText.Text = "Artists";
                    _displayedGroups = LibraryGrouping.Artists(filtered);
                    foreach (LibraryGroup group in _displayedGroups)
                        items.Add($"{group.Title} ({group.Subtitle})");
                    break;
                case LibraryView.Playlists:
                    ViewTitleText.Text = "Playlists";
                    foreach (Playlist playlist in _playlists)
                        items.Add(
                            $"{playlist.Name} ({playlist.Paths.Count} tracks)");
                    break;
                case LibraryView.Queue:
                    // In queue (timeline) order, current marked;
                    // under shuffle the actual next track can
                    // differ, so the title does not promise play
                    // order. Selecting a row only selects it (see
                    // OnLibrarySelectionChanged): Play/Remove act
                    // on the selection, unlike the library views
                    // where a click replaces the queue and plays.
                    ViewTitleText.Text = _queue.Count == 0
                        ? "Queue (empty)"
                        : "Queue \u2014 in queue order";
                    _queueViewSnapshot =
                        new List<StorageFile>(_queue);
                    _queueViewCurrentIndex = _queueIndex;
                    // One path lookup for the whole rebuild,
                    // not a library scan per row.
                    var libraryByPath =
                        new Dictionary<string, string>(
                            StringComparer.OrdinalIgnoreCase);
                    foreach (LibraryEntry entry in _library)
                        if (!string.IsNullOrEmpty(entry.File.Path) &&
                            !libraryByPath.ContainsKey(entry.File.Path))
                            libraryByPath[entry.File.Path] =
                                $"{entry.DisplayTitle} \u2014 {entry.DisplayArtist}";
                    for (int i = 0; i < _queue.Count; i++)
                        items.Add(
                            TransportLogic.QueueRowPrefix(
                                i, _queueIndex) +
                            QueueDisplayName(
                                _queue[i], libraryByPath));
                    break;
                default:
                    ViewTitleText.Text = "Library";
                    _displayedTracks = new List<LibraryEntry>(filtered);
                    foreach (LibraryEntry entry in _displayedTracks)
                        items.Add(
                            $"{entry.DisplayTitle} — {entry.DisplayArtist}");
                    break;
            }
        }
        _refreshingList = true;
        LibraryList.ItemsSource = items;
        LibraryList.SelectedIndex = -1;
        _refreshingList = false;
        // Play/Remove/Delete act on the open playlist and its
        // selected track row, so they show only inside it.
        // The list-view Delete playlist button follows
        // NewPlaylistButton above and is list-only: inside an
        // open playlist the list selection is a track row,
        // not a playlist row, so it must not read it.
        if (PlaylistPlayButton != null &&
            PlaylistRemoveTrackButton != null &&
            PlaylistDeleteButton != null)
        {
            Visibility playlistButtons =
                _view == LibraryView.Playlists &&
                _openGroup == null && _openPlaylistIndex >= 0
                    ? Visibility.Visible : Visibility.Collapsed;
            PlaylistPlayButton.Visibility = playlistButtons;
            PlaylistRemoveTrackButton.Visibility =
                playlistButtons;
            PlaylistDeleteButton.Visibility = playlistButtons;
        }
    }

    private async void OnLibrarySelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_refreshingList || LibraryList == null) return;
        int index = LibraryList.SelectedIndex;
        if (index < 0)
        {
            SetPlaylistTrackIntent(null);
            return;
        }
        if (!IsPlaylistTrackView())
            SetPlaylistTrackIntent(null);
        if (_openGroup == null &&
            _view is LibraryView.Albums or LibraryView.Artists)
        {
            if (index >= _displayedGroups.Count) return;
            _openGroup = _displayedGroups[index];
            RefreshLibraryView();
            return;
        }
        if (_openGroup == null && _view == LibraryView.Queue)
            return; // selection only; Play/Remove buttons act
        if (_openGroup == null && _view == LibraryView.Playlists &&
            _openPlaylistIndex >= 0)
            return; // selection only; Play/Remove/Delete act
        if (_openGroup == null && _view == LibraryView.Playlists)
        {
            if (index >= _playlists.Count) return;
            _openPlaylistIndex = index;
            RefreshLibraryView();
            StatusText.Text = _playlists[index].Paths.Count == 0
                ? "This playlist is empty."
                : "Select a track to remove it, or Play playlist.";
            return;
        }
        // SelectionChanged fires only when the selection changes,
        // so leaving this row selected makes re-clicking it a
        // no-op: no restart of the playing track (there is no seek
        // bar), no
        // replay after the queue ends, and no retry after a
        // prepare failure. Clear the selection, guarded so the
        // clear does not re-enter this handler, so the next click
        // on the same row is a fresh selection. Playlist rows
        // above keep their selection: Delete playlist reads it.
        // Capture the exact clicked row before the guarded clear. The
        // playlist action does not depend on SelectedIndex after this.
        SetPlaylistTrackIntent(IsPlaylistTrackView()
            ? PlaylistCodec.CaptureTrackIntent(
                _displayedTracks, index, _libraryGeneration)
            : null);
        _refreshingList = true;
        LibraryList.SelectedIndex = -1;
        _refreshingList = false;
        if (index >= _displayedTracks.Count) return;
        // The displayed list (library, album or artist) becomes the
        // queue starting at the clicked track, so Next/Previous and
        // gapless auto-advance walk exactly what the user sees.
        _queue.Clear();
        foreach (LibraryEntry entry in _displayedTracks)
            _queue.Add(entry.File);
        _playHistory.Clear();
        await PlayQueueItemAsync(index, recordHistory: false);
    }

    // Latest explicit play intent wins over a playlist still
    // resolving its paths (see PlayPlaylistAsync). Kept separate
    // from _generation, which also guards preloads: claiming a
    // playlist must not discard the current track's preloaded
    // next item, and the automatic end-of-queue advance must not
    // cancel a playlist the user just clicked.
    private int _playIntentGeneration;

    private async Task PlayPlaylistAsync(Playlist playlist)
    {
        // Resolving every path is a sequential await per track, so
        // a large playlist (or slow/unavailable paths) takes long
        // enough for a newer explicit action -- another playlist,
        // a library click, Next/Previous, opening files -- to
        // start and finish first. Without a claim, this load then
        // overwrote the queue and status and started playing,
        // silently undoing that later action; whichever playlist
        // finished last won, not whichever was clicked last.
        int intent = ++_playIntentGeneration;
        var files = new List<StorageFile>();
        int missing = 0;
        foreach (string path in playlist.Paths)
        {
            if (intent != _playIntentGeneration) return; // superseded
            try
            {
                files.Add(await StorageFile.GetFileFromPathAsync(path));
            }
            catch
            {
                // Moved/deleted, or outside the packaged app's
                // access: count it and say so, never silently drop.
                missing++;
            }
        }
        // Superseded while resolving the last path: neither the
        // queue nor the status line is ours to overwrite now.
        if (intent != _playIntentGeneration) return;
        if (files.Count == 0)
        {
            StatusText.Text =
                $"Playlist \"{playlist.Name}\": no tracks could be opened " +
                $"({missing} missing or inaccessible).";
            return;
        }
        _queue.Clear();
        _queue.AddRange(files);
        _playHistory.Clear();
        StatusText.Text = missing == 0
            ? $"Playing playlist \"{playlist.Name}\""
            : $"Playing playlist \"{playlist.Name}\" " +
              $"({missing} track(s) missing or inaccessible)";
        await PlayQueueItemAsync(0, recordHistory: false);
    }

    // Display name for a queue row: the library entry's tags
    // when the file is in the library (same object, or same
    // non-empty path for a playlist-resolved copy), else the
    // filename the queue actually holds. Queued files need not
    // be in the library (play-next/add/playlist), and nothing
    // is guessed beyond the filename.
    private string QueueDisplayName(
        StorageFile file,
        Dictionary<string, string>? libraryByPath = null)
    {
        if (libraryByPath != null &&
            !string.IsNullOrEmpty(file.Path) &&
            libraryByPath.TryGetValue(file.Path, out string? label))
            return label;
        foreach (LibraryEntry entry in _library)
        {
            if (ReferenceEquals(entry.File, file) ||
                (libraryByPath == null &&
                 !string.IsNullOrEmpty(file.Path) &&
                 string.Equals(entry.File.Path, file.Path,
                     StringComparison.OrdinalIgnoreCase)))
                return $"{entry.DisplayTitle} \u2014 {entry.DisplayArtist}";
        }
        string name = Path.GetFileNameWithoutExtension(file.Name);
        return string.IsNullOrWhiteSpace(name) ? file.Name : name;
    }

    // The selected queue row, re-checked against the live
    // queue: -1 (with the view rebuilt and a status line) when
    // nothing is selected or the queue changed since the rows
    // were built, so Play/Remove never act on a shifted index.
    private int SelectedQueueIndex(string action)
    {
        int index = LibraryList.SelectedIndex;
        if (index < 0 || index >= _queue.Count)
        {
            StatusText.Text = "Select a queue track first.";
            return -1;
        }
        if (index >= _queueViewSnapshot.Count ||
            !ReferenceEquals(_queueViewSnapshot[index], _queue[index]))
        {
            RefreshLibraryView();
            StatusText.Text =
                $"Queue changed; that track was not {action}. " +
                "Select it again.";
            return -1;
        }
        return index;
    }

    private async void OnQueuePlayClicked(
        object sender, RoutedEventArgs e)
    {
        int index = SelectedQueueIndex("played");
        if (index < 0) return;
        // Jump within the existing queue; it is not replaced
        // (unlike a library row click). Selecting the current
        // track restarts it.
        await PlayQueueItemAsync(index);
    }

    private void OnQueueRemoveClicked(
        object sender, RoutedEventArgs e)
    {
        int index = SelectedQueueIndex("removed");
        if (index < 0) return;
        if (!TransportLogic.CanRemoveFromQueue(
                index, _queueIndex, _queue.Count))
        {
            // Only tracks after the current one: removing the
            // current or an earlier track would shift the
            // current index and stale every prepared item.
            StatusText.Text =
                "Only tracks after the current track can be " +
                "removed from the queue.";
            return;
        }
        string name = QueueDisplayName(_queue[index]);
        bool hadCurrent =
            TransportLogic.HasCurrent(_queueIndex, _queue.Count);
        _queue.RemoveAt(index);
        if (hadCurrent)
        {
            // The preloaded following item may be the removed
            // track (or, under shuffle/repeat on the stack, any
            // later pick): evict every non-current following
            // item, discard a preload in flight, and prepare
            // the real next track. Previous/current indices do
            // not move, since only a later track was removed.
            if (_playbackList != null)
            {
                int position = -1;
                for (int i = 0; i < _listTracks.Count; i++)
                    if (ReferenceEquals(
                            _listTracks[i].Item,
                            _playbackList.CurrentItem))
                        position = i;
                while (position >= 0 &&
                       _listTracks.Count > position + 1)
                {
                    _playbackList.Items.RemoveAt(
                        _listTracks.Count - 1);
                    _listTracks.RemoveAt(_listTracks.Count - 1);
                }
            }
            ++_generation;
            StartPreloadNext(_generation);
        }
        RefreshLibraryView();
        StatusText.Text =
            $"Removed \"{name}\" from the queue " +
            $"({_queue.Count} tracks).";
        UpdateTransport();
    }

    private async void OnPlaylistPlayClicked(
        object sender, RoutedEventArgs e)
    {
        if (_view != LibraryView.Playlists || _openGroup != null ||
            _openPlaylistIndex < 0 ||
            _openPlaylistIndex >= _playlists.Count)
        {
            StatusText.Text = "Open a playlist first.";
            return;
        }
        await PlayPlaylistAsync(_playlists[_openPlaylistIndex]);
    }

    private async void OnPlaylistRemoveTrackClicked(
        object sender, RoutedEventArgs e)
    {
        if (_playlistWindowClosed) return;
        if (_view != LibraryView.Playlists || _openGroup != null ||
            _openPlaylistIndex < 0 ||
            _openPlaylistIndex >= _playlists.Count)
        {
            StatusText.Text = "Open a playlist first.";
            return;
        }
        if (!CanStartPlaylistMutation()) return;
        try
        {
            int index = LibraryList.SelectedIndex;
            if (index < 0 || index >= _playlistViewPaths.Count)
            {
                StatusText.Text = "Select a playlist track first.";
                return;
            }
            int playlistIndex = _openPlaylistIndex;
            Playlist playlist = _playlists[playlistIndex];
            // The displayed position is still the exact occurrence to remove.
            if (index >= playlist.Paths.Count ||
                playlist.Paths[index] != _playlistViewPaths[index])
            {
                StatusText.Text = "Playlist changed; that track was not removed. Select it again.";
                RefreshLibraryView();
                return;
            }
            Playlist? updated = PlaylistCodec.RemoveTrackAt(playlist, index);
            if (updated == null)
            {
                StatusText.Text = "Playlist changed; that track was not removed. Select it again.";
                RefreshLibraryView();
                return;
            }
            string removedPath = _playlistViewPaths[index];
            string? removed = Path.GetFileName(removedPath);
            if (string.IsNullOrEmpty(removed))
                removed = string.IsNullOrEmpty(removedPath) ? "(no path)" : removedPath;
            var candidate = new List<Playlist>(_playlists);
            candidate[playlistIndex] = updated;
            if (!await CommitPlaylistCandidateAsync(candidate, playlist, updated)) return;
            StatusText.Text = $"Removed \"{removed}\" from \"{playlist.Name}\".";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist removal could not be completed.";
        }
    }

    private async void OnPlaylistDeleteClicked(
        object sender, RoutedEventArgs e)
    {
        if (_playlistWindowClosed) return;
        if (_view != LibraryView.Playlists || _openGroup != null ||
            _openPlaylistIndex < 0)
        {
            StatusText.Text = "Open a playlist first.";
            return;
        }
        if (!CanStartPlaylistMutation()) return;
        try
        {
            int index = _openPlaylistIndex;
            if (index >= _playlists.Count)
            {
                _openPlaylistIndex = -1;
                RefreshLibraryView();
                StatusText.Text = "That playlist is no longer there.";
                return;
            }
            string name = _playlists[index].Name;
            var candidate = new List<Playlist>(_playlists);
            candidate.RemoveAt(index);
            if (!await CommitPlaylistCandidateAsync(candidate)) return;
            StatusText.Text = $"Deleted playlist \"{name}\".";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist deletion could not be completed.";
        }
    }

    private async void OnNewPlaylistClicked(object sender, RoutedEventArgs e)
    {
        if (_playlistWindowClosed) return;
        if (_view != LibraryView.Playlists || _openGroup != null || _openPlaylistIndex >= 0)
            return;
        if (!CanStartPlaylistMutation()) return;
        if (_library.Count == 0)
        {
            StatusText.Text = "Open a library folder first.";
            return;
        }
        try
        {
            // Complete bounded admission before allocating the new playlist paths.
            // File.Path is existing library metadata only; no track body is opened.
            var result = BoundedPlaylistSnapshot.CreateFromLibrary(
                _playlists, _library, entry => entry.File.Path);
            if (result.Kind == PlaylistLibraryCandidateKind.Empty)
            {
                StatusText.Text = "No playlist created: none of the library tracks has a file path to store.";
                return;
            }
            if (result.Kind != PlaylistLibraryCandidateKind.Ready || result.Rows is null)
            {
                StatusText.Text = "Library or playlist set changed or is too large to save safely. Nothing was created.";
                return;
            }
            if (!await CommitPlaylistCandidateAsync(result.Rows)) return;
            StatusText.Text = result.Skipped == 0
                ? $"Created playlist \"{result.Name}\" with {result.Stored} tracks."
                : $"Created playlist \"{result.Name}\" with {result.Stored} tracks ({result.Skipped} without a file path skipped).";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist creation could not be completed.";
        }
    }

    // Playlists only ever get auto-generated names
    // ("Playlist N"), with no way to rename one. The dialog
    // chooses the playlist explicitly instead of reading the
    // list selection: selecting a playlist row plays/opens it
    // and the refresh clears the selection, so a selection-
    // based rename could never be reached. The reference snapshot
    // is rechecked after the dialog, so a playlist changed
    // meanwhile is never silently renamed instead.
    private async void OnRenamePlaylistClicked(
        object sender, RoutedEventArgs e)
    {
        if (_playlistMutationDialogActive || LibraryList == null || StatusText == null ||
            _view != LibraryView.Playlists || _openGroup != null || !CanStartPlaylistMutation())
            return;
        _playlistMutationDialogActive = true;
        UpdatePlaylistMutationControls();
        try
        {
            if (_playlists.Count == 0)
            {
                StatusText.Text = "No playlist to rename yet.";
                return;
            }
            var snapshot = new List<Playlist>(_playlists);
            var names = new List<string>();
            foreach (Playlist playlist in snapshot)
                names.Add(playlist.Name);
            // An open playlist names the intended default; its selected track
            // index is not a playlist index. The chooser always shows the list.
            int selected = _openPlaylistIndex;
            var list = new ListView
            {
                ItemsSource = names,
                SelectedIndex = selected >= 0 &&
                    selected < names.Count ? selected : 0,
                MaxHeight = 240,
            };
            var box = new TextBox
            {
                Text = names[list.SelectedIndex],
                Header = "New name",
            };
            list.SelectionChanged += (_, _) =>
            {
                if (list.SelectedIndex >= 0 && list.SelectedIndex < names.Count)
                    box.Text = names[list.SelectedIndex];
            };
            var panel = new StackPanel { Spacing = 12 };
            panel.Children.Add(list);
            panel.Children.Add(box);
            var dialog = new ContentDialog
            {
                Title = "Rename playlist",
                Content = panel,
                PrimaryButtonText = "Rename",
                CloseButtonText = "Cancel",
                DefaultButton = ContentDialogButton.Primary,
                XamlRoot = LibraryList.XamlRoot,
            };
            ContentDialogResult result;
            try { result = await dialog.ShowAsync(); }
            catch (Exception)
            {
                if (!_playlistWindowClosed) StatusText.Text = "Could not open the rename chooser.";
                return;
            }
            if (_playlistWindowClosed) return;
            if (result != ContentDialogResult.Primary)
                return;
            int index = list.SelectedIndex;
            if (_view != LibraryView.Playlists || _openGroup != null ||
                index < 0 || index >= snapshot.Count ||
                !PlaylistCodec.SamePlaylistSnapshot(_playlists, snapshot))
            {
                StatusText.Text =
                    "That playlist no longer exists; " +
                    "it was not renamed.";
                return;
            }
            var outcome = PlaylistCodec.RenamePlaylist(
                _playlists, index, box.Text);
            if (outcome == null)
            {
                StatusText.Text =
                    "Playlist name cannot be empty.";
                return;
            }
            if (!outcome.Value.Renamed)
            {
                StatusText.Text =
                    $"\"{box.Text.Trim()}\" is already the " +
                    "name of a playlist.";
                return;
            }
            var candidate = outcome.Value.Playlists;
            Playlist renamed = candidate[index];
            string name = renamed.Name;
            if (!await CommitPlaylistCandidateAsync(candidate, snapshot[index], renamed)) return;
            StatusText.Text = $"Renamed playlist to \"{name}\".";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist rename could not be completed.";
        }
        finally
        {
            _playlistMutationDialogActive = false;
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }


    // Move one explicitly chosen playlist in the top-level list. The chooser
    // names its rows by ordinal and size, but mutation uses the reference
    // snapshot rather than a name or the selection cleared by view refresh.
    private async void OnMovePlaylistClicked(
        object sender, RoutedEventArgs e)
    {
        if (_playlistMutationDialogActive || LibraryList == null || StatusText == null ||
            _view != LibraryView.Playlists || _openGroup != null ||
            _openPlaylistIndex >= 0 || !CanStartPlaylistMutation())
            return;
        _playlistMutationDialogActive = true;
        UpdatePlaylistMutationControls();
        try
        {
            if (_playlists.Count < 2)
            {
                StatusText.Text = "At least two playlists are needed to move.";
                return;
            }
            var prepared = PlaylistCodec.PrepareMovePlaylistChooser(_playlists);
            if (prepared == null)
            {
                StatusText.Text =
                    "Playlists changed or are too large to show safely; nothing was moved.";
                return;
            }
            var chooser = prepared.Value;
            var snapshot = chooser.Snapshot;
            var choices = chooser.Choices;
            int selected = LibraryList.SelectedIndex;
            var list = new ListView
            {
                ItemsSource = choices,
                SelectedIndex = selected >= 0 &&
                    selected < snapshot.Count ? selected : 0,
                MaxHeight = 240,
            };
            var dialog = new ContentDialog
            {
                Title = "Move playlist",
                Content = list,
                PrimaryButtonText = "Move up",
                SecondaryButtonText = "Move down",
                CloseButtonText = "Cancel",
                XamlRoot = LibraryList.XamlRoot,
            };
            ContentDialogResult result;
            try { result = await dialog.ShowAsync(); }
            catch (Exception)
            {
                if (!_playlistWindowClosed) StatusText.Text = "Could not open the move chooser.";
                return;
            }
            if (_playlistWindowClosed) return;
            if (result != ContentDialogResult.Primary &&
                result != ContentDialogResult.Secondary)
                return;
            if (_view != LibraryView.Playlists || _openGroup != null ||
                _openPlaylistIndex >= 0)
            {
                StatusText.Text =
                    "Playlist view changed; nothing was moved.";
                return;
            }
            int delta = result == ContentDialogResult.Primary ? -1 : 1;
            int index = list.SelectedIndex;
            var outcome = PlaylistCodec.MovePlaylistFromChooser(
                _playlists, snapshot, chooser.PathCounts, index, delta);
            if (outcome == null)
            {
                StatusText.Text =
                    "Playlists changed or the choice is ambiguous; " +
                    "nothing was moved.";
                return;
            }
            string name = snapshot[index].Name;
            if (!outcome.Value.Moved)
            {
                StatusText.Text =
                    $"\"{name}\" is already " +
                    (delta < 0 ? "first." : "last.");
                return;
            }
            if (!await CommitPlaylistCandidateAsync(outcome.Value.Playlists)) return;
            StatusText.Text = $"Moved \"{name}\" " + (delta < 0 ? "up." : "down.");
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist move could not be completed.";
        }
        finally
        {
            _playlistMutationDialogActive = false;
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }

    // Two explicit modal choices: a playlist, then a track occurrence within
    // it. Both choices are tied to the same process owner's exact live snapshot.
    private async void OnReorderTracksClicked(object sender, RoutedEventArgs e)
    {
        if (_playlistMutationDialogActive || LibraryList == null || StatusText == null ||
            _view != LibraryView.Playlists || _openGroup != null ||
            _openPlaylistIndex >= 0 || !CanStartPlaylistMutation() ||
            _playlistStore is not PlaylistPersistenceOwner owner)
            return;
        var live = _playlists;
        long generation = _playlistGeneration;
        _playlistMutationDialogActive = true;
        UpdatePlaylistMutationControls();
        try
        {
            var menu = PlaylistTrackReorderChooser.Prepare(live);
            if (menu is null)
            {
                StatusText.Text = "No complete playlist chooser is available; nothing was moved.";
                return;
            }
            bool StillOwnsChoice() =>
                !_playlistWindowClosed && !_playlistCloseAwaiting &&
                _playlistMutationDialogActive && ReferenceEquals(owner, _playlistStore) &&
                ReferenceEquals(live, _playlists) && ReferenceEquals(live, owner.Rows) &&
                _playlistGeneration == generation && owner.Generation == generation &&
                owner.Writable && !owner.Busy && !owner.GracefulClosePending &&
                _view == LibraryView.Playlists && _openGroup == null &&
                _openPlaylistIndex < 0 && menu.Matches(live);

            if (!StillOwnsChoice()) return;
            var playlists = new ListView
            {
                ItemsSource = menu.PlaylistChoices,
                SelectedIndex = -1,
                MaxHeight = 240,
            };
            var playlistDialog = new ContentDialog
            {
                Title = "Choose a playlist",
                Content = playlists,
                PrimaryButtonText = "Choose",
                CloseButtonText = "Cancel",
                XamlRoot = LibraryList.XamlRoot,
            };
            ContentDialogResult choice;
            try { choice = await playlistDialog.ShowAsync(); }
            catch (Exception)
            {
                if (!_playlistWindowClosed) StatusText.Text = "Could not open the playlist chooser.";
                return;
            }
            if (_playlistWindowClosed || choice != ContentDialogResult.Primary) return;
            if (!StillOwnsChoice())
            {
                StatusText.Text = "Playlists changed; nothing was moved.";
                return;
            }
            var selected = menu.ChoosePlaylist(live, playlists.SelectedIndex);
            if (selected is null || selected.TrackChoices is null)
            {
                StatusText.Text = "Choose an unchanged playlist with at least two tracks and a complete track list.";
                return;
            }
            if (!StillOwnsChoice())
            {
                StatusText.Text = "Playlists changed; nothing was moved.";
                return;
            }
            // Do not open a second ContentDialog until the first has returned
            // and its synchronous close stack had a chance to unwind.
            await Task.Yield();
            if (!StillOwnsChoice())
            {
                if (!_playlistWindowClosed) StatusText.Text = "Playlists changed; nothing was moved.";
                return;
            }
            var tracks = new ListView
            {
                ItemsSource = selected.TrackChoices,
                SelectedIndex = -1,
                MaxHeight = 240,
            };
            var trackDialog = new ContentDialog
            {
                Title = "Move one track",
                Content = tracks,
                PrimaryButtonText = "Move up",
                SecondaryButtonText = "Move down",
                CloseButtonText = "Cancel",
                XamlRoot = LibraryList.XamlRoot,
            };
            ContentDialogResult direction;
            try { direction = await trackDialog.ShowAsync(); }
            catch (Exception)
            {
                if (!_playlistWindowClosed) StatusText.Text = "Could not open the track chooser.";
                return;
            }
            if (_playlistWindowClosed ||
                (direction != ContentDialogResult.Primary && direction != ContentDialogResult.Secondary))
                return;
            if (!StillOwnsChoice())
            {
                StatusText.Text = "Playlists changed; nothing was moved.";
                return;
            }
            int delta = direction == ContentDialogResult.Primary ? -1 : 1;
            var result = selected.Move(live, tracks.SelectedIndex, delta);
            if (result is null || !StillOwnsChoice())
            {
                if (!_playlistWindowClosed) StatusText.Text = "Playlist choice is stale or ambiguous; nothing was moved.";
                return;
            }
            if (!result.Moved)
            {
                StatusText.Text = "Track order unchanged.";
                return;
            }
            if (!await CommitPlaylistCandidateAsync(result.Rows, result.Old, result.Replacement)) return;
            StatusText.Text = $"Moved one track in \"{result.Old.Name}\" " + (delta < 0 ? "up." : "down.");
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Track reordering could not be completed.";
        }
        finally
        {
            _playlistMutationDialogActive = false;
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }

    // Duplicate the explicitly chosen ordinal row; no default selection and
    // no mutation until the recovery-aware process owner confirms the save.
    private async void OnDuplicatePlaylistClicked(object sender, RoutedEventArgs e)
    {
        if (_playlistMutationDialogActive || LibraryList == null || StatusText == null ||
            _view != LibraryView.Playlists || _openGroup != null ||
            _openPlaylistIndex >= 0 || !CanStartPlaylistMutation() ||
            _playlistStore is not PlaylistPersistenceOwner owner)
            return;
        var live = _playlists;
        long generation = _playlistGeneration;
        _playlistMutationDialogActive = true;
        UpdatePlaylistMutationControls();
        try
        {
            var menu = PlaylistDuplicateChooser.Prepare(live);
            if (menu is null)
            {
                StatusText.Text = "No complete playlist chooser is available; nothing was duplicated.";
                return;
            }
            bool StillOwnsChoice() =>
                !_playlistWindowClosed && !_playlistCloseAwaiting &&
                _playlistMutationDialogActive && ReferenceEquals(owner, _playlistStore) &&
                ReferenceEquals(live, _playlists) && ReferenceEquals(live, owner.Rows) &&
                _playlistGeneration == generation && owner.Generation == generation &&
                owner.Writable && !owner.Busy && !owner.GracefulClosePending &&
                _view == LibraryView.Playlists && _openGroup == null &&
                _openPlaylistIndex < 0 && menu.Matches(live);

            if (!StillOwnsChoice()) return;
            var playlists = new ListView
            {
                ItemsSource = menu.Choices,
                SelectedIndex = -1,
                MaxHeight = 240,
            };
            var dialog = new ContentDialog
            {
                Title = "Duplicate playlist",
                Content = playlists,
                PrimaryButtonText = "Duplicate",
                CloseButtonText = "Cancel",
                XamlRoot = LibraryList.XamlRoot,
            };
            ContentDialogResult choice;
            try { choice = await dialog.ShowAsync(); }
            catch (Exception)
            {
                if (!_playlistWindowClosed) StatusText.Text = "Could not open the playlist chooser.";
                return;
            }
            if (_playlistWindowClosed || choice != ContentDialogResult.Primary) return;
            if (!StillOwnsChoice())
            {
                StatusText.Text = "Playlists changed; nothing was duplicated.";
                return;
            }
            var result = menu.Duplicate(live, playlists.SelectedIndex);
            if (result is null || !StillOwnsChoice())
            {
                if (!_playlistWindowClosed)
                    StatusText.Text = "Choice is missing, stale, ambiguous or too large; nothing was duplicated.";
                return;
            }
            if (!await CommitPlaylistCandidateAsync(result.Rows)) return;
            StatusText.Text = $"Duplicated \"{result.Original.Name}\" as \"{result.Copy.Name}\".";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist duplication could not be completed.";
        }
        finally
        {
            _playlistMutationDialogActive = false;
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }

    private async void OnDeletePlaylistClicked(object sender, RoutedEventArgs e)
    {
        if (_playlistWindowClosed) return;
        if (!CanStartPlaylistMutation()) return;
        try
        {
            // Top-level selection alone is authoritative; a track row in an open
            // playlist cannot be interpreted as a top-level playlist index.
            int index = _view == LibraryView.Playlists && _openGroup == null &&
                _openPlaylistIndex < 0
                ? LibraryLogic.PlaylistDeleteIndex(LibraryList.SelectedIndex, _playlists.Count)
                : -1;
            if (index < 0)
            {
                StatusText.Text = "Select a playlist first.";
                return;
            }
            string name = _playlists[index].Name;
            var candidate = new List<Playlist>(_playlists);
            candidate.RemoveAt(index);
            if (!await CommitPlaylistCandidateAsync(candidate)) return;
            StatusText.Text = $"Deleted playlist \"{name}\".";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Playlist deletion could not be completed.";
        }
    }

    // Add the selected library/group track to a playlist the
    // user chooses. Before this, the only way to put a track
    // in a playlist was "New playlist from library", which
    // snapshots the whole library: a chosen track could never
    // be added to an existing playlist, nor to a new
    // single-track one. The dialog lists every playlist with
    // its track count, marks ones already holding the track,
    // and offers a new playlist; with no playlists at all it
    // creates one directly. The last deliberate track row click is
    // held separately from the replay-clear selection. Group folders,
    // playlist and queue rows are not tracks for this action.
    private async void OnAddToPlaylistClicked(
        object sender, RoutedEventArgs e)
    {
        if (_playlistMutationDialogActive || LibraryList == null || StatusText == null ||
            !CanStartPlaylistMutation())
            return;
        _playlistMutationDialogActive = true;
        UpdatePlaylistMutationControls();
        try
        {
            PlaylistTrackIntent<LibraryEntry>? intent = _playlistTrackIntent;
            LibraryEntry? entry = IsPlaylistTrackView()
                ? PlaylistCodec.ResolveTrackIntent(
                    _displayedTracks, _libraryGeneration, intent)
                : null;
            if (entry == null)
            {
                SetPlaylistTrackIntent(null);
                StatusText.Text = "Click a track in the library first.";
                return;
            }
            string title = entry.DisplayTitle;
            string path = entry.File.Path;
            if (string.IsNullOrEmpty(path))
            {
                StatusText.Text =
                    $"\"{entry.DisplayTitle}\" has no file path " +
                    "to store in a playlist.";
                return;
            }
            if (_playlists.Count == 0)
            {
                var first = PlaylistCodec.NewPlaylistWithTrack(_playlists, path);
                string firstName = first[^1].Name;
                if (!await CommitPlaylistCandidateAsync(first)) return;
                StatusText.Text = $"Added \"{title}\" to \"{firstName}\".";
                return;
            }
            var snapshot = new List<Playlist>(_playlists);
            var choices = new List<string>();
            foreach (Playlist playlist in snapshot)
            {
                bool already = false;
                foreach (string existing in playlist.Paths)
                    already |= existing == path;
                choices.Add(
                    $"{playlist.Name} " +
                    $"({playlist.Paths.Count} tracks)" +
                    (already ? " — already added" : ""));
            }
            var list = new ListView
            {
                ItemsSource = choices,
                SelectedIndex = 0,
                MaxHeight = 320,
            };
            var dialog = new ContentDialog
            {
                Title =
                    $"Add \"{entry.DisplayTitle}\" to playlist",
                Content = list,
                PrimaryButtonText = "Add",
                SecondaryButtonText = "New playlist",
                CloseButtonText = "Cancel",
                DefaultButton = ContentDialogButton.Primary,
                XamlRoot = LibraryList.XamlRoot,
            };
            ContentDialogResult result;
            try { result = await dialog.ShowAsync(); }
            catch (Exception)
            {
                if (!_playlistWindowClosed) StatusText.Text = "Could not open the add-to-playlist chooser.";
                return;
            }
            if (_playlistWindowClosed) return;
            if (result != ContentDialogResult.Primary &&
                result != ContentDialogResult.Secondary)
                return;
            // The modal chooser may outlive a view rebuild, a new track click
            // or a library rescan. Do not silently add an old/shifted track.
            if (!ReferenceEquals(intent, _playlistTrackIntent) ||
                !IsPlaylistTrackView() ||
                !ReferenceEquals(entry, PlaylistCodec.ResolveTrackIntent(
                    _displayedTracks, _libraryGeneration, intent)) ||
                !string.Equals(entry.File.Path, path, StringComparison.Ordinal))
            {
                if (ReferenceEquals(intent, _playlistTrackIntent))
                    SetPlaylistTrackIntent(null);
                StatusText.Text =
                    "Library changed; click the track again. Nothing was added.";
                return;
            }
            if (!PlaylistCodec.SamePlaylistSnapshot(_playlists, snapshot))
            {
                StatusText.Text =
                    "Playlists changed; reopen the chooser. Nothing was added.";
                return;
            }
            if (result == ContentDialogResult.Secondary)
            {
                if (_playlists.Count >= BoundedPlaylistSnapshot.MaxRows)
                {
                    StatusText.Text = "Playlist set is too large to add another playlist.";
                    return;
                }
                var added = PlaylistCodec.NewPlaylistWithTrack(_playlists, path);
                string addedName = added[^1].Name;
                if (!await CommitPlaylistCandidateAsync(added)) return;
                StatusText.Text = $"Added \"{title}\" to \"{addedName}\".";
                return;
            }
            var outcome = PlaylistCodec.AddTrackToPlaylist(
                _playlists, list.SelectedIndex, path);
            if (outcome == null)
            {
                StatusText.Text =
                    "That playlist no longer exists; " +
                    $"\"{entry.DisplayTitle}\" was not added.";
                return;
            }
            string name =
                outcome.Value.Playlists[list.SelectedIndex].Name;
            if (!outcome.Value.Added)
            {
                StatusText.Text =
                    $"\"{entry.DisplayTitle}\" is already in \"{name}\".";
                return;
            }
            var candidate = outcome.Value.Playlists;
            int chosen = list.SelectedIndex;
            if (!await CommitPlaylistCandidateAsync(candidate, snapshot[chosen], candidate[chosen])) return;
            StatusText.Text = $"Added \"{title}\" to \"{name}\".";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed) StatusText.Text = "Adding to a playlist could not be completed.";
        }
        finally
        {
            _playlistMutationDialogActive = false;
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }

    private async void OnPlaylistWindowClosing(AppWindow sender, AppWindowClosingEventArgs args)
    {
        if (_playlistWindowClosed || _playlistCloseAuthorized) return;
        // A recreated view may not have adopted the process owner yet.
        var owner = _playlistStore;
        if (owner == null && s_playlistOwnerLoad is { IsCompletedSuccessfully: true } loaded)
            owner = loaded.Result;
        if (owner == null) return; // the load alone cannot have submitted a write
        PlaylistCloseRequest request = owner.RequestGracefulClose();
        if (request.Kind == PlaylistCloseKind.Immediate) return;
        // Cancel the system close synchronously, before any await. The owner
        // is already closed to every new write, including another view.
        args.Cancel = true;
        if (request.Kind != PlaylistCloseKind.WaitForOwner || request.Completion is not Task terminal)
            return;
        _playlistCloseAwaiting = true;
        UpdatePlaylistMutationControls();
        ReportPlaylistClose("Closing after the pending playlist save finishes.");
        // Return the system event with Cancel already set, even if the exact
        // owner task became terminal synchronously. Resume on the known
        // dispatcher context before allowing a single programmatic Close.
        await Task.Yield();
        try { await terminal; }
        catch (Exception) { /* known terminal owner failure, not a known successful save */ }
        // Even if this view was forced away, the process owner must retire
        // the exact terminal once so a recreated window can close normally.
        if (!owner.CompleteGracefulClose(terminal))
        {
            ReportPlaylistClose("Playlist save has not reached a confirmed terminal state. Closing remains pending.");
            return;
        }
        if (_playlistWindowClosed) return;
        _playlistCloseAuthorized = true;
        try { Close(); }
        catch (Exception)
        {
            // No automatic second Close or save. A later explicit user close
            // is allowed because the original owner completion is known.
            ReportPlaylistClose("The pending save ended, but the window could not close. Close the app again.");
        }
        finally { _playlistCloseAuthorized = false; }
    }

    private void ReportPlaylistClose(string message)
    {
        if (_playlistWindowClosed) return;
        try { if (StatusText != null) StatusText.Text = message; }
        catch (Exception) { /* detached view is not process close authority */ }
    }

    private static async Task<PlaylistPersistenceOwner> LoadPlaylistOwnerAsync()
    {
        string? path = null;
        try { path = PlaylistFilePath(); }
        catch (Exception) { /* unavailable app-owned primary is unknown, not absent */ }
        PlaylistStartupRead startup = path is string fixedPath
            ? await Task.Run(() => PlaylistPrimaryFile.ReadStartup(fixedPath))
            : new(PlaylistPrimaryRead.Unknown(), PlaylistRecoveryRead.Unknown(), false);
        bool legacyReadKnown = false;
        string? legacy = null;
        if (startup.Primary.Kind != PlaylistPrimaryReadKind.Valid)
        {
            // LocalSettings may be unavailable or of the wrong type. Only a
            // positively absent key or exact string is known. Its platform string
            // has already been materialized before the bounded parser runs.
            try
            {
                var values = ApplicationData.Current.LocalSettings.Values;
                if (!values.ContainsKey("PlaylistsV1")) legacyReadKnown = true;
                else if (values["PlaylistsV1"] is string text)
                {
                    legacy = text;
                    legacyReadKnown = true;
                }
            }
            catch (Exception) { /* unknown legacy remains read-only */ }
        }
        var session = await Task.Run(() => PlaylistPersistenceSession.Open(startup, legacyReadKnown, legacy));
        // Process-owned writer captures only exact app LocalFolder path, not a window.
        return new PlaylistPersistenceOwner(session, (prior, raw) => path is string exactPath
            ? PlaylistPrimaryFile.Write(exactPath, prior, raw) : PlaylistPrimaryWrite.Unknown());
    }

    private async Task RestorePlaylistsAsync()
    {
        try
        {
            // One application/dispatcher owner task across a closed/recreated window.
            var loading = s_playlistOwnerLoad ??= LoadPlaylistOwnerAsync();
            var owner = await loading;
            try { await owner.WhenIdle; }
            catch (Exception) { /* owner invalidated after known worker failure */ }
            if (_playlistWindowClosed) return;
            _playlistStore = owner;
            bool refreshed = AdoptPlaylistRows(owner);
            if (owner.GracefulClosePending)
                StatusText.Text = "Playlist edits are disabled because the app is closing. Restart the app to edit again.";
            else if (owner.RecoveryReviewRequired)
                StatusText.Text = "Playlist recovery needs review. Editing is disabled; no automatic recovery or replacement was attempted.";
            else if (!owner.Writable)
                StatusText.Text = "Playlists are read-only: saved data could not be safely confirmed. No new edits are allowed.";
            else if (!refreshed)
                StatusText.Text = "Saved playlists were loaded; the view could not be refreshed.";
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed)
                StatusText.Text = "Playlists could not be loaded safely. Editing is disabled.";
        }
        finally
        {
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }

    private static string PlaylistFilePath() =>
        Path.Combine(
            ApplicationData.Current.LocalFolder.Path,
            "PlaylistsV1.txt");

    private bool PlaylistMutationsReady =>
        !_playlistWindowClosed && !_playlistCloseAwaiting && !_playlistMutationDialogActive &&
        _playlistStore is PlaylistPersistenceOwner owner && owner.Writable && !owner.Busy &&
        !owner.GracefulClosePending &&
        ReferenceEquals(_playlists, owner.Rows) && _playlistGeneration == owner.Generation;

    private void UpdatePlaylistMutationControls()
    {
        if (_playlistWindowClosed) return;
        try
        {
            bool ready = PlaylistMutationsReady;
            if (RenamePlaylistButton != null) RenamePlaylistButton.IsEnabled = ready && _playlists.Count > 0;
            if (NewPlaylistButton != null) NewPlaylistButton.IsEnabled = ready;
            if (MovePlaylistButton != null) MovePlaylistButton.IsEnabled = ready && _playlists.Count > 1;
            if (ReorderTracksButton != null) ReorderTracksButton.IsEnabled = ready && _playlists.Count > 0;
            if (DuplicatePlaylistButton != null) DuplicatePlaylistButton.IsEnabled = ready && _playlists.Count > 0;
            if (DeletePlaylistButton != null) DeletePlaylistButton.IsEnabled = ready && _playlists.Count > 0;
            if (PlaylistRemoveTrackButton != null) PlaylistRemoveTrackButton.IsEnabled = ready;
            if (PlaylistDeleteButton != null) PlaylistDeleteButton.IsEnabled = ready;
            if (AddToPlaylistButton != null) AddToPlaylistButton.IsEnabled = ready && _playlistTrackIntent != null;
        }
        catch (Exception) { /* detached view controls are not writer authority */ }
    }

    private bool CanStartPlaylistMutation()
    {
        if (_playlistWindowClosed || _playlistCloseAwaiting || _playlistMutationDialogActive) return false;
        var owner = _playlistStore;
        if (owner == null)
        {
            StatusText.Text = "Playlists are still loading or unavailable.";
            return false;
        }
        if (owner.GracefulClosePending)
        {
            StatusText.Text = "Playlist edits are disabled because the app is closing.";
            return false;
        }
        if (owner.Busy)
        {
            StatusText.Text = "Another playlist save is still running.";
            return false;
        }
        if (!owner.Writable)
        {
            StatusText.Text = owner.RecoveryReviewRequired
                ? "Playlist recovery needs review before editing. Existing saved and recovery data will not be overwritten."
                : "Playlists are read-only until saved storage can be safely confirmed.";
            return false;
        }
        if (!ReferenceEquals(_playlists, owner.Rows) || _playlistGeneration != owner.Generation)
        {
            AdoptPlaylistRows(owner);
            StatusText.Text = "Playlists changed; select the item again.";
            return false;
        }
        return true;
    }

    private bool AdoptPlaylistRows(PlaylistPersistenceOwner owner,
        Playlist? replacedOld = null, Playlist? replacedNew = null)
    {
        // Navigation can change while the worker is pending. Rejoin whichever
        // exact unique playlist is open NOW, never restore an old index/view.
        int open = -1;
        try
        {
            if (_view == LibraryView.Playlists && _openGroup == null)
                open = PlaylistCodec.RejoinOpenPlaylist(
                    _playlists, _openPlaylistIndex, owner.Rows, replacedOld, replacedNew);
        }
        catch (Exception) { /* uncertain view identity closes it, never changes saved rows */ }
        _playlists = owner.Rows;
        _playlistGeneration = owner.Generation;
        _openPlaylistIndex = open;
        try
        {
            if (_view == LibraryView.Playlists) RefreshLibraryView();
            else UpdatePlaylistMutationControls();
            return true;
        }
        catch (Exception) { return false; }
    }

    private async Task<bool> CommitPlaylistCandidateAsync(IReadOnlyList<Playlist> candidate,
        Playlist? replacedOld = null, Playlist? replacedNew = null)
    {
        var owner = _playlistStore;
        if (_playlistWindowClosed || _playlistCloseAwaiting || owner == null || owner.GracefulClosePending) return false;
        try
        {
            Task<PlaylistCommit> pending = owner.Submit(_playlists, candidate, _playlistGeneration);
            UpdatePlaylistMutationControls();
            PlaylistCommit result = await pending; // owner includes known worker terminal and canonical publication
            if (_playlistWindowClosed || _playlistCloseAwaiting || owner.GracefulClosePending) return false;
            if (result.Kind == PlaylistCommitKind.Committed)
            {
                if (!ReferenceEquals(result.Rows, owner.Rows))
                {
                    bool refreshed = AdoptPlaylistRows(owner);
                    StatusText.Text = refreshed ? "Playlists were saved and changed again; view refreshed."
                        : "Playlists were saved and changed again; reopen the playlist view.";
                    return false;
                }
                if (!AdoptPlaylistRows(owner, replacedOld, replacedNew))
                {
                    StatusText.Text = "Playlist saved; the view could not be refreshed.";
                    return false;
                }
                return true;
            }
            if (result.Kind == PlaylistCommitKind.Stale && !ReferenceEquals(_playlists, owner.Rows))
                AdoptPlaylistRows(owner);
            StatusText.Text = result.Kind switch
            {
                PlaylistCommitKind.Retained => "Playlist change was not saved; existing saved data was retained.",
                PlaylistCommitKind.RetainedRecovery => "Existing playlist data was retained, but recovery needs review. Editing is disabled.",
                PlaylistCommitKind.Unknown => "Save outcome could not be confirmed. Playlist recovery needs review; editing is disabled.",
                PlaylistCommitKind.Closing => "Playlist edits are disabled because the app is closing.",
                PlaylistCommitKind.ReadOnly => owner.RecoveryReviewRequired
                    ? "Playlist recovery needs review before editing. No recovery files will be overwritten."
                    : "Playlists are read-only until saved storage can be safely confirmed.",
                PlaylistCommitKind.Busy => "Another playlist save is still running.",
                PlaylistCommitKind.Stale => "Playlists changed; select the item again. Nothing was saved.",
                PlaylistCommitKind.NoChange => "Playlist unchanged.",
                _ => "Playlist change was too large or changed during preparation. Nothing was saved.",
            };
            return false;
        }
        catch (Exception)
        {
            if (!_playlistWindowClosed)
                StatusText.Text = "Playlist save was not confirmed. Playlist recovery needs review; editing is disabled.";
            return false;
        }
        finally
        {
            if (!_playlistWindowClosed) UpdatePlaylistMutationControls();
        }
    }

    private static string QueueFilePath() =>
        Path.Combine(
            ApplicationData.Current.LocalFolder.Path,
            "QueueV1.txt");

    // Persists queue paths + current index + position within
    // the current track for the next
    // launch, in a LocalFolder file for the same reason as
    // playlists (the 8192-byte LocalSettings cap). A queue
    // that cannot be restored faithfully (pathless entry,
    // over the cap - see PlaylistCodec.EncodeQueue) clears
    // the saved queue instead of leaving a stale one to
    // resurrect. Best-effort: persistence must never disturb
    // playback, so failures are swallowed like the other
    // settings saves.
    private void SaveQueue(long positionMs = 0)
    {
        try
        {
            var paths = new List<string?>();
            foreach (StorageFile file in _queue)
                paths.Add(file.Path);
            string? encoded = PlaylistCodec.EncodeQueue(
                paths, _queueIndex, Math.Max(0, positionMs));
            string path = QueueFilePath();
            if (encoded == null)
            {
                if (File.Exists(path))
                    File.Delete(path);
                return;
            }
            string tempPath = path + ".tmp";
            File.WriteAllText(tempPath, encoded);
            File.Move(tempPath, path, overwrite: true);
        }
        catch
        {
            // Best-effort; see RestoreRepeatShuffle.
        }
    }

    // The position a save should record right now: a pending
    // restore position for the current track (the session
    // still reads ~0 until it is applied, and recording that
    // would erase the place being restored), else the
    // session's own position.
    private long CurrentPositionMsForSave()
    {
        return _pendingRestoreQueueIndex == _queueIndex &&
               _pendingRestorePositionMs > 0
            ? _pendingRestorePositionMs
            : (long)_player.PlaybackSession.Position
                .TotalMilliseconds;
    }

    // Android parity: while playing, re-save the queue with
    // the current position every 5 s, so a crash or kill
    // loses at most that much of the place (pause, seek and
    // track changes save immediately at their own sites).
    private void MaybeSaveQueuePosition()
    {
        if (!_playing ||
            !TransportLogic.HasCurrent(
                _queueIndex, _queue.Count))
        {
            _positionSaveTicks = 0;
            return;
        }
        if (++_positionSaveTicks < 10) return;
        _positionSaveTicks = 0;
        SaveQueue(CurrentPositionMsForSave());
    }

    // Applies a restored queue's saved position once the
    // loaded item is seekable with a known duration, then
    // re-saves the clamped value actually used. A pending
    // position whose track is no longer current is dropped,
    // never applied to a different track.
    private void ApplyPendingRestorePosition()
    {
        if (_pendingRestorePositionMs <= 0) return;
        if (_pendingRestoreQueueIndex != _queueIndex ||
            !TransportLogic.HasCurrent(
                _queueIndex, _queue.Count))
        {
            _pendingRestorePositionMs = 0;
            _pendingRestoreQueueIndex = -1;
            return;
        }
        MediaPlaybackSession session =
            _player.PlaybackSession;
        TimeSpan duration = session.NaturalDuration;
        if (!session.CanSeek || duration <= TimeSpan.Zero ||
            duration >= TimeSpan.FromDays(1))
            return; // not opened yet; retry next tick
        long target = PlaylistCodec.RestoredPositionMs(
            _pendingRestorePositionMs,
            (long)duration.TotalMilliseconds);
        _pendingRestorePositionMs = 0;
        _pendingRestoreQueueIndex = -1;
        if (target > 0)
            session.Position =
                TimeSpan.FromMilliseconds(target);
        SaveQueue(target);
    }

    // Rebuilds the saved queue on launch, paused at the
    // saved track (Android parity; Windows previously lost
    // the queue on every restart while repeat/shuffle,
    // volume and playlists all persisted). Entries that no
    // longer resolve are dropped and the index remapped
    // (PlaylistCodec.RestoredQueueIndex), with the drop
    // reported, never silent. Any explicit open/play while
    // paths resolve wins: the generations captured here must
    // still be current and the queue still empty before the
    // restored queue is installed.
    private async Task RestoreQueueAsync()
    {
        QueueSnapshot? saved;
        try
        {
            string path = QueueFilePath();
            saved = File.Exists(path)
                ? PlaylistCodec.DecodeQueue(
                    File.ReadAllText(path))
                : null;
        }
        catch
        {
            return; // unpackaged/debug: no LocalFolder
        }
        if (saved == null) return;
        int intent = _playIntentGeneration;
        int libraryGeneration = _libraryGeneration;
        var files = new List<StorageFile>();
        var kept = new List<bool>();
        foreach (string path in saved.Paths)
        {
            if (intent != _playIntentGeneration ||
                libraryGeneration != _libraryGeneration ||
                _queue.Count != 0)
                return; // superseded by an explicit action
            try
            {
                files.Add(
                    await StorageFile.GetFileFromPathAsync(path));
                kept.Add(true);
            }
            catch
            {
                kept.Add(false);
            }
        }
        if (intent != _playIntentGeneration ||
            libraryGeneration != _libraryGeneration ||
            _queue.Count != 0)
            return;
        int index = PlaylistCodec.RestoredQueueIndex(
            saved.Index, kept);
        if (index < 0) return;
        int missing = kept.Count - files.Count;
        // The saved position belongs to the saved track
        // only; a neighbouring survivor starts at 0.
        long positionMs =
            PlaylistCodec.RestoredQueuePositionMs(
                saved.Index, kept, saved.PositionMs);
        _queue.AddRange(files);
        _playHistory.Clear();
        await PlayQueueItemAsync(
            index, startPaused: true,
            restorePositionMs: positionMs,
            recordHistory: false);
        if (_queueIndex == index && !_playing)
        {
            // Applied by the seek timer once the item
            // reports a seekable duration; until then the
            // saved file already carries the position (the
            // restore save above), so closing the app in
            // between loses nothing.
            _pendingRestorePositionMs = positionMs;
            _pendingRestoreQueueIndex = index;
            StatusText.Text +=
                " (queue restored, paused" +
                (positionMs > 0
                    ? " at " + TransportLogic
                        .FormatTimeSeconds(
                            positionMs / 1000.0)
                    : "") +
                (missing > 0
                    ? $"; {missing} track(s) missing or " +
                      "inaccessible"
                    : "") +
                ")";
        }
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
                // CreateFromStorageFile, not CreateFromUri(new
                // Uri(file.Path)): a literal path parsed as a URI
                // truncates at '#' (fragment) and decodes %XX, so
                // "Song #1.mp3" opened the wrong path or failed;
                // the StorageFile also carries the broker grant
                // the packaged app needs and works when Path is
                // empty.
                //
                // Now-playing/SMTC metadata from the shell music
                // properties, as the library scan already reads
                // them: without this every common-format track
                // reached the system flyout as filename title
                // with blank artist/album/track number, however
                // well tagged the file was. Metadata must never
                // block playback, though: the shell may not
                // parse every container the OS decoder accepts
                // (e.g. .opus/.ogg), so a property failure keeps
                // the filename title instead of failing
                // preparation. Callers already re-check their
                // generation after this await, so a superseded
                // preparation is still discarded.
                PlaybackMetadata metadata = PlaybackMetadata.Resolve(
                    title, null, null, null, null, 0);
                try
                {
                    var props =
                        await file.Properties.GetMusicPropertiesAsync();
                    metadata = PlaybackMetadata.Resolve(
                        title,
                        props.Title,
                        props.Artist,
                        props.Album,
                        props.AlbumArtist,
                        (int)props.TrackNumber);
                }
                catch
                {
                    // Filename title and blank fields remain.
                }
                return new PreparedTrack
                {
                    QueueIndex = index,
                    File = file,
                    Item = new MediaPlaybackItem(
                        MediaSource.CreateFromStorageFile(file)),
                    Title = metadata.Title,
                    Artist = metadata.Artist,
                    Album = metadata.Album,
                    TrackNumber = metadata.TrackNumber,
                    Status = file.Name,
                };
            }

            // Via the StorageFile stream, not File.ReadAllBytesAsync(
            // file.Path): Path is empty for some broker-granted
            // files (the same residual the common-format branch
            // fixed by dropping new Uri(file.Path)), and the
            // packaged app may hold no raw-path grant. The header
            // scan above already reads this way.
            byte[] bytes;
            using (Stream stream = await file.OpenStreamForReadAsync())
            using (var buffer = new MemoryStream())
            {
                await stream.CopyToAsync(buffer);
                bytes = buffer.ToArray();
            }
            int status = FlitzSoundNative.Probe(bytes, (nuint)bytes.Length, out var info);
            if (status != 0)
            {
                setError($"{file.Name}: not a valid FlitzSound file " +
                         $"({FlitzSoundNative.LastError()})");
                return null;
            }
            FlitzTags tags = FlitzTags.Parse(
                FlitzSoundNative.ReadAllTags(bytes), title);
            title = tags.Title;
            artist = tags.Artist;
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
                // Parsed but never assigned before the FlitzTags
                // extraction: SMTC album/track were always blank.
                Album = tags.Album,
                TrackNumber = tags.TrackNumber,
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
    private async Task PlayQueueItemAsync(
        int index, bool currentEnded = false,
        bool startPaused = false,
        long restorePositionMs = 0,
        bool recordHistory = true,
        bool popHistory = false)
    {
        if (index < 0 || index >= _queue.Count) return;
        // A fresh start supersedes any pending restore
        // position; the restore itself re-arms it after this
        // returns, for the track it just loaded.
        _pendingRestorePositionMs = 0;
        _pendingRestoreQueueIndex = -1;
        // An explicit play supersedes a playlist still resolving
        // its paths; the automatic MediaEnded advance
        // (currentEnded, its only caller) does not, or a track
        // ending during the load would cancel the user's click.
        if (!currentEnded) ++_playIntentGeneration;
        int generation = ++_generation;
        string? error = null;
        PreparedTrack? track = await PrepareTrackAsync(
            index, message => error = message);
        if (generation != _generation) return; // superseded
        if (track == null)
        {
            StatusText.Text = error ?? "Could not play that file.";
            // Preparation never touched the player, so the
            // playing flag must not simply be forced false: if
            // the loaded track is still this queue's current
            // track it is still playing (or paused) exactly as
            // before, and the transport must keep saying so. If
            // the queue was replaced under the loaded track, the
            // old source must not keep playing under the new
            // queue: pause it and forget the stale index.
            PreparedTrack? current = FindInList(_queueIndex);
            bool currentMatchesQueueSlot =
                current != null &&
                TransportLogic.HasCurrent(_queueIndex, _queue.Count) &&
                TransportLogic.SameQueueSlot(
                    ReferenceEquals(current.File, _queue[_queueIndex]),
                    current.File.Path, _queue[_queueIndex].Path);
            TransportLogic.PrepareFailureOutcome outcome =
                TransportLogic.OnPrepareFailed(
                    _queueIndex, _queue.Count,
                    currentMatchesQueueSlot, currentEnded);
            if (outcome ==
                TransportLogic.PrepareFailureOutcome.StopPlayback)
            {
                _player.Pause();
                _playing = false;
                _queueIndex = -1;
            }
            else if (outcome ==
                TransportLogic.PrepareFailureOutcome.MarkEnded)
            {
                // Ended track, failed advance: silence, but the
                // queue position stays valid.
                _playing = false;
            }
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
        // History is recorded only now, on a successful start:
        // a failed prepare above leaves both the current track
        // and the history untouched, so Previous still returns
        // to the track before the one still playing (and a
        // failed Previous step keeps its history entry for a
        // retry). A Previous step pops its entry instead of
        // pushing the track it leaves.
        if (popHistory)
            PopPlayHistory(index);
        else if (recordHistory)
            TransportLogic.PushPlayHistory(
                _playHistory, _queueIndex, index, _queue.Count);
        _queueIndex = index;
        _player.Source = list;
        if (startPaused)
        {
            // Restored queue: loaded and seekable, but silent
            // until the user presses Play.
            _playing = false;
        }
        else
        {
            _player.Play();
            _playing = true;
        }
        SaveQueue(restorePositionMs);
        StatusText.Text = track.Status;
        RefreshExclusiveProbeIfEnabled();
        await UpdateSmtcMetadataAsync(track);
        // Superseded while the SMTC update was in flight: the
        // newer play owns the transport and the preload; starting
        // this generation's preload would only prepare a track
        // for it to discard.
        if (generation != _generation) return;
        UpdateTransport();
        StartPreloadNext(generation);
    }

    private void StartPreloadNext(int generation)
    {
        _ = PreloadNextAsync(generation);
    }

    // Prepares the effective next track (sequential, repeat-all
    // wrap, or the remembered shuffle pick) and appends it to
    // the playback list while the current track plays. Failures
    // are left unappended: MediaEnded then falls back to a
    // direct play attempt, which surfaces the error in the
    // status line. Repeat-one preloads nothing: automatic
    // advance restarts the loaded item (see OnMediaEnded), and
    // a duplicate of the current track in the window would make
    // FindInList ambiguous.
    private async Task PreloadNextAsync(int generation)
    {
        try
        {
            int currentIndex = _queueIndex;
            int nextIndex = EffectiveAutomaticNextIndex();
            if (nextIndex < 0 || nextIndex == currentIndex) return;
            // A following item that is not the effective next
            // (repeat/shuffle toggled, or a manual move landed
            // before a stale item) would be advanced to gaplessly
            // instead; drop it before deciding what to preload.
            DropStaleNextItem(nextIndex);
            if (FollowingTrack() != null) return; // already next
            if (FindInList(nextIndex) != null) return;
            // The effective next already sits elsewhere in the
            // window (e.g. shuffle picked the kept-open previous
            // track): appending a duplicate would make FindInList
            // ambiguous, so leave the window ending at the
            // current track and let MediaEnded direct-play it.
            PreparedTrack? track = await PrepareTrackAsync(
                nextIndex, _ => { });
            if (track == null) return;
            if (generation != _generation || _playbackList == null)
                return; // queue rebuilt while preparing; discard
            // Repeat/shuffle may have been toggled while preparing
            // (that does not bump the generation: it is not a play
            // intent and must not cancel a prepare the user asked
            // for). Appending the now-stale target would advance
            // to a track the new setting did not choose.
            if (_queueIndex != currentIndex ||
                EffectiveAutomaticNextIndex() != nextIndex)
                return;
            DropStaleNextItem(nextIndex);
            if (FollowingTrack() != null ||
                FindInList(nextIndex) != null)
                return;
            _listTracks.Add(track);
            _playbackList.Items.Add(track.Item);
        }
        catch
        {
            // Preload must never disturb current playback.
        }
    }

    // Position of the loaded item in the rolling window, by item
    // identity: under shuffle/repeat the same queue index can
    // legitimately appear twice in the window over time, so
    // queue-index arithmetic cannot locate the current item.
    private int CurrentListPosition()
    {
        if (_playbackList?.CurrentItem is { } current)
            for (int i = 0; i < _listTracks.Count; i++)
                if (ReferenceEquals(_listTracks[i].Item, current))
                    return i;
        for (int i = 0; i < _listTracks.Count; i++)
            if (_listTracks[i].QueueIndex == _queueIndex)
                return i;
        return -1;
    }

    // The item gapless advance would move to, if any.
    private PreparedTrack? FollowingTrack()
    {
        int position = CurrentListPosition();
        return position >= 0 && position + 1 < _listTracks.Count
            ? _listTracks[position + 1]
            : null;
    }

    // Removes the following item when it is not the effective
    // next track. Removing a non-current item is the same
    // operation PruneListWindow and OnItemFailed already perform.
    private void DropStaleNextItem(int effectiveNextIndex)
    {
        if (_playbackList == null) return;
        PreparedTrack? following = FollowingTrack();
        if (following == null ||
            following.QueueIndex == effectiveNextIndex)
            return;
        _playbackList.Items.Remove(following.Item);
        _listTracks.Remove(following);
    }

    // The remembered shuffle pick for the current track, rolling
    // a new one when the current track (or queue size) changed
    // since the pick was made. -1 when shuffle is off or no pick
    // exists; TransportLogic validates it again regardless.
    private int EffectiveShuffleNextIndex()
    {
        if (!_shuffleEnabled ||
            !TransportLogic.HasCurrent(_queueIndex, _queue.Count) ||
            _queue.Count < 2)
            return -1;
        if (_shuffleForQueueIndex == _queueIndex &&
            _shuffleNextIndex >= 0 &&
            _shuffleNextIndex < _queue.Count &&
            _shuffleNextIndex != _queueIndex)
            return _shuffleNextIndex;
        _shuffleNextIndex = TransportLogic.ShufflePick(
            _queueIndex, _queue.Count,
            Random.Shared.Next(_queue.Count - 1));
        _shuffleForQueueIndex = _queueIndex;
        return _shuffleNextIndex;
    }

    private int EffectiveAutomaticNextIndex() =>
        TransportLogic.AutomaticNextIndex(
            _queueIndex, _queue.Count, _repeatMode,
            EffectiveShuffleNextIndex());

    private int EffectiveManualNextIndex() =>
        TransportLogic.ManualNextIndex(
            _queueIndex, _queue.Count, _repeatMode,
            EffectiveShuffleNextIndex());

    // Keeps the rolling window at previous/current/next so prepared
    // .fls bytes do not accumulate over a long queue. Only
    // non-current items are removed.
    private void PruneListWindow()
    {
        if (_playbackList == null) return;
        // Position-based, not queue-index arithmetic: under
        // repeat-all wrap or shuffle the window's queue indices
        // are not monotonic (..., last, first, ...), and the old
        // index comparisons would never prune the wrapped items,
        // accumulating prepared .fls bytes cycle after cycle.
        int position = CurrentListPosition();
        if (position < 0) return;
        while (position > 1)
        {
            _playbackList.Items.RemoveAt(0);
            _listTracks.RemoveAt(0);
            position--;
        }
        while (_listTracks.Count > position + 2)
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
            // Gapless end-of-stream advance is a real track
            // change no navigation handler saw: record the
            // track just finished, or Previous under shuffle
            // would step queue-previous instead of back to it.
            // Manual MoveTo switches also raise this event but
            // record/pop in MoveToQueueItemAsync itself, so
            // only EndOfStream records here.
            if (args.Reason ==
                MediaPlaybackItemChangedReason.EndOfStream)
                TransportLogic.PushPlayHistory(
                    _playHistory, _queueIndex, track.QueueIndex,
                    _queue.Count);
            _queueIndex = track.QueueIndex;
            if (_pendingRestoreQueueIndex != _queueIndex)
            {
                _pendingRestorePositionMs = 0;
                _pendingRestoreQueueIndex = -1;
            }
            SaveQueue();
            if (args.Reason == MediaPlaybackItemChangedReason.EndOfStream)
                _playing = true; // gapless advance keeps playing
            // Sleep end-of-track: only an automatic advance
            // consumes it -- a manual Next/seek while still
            // awake must not pause. The next item has just
            // started; pause it at its beginning.
            if (_sleepAtEndOfTrack &&
                args.Reason ==
                    MediaPlaybackItemChangedReason.EndOfStream)
                OnSleepTimerFired();
            StatusText.Text = track.Status;
            RefreshExclusiveProbeIfEnabled();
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
            PreparedTrack? failed = null;
            foreach (PreparedTrack candidate in _listTracks)
                if (ReferenceEquals(candidate.Item, args.Item))
                    failed = candidate;
            if (failed == null) return;
            if (failed.QueueIndex != _queueIndex)
            {
                // A non-current item (the preloaded next track, or
                // the kept-open previous one) failed to open while
                // the current track is unaffected. Drop it from
                // the window instead of leaving it in place: a
                // failed next item left in _listTracks defeats
                // the OnMediaEnded fallback, which only direct-
                // plays the next queue item when FindInList finds
                // nothing, so the queue would stall silently at
                // the end of the current track with _playing
                // still true. With it removed, MediaEnded (or a
                // manual Next/Previous) falls back to
                // PlayQueueItemAsync, which retries the open and
                // surfaces any error then. Do not re-preload
                // here: re-appending an item that keeps failing
                // to open would loop ItemFailed -> preload for
                // the rest of the current track. Removing a
                // non-current item is the same operation
                // PruneListWindow already performs. The status
                // line still describes the playing track, so it
                // is not overwritten with this failure.
                _playbackList.Items.Remove(failed.Item);
                _listTracks.Remove(failed);
                return;
            }
            StatusText.Text =
                $"{failed.File.Name}: playback failed to open";
            _playing = false;
            UpdateTransport();
        });
    }

    private async Task UpdateSmtcMetadataAsync(PreparedTrack track)
    {
        long token = ++_smtcUpdateToken;
        SystemMediaTransportControlsDisplayUpdater updater = _smtc.DisplayUpdater;
        // Clear first so a track without artwork never inherits the
        // previous track's thumbnail.
        updater.ClearAll();
        updater.Type = MediaPlaybackType.Music;
        updater.MusicProperties.Title = track.Title;
        updater.MusicProperties.Artist = track.Artist;
        updater.MusicProperties.AlbumTitle = track.Album;
        if (track.TrackNumber > 0)
            updater.MusicProperties.TrackNumber = (uint)track.TrackNumber;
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
            if (!TransportLogic.ShouldApplyMetadataUpdate(
                    token, _smtcUpdateToken))
            {
                // A newer track's update started (and may already
                // have applied) while this artwork was being
                // written. Applying now would pair the newer
                // track's title/artist with this track's cover
                // and replace the thumbnail stream it keeps
                // alive; drop this stream instead.
                stream.Dispose();
                return;
            }
            _thumbnailStream = stream;
            updater.Thumbnail =
                RandomAccessStreamReference.CreateFromStream(stream);
        }
        updater.Update();
    }

    // Reflects queue position and play state in both the in-window
    // buttons and the system transport controls. The derivation
    // itself is pure and lives in TransportLogic (unit-tested
    // there), including out-of-range positions: nothing started
    // yet, or a stale index from a replaced queue whose first
    // track failed to prepare.
    private void UpdateTransport()
    {
        TransportState state = TransportLogic.Compute(
            _queueIndex, _queue.Count, _playing,
            EffectiveManualNextIndex());
        RepeatButton.Content = _repeatMode switch
        {
            TransportLogic.RepeatMode.All => "Repeat: all",
            TransportLogic.RepeatMode.One => "Repeat: one",
            _ => "Repeat: off",
        };
        // Click handler, not Checked/Unchecked, so reflecting the
        // state here cannot re-enter the toggle logic.
        ShuffleButton.IsChecked = _shuffleEnabled;
        SleepButton.Content = _sleepMinutes switch
        {
            > 0 => $"Sleep: {_sleepMinutes} min",
            < 0 => "Sleep: end of track",
            _ => "Sleep: off",
        };
        // Mirror repeat/shuffle to the system controls too:
        // manual SMTC integration means nothing else does, and
        // the change-request events are only raised once an
        // initial value has been set (Microsoft manual-SMTC
        // docs), so without this push the flyout shows neither
        // state - a restored repeat-all/shuffle preset is
        // invisible outside the window - and offers no way to
        // change either. UpdateTransport runs in the ctor
        // after RestoreRepeatShuffle, so the first push is the
        // restored state. Conversion is by name
        // (TransportLogic.SmtcRepeatModeFor): the system enum
        // orders Track before List, the internal one All
        // before One, and a cast would swap them.
        _smtc.AutoRepeatMode =
            TransportLogic.SmtcRepeatModeFor(_repeatMode) switch
            {
                TransportLogic.SmtcRepeatMode.List =>
                    MediaPlaybackAutoRepeatMode.List,
                TransportLogic.SmtcRepeatMode.Track =>
                    MediaPlaybackAutoRepeatMode.Track,
                _ => MediaPlaybackAutoRepeatMode.None,
            };
        _smtc.ShuffleEnabled = _shuffleEnabled;
        PlayPauseButton.Content = _playing ? "Pause" : "Play";
        // Play/Pause is only meaningful with a current track:
        // SetPlaying refuses without one, so leaving the button
        // (and the SMTC Play/Pause commands, enabled once in the
        // constructor) enabled with nothing loaded - at startup,
        // or after a replaced queue's first track failed and the
        // index was forgotten - offers a control that silently
        // does nothing, unlike Previous/Next, which already
        // follow the derived state. HasCurrent is exactly the
        // guard SetPlaying applies, so every legitimate use
        // (playing, paused, ended-but-current) stays enabled.
        PlayPauseButton.IsEnabled = state.HasCurrent;
        PreviousButton.IsEnabled = state.PreviousEnabled;
        RefreshAbUi(state.HasCurrent);
        NextButton.IsEnabled = state.NextEnabled;
        SeekBackButton.IsEnabled = state.HasCurrent;
        SeekForwardButton.IsEnabled = state.HasCurrent;
        QueueText.Text = state.QueueText;
        // Keep an open Queue view honest: rebuild it when the
        // current track or the queue itself changed (track
        // advance, play-next/add/open above the view). The
        // selection is cleared by the rebuild rather than left
        // naming a possibly shifted row.
        if (_view == LibraryView.Queue && _openGroup == null &&
            LibraryList != null &&
            (_queueViewCurrentIndex != _queueIndex ||
             _queueViewSnapshot.Count != _queue.Count ||
             (_queue.Count > 0 && _queueViewSnapshot.Count > 0 &&
              !ReferenceEquals(
                  _queueViewSnapshot[0], _queue[0]))))
            RefreshLibraryView();
        _smtc.IsPreviousEnabled = state.PreviousEnabled;
        _smtc.IsNextEnabled = state.NextEnabled;
        _smtc.IsPlayEnabled = state.HasCurrent;
        _smtc.IsPauseEnabled = state.HasCurrent;
        _smtc.PlaybackStatus = state.Status switch
        {
            TransportStatus.Playing => MediaPlaybackStatus.Playing,
            TransportStatus.Paused => MediaPlaybackStatus.Paused,
            _ => MediaPlaybackStatus.Stopped,
        };
        UpdateSeekUi();
    }

    // Reflects the loaded item's position/duration in the
    // seek slider and readout. Enabled only with a current,
    // seekable track of known duration: a degenerate source
    // (zero-sample .fls, CanSeek false in FlitzStreamSource)
    // and the nothing-loaded state keep it disabled at zero
    // rather than offering a drag that silently does nothing.
    private void UpdateSeekUi()
    {
        MediaPlaybackSession session = _player.PlaybackSession;
        TimeSpan duration = session.NaturalDuration;
        bool canSeek =
            TransportLogic.HasCurrent(_queueIndex, _queue.Count) &&
            session.CanSeek &&
            duration > TimeSpan.Zero &&
            duration < TimeSpan.FromDays(1);
        UpdateSmtcTimeline(session);
        SeekSlider.IsEnabled = canSeek;
        if (!canSeek)
        {
            if (!_seekScrubbing)
                SetSeekSlider(1, 0);
            PositionText.Text = "0:00 / 0:00";
            return;
        }
        double position = _seekScrubbing
            ? _scrubSeconds
            : session.Position.TotalSeconds;
        if (!_seekScrubbing)
            SetSeekSlider(duration.TotalSeconds, position);
        PositionText.Text =
            $"{TransportLogic.FormatTimeSeconds(position)} / " +
            TransportLogic.FormatTimeSeconds(duration.TotalSeconds);
    }

    private void SetSeekSlider(double maximum, double value)
    {
        _updatingSeekSlider = true;
        try
        {
            SeekSlider.Maximum = maximum;
            SeekSlider.Value =
                TransportLogic.SeekTargetSeconds(value, maximum);
        }
        finally
        {
            _updatingSeekSlider = false;
        }
    }

    private void OnSeekPointerPressed(
        object sender, PointerRoutedEventArgs e)
    {
        if (!SeekSlider.IsEnabled) return;
        _seekScrubbing = true;
        _scrubQueueIndex = _queueIndex;
        _scrubSeconds = SeekSlider.Value;
    }

    private void OnSeekPointerReleased(
        object sender, PointerRoutedEventArgs e)
    {
        if (!_seekScrubbing) return;
        _seekScrubbing = false;
        // The queue advanced (gapless end-of-track, Next)
        // while this drag was held: the scrub position
        // belongs to the old track, so discard it instead of
        // seeking the new track to it.
        if (_scrubQueueIndex == _queueIndex)
            ApplySeek(_scrubSeconds);
        else
            UpdateSeekUi();
    }

    private void OnSeekValueChanged(
        object sender, RangeBaseValueChangedEventArgs e)
    {
        if (_updatingSeekSlider) return;
        if (_seekScrubbing)
        {
            // Drag in progress: preview only, seek on release
            // (continuous seeking would thrash decode_range
            // on a .fls source).
            _scrubSeconds = e.NewValue;
            UpdateSeekUi();
        }
        else
        {
            // No pointer held: a keyboard/accessibility step.
            ApplySeek(e.NewValue);
        }
    }

    private void ApplySeek(double requestedSeconds)
    {
        MediaPlaybackSession session = _player.PlaybackSession;
        if (!TransportLogic.HasCurrent(_queueIndex, _queue.Count) ||
            !session.CanSeek)
        {
            UpdateSeekUi();
            return;
        }
        // Latest transport intent, exactly as the Previous
        // restart: a slow prepare or playlist load started
        // before this seek must not complete afterwards and
        // undo it, and a seek raises no CurrentItemChanged
        // to restart a discarded preload, so restart it here
        // (it no-ops when the next item is already listed).
        // Play/pause state is preserved, as on Android.
        ++_generation;
        ++_playIntentGeneration;
        // The user's seek supersedes a pending restore
        // position, and is itself saved at once (Android
        // saves on position discontinuity), so a restart
        // resumes from the seek target, not from wherever
        // the last periodic save landed.
        _pendingRestorePositionMs = 0;
        _pendingRestoreQueueIndex = -1;
        double targetSeconds =
            TransportLogic.SeekTargetSeconds(
                requestedSeconds,
                session.NaturalDuration.TotalSeconds);
        session.Position =
            TimeSpan.FromSeconds(targetSeconds);
        SaveQueue((long)(targetSeconds * 1000));
        UpdateTransport();
        StartPreloadNext(_generation);
    }

    // Pushes the loaded item's timeline to the system media
    // transport controls. With manual SMTC integration the
    // flyout shows no position and offers no seek unless the
    // app calls UpdateTimelineProperties itself, and the
    // position-change request is only raised when Min/Max
    // seek times are set - so a seekable track advertises
    // the whole track as its seek range, a non-seekable one
    // a zero-width range at the current position (display
    // without seek), and no current track pushes zeroes,
    // clearing the previous track's stale timeline. The
    // session position is used even mid-scrub: the flyout
    // shows where playback is, not the drag preview.
    private void UpdateSmtcTimeline(MediaPlaybackSession session)
    {
        SmtcTimeline timeline = TransportLogic.SmtcTimelineFor(
            TransportLogic.HasCurrent(_queueIndex, _queue.Count),
            session.CanSeek, session.Position,
            session.NaturalDuration);
        if (_lastSmtcTimeline is { } last &&
            last.Present == timeline.Present &&
            last.Seekable == timeline.Seekable &&
            last.Duration == timeline.Duration &&
            (long)last.Position.TotalSeconds ==
                (long)timeline.Position.TotalSeconds)
            return;
        _lastSmtcTimeline = timeline;
        _smtc.UpdateTimelineProperties(
            new SystemMediaTransportControlsTimelineProperties
            {
                StartTime = TimeSpan.Zero,
                EndTime = timeline.Duration,
                Position = timeline.Position,
                MinSeekTime = timeline.Seekable
                    ? TimeSpan.Zero : timeline.Position,
                MaxSeekTime = timeline.Seekable
                    ? timeline.Duration : timeline.Position,
            });
    }

    private void OnSmtcPositionChangeRequested(
        SystemMediaTransportControls sender,
        PlaybackPositionChangeRequestedEventArgs args)
    {
        // Raised off the UI thread, like ButtonPressed;
        // capture the request, then marshal. ApplySeek
        // applies the same guards and clamping as the
        // in-window seek bar (current track, CanSeek,
        // generation bump, preload restart).
        TimeSpan requested = args.RequestedPlaybackPosition;
        DispatcherQueue.TryEnqueue(
            () => ApplySeek(requested.TotalSeconds));
    }

    private void SetPlaying(bool playing)
    {
        // No current track (nothing started, or a stale index
        // from a replaced queue): Play must not resume the
        // previous queue's source.
        if (!TransportLogic.HasCurrent(_queueIndex, _queue.Count))
            return;
        if (playing) _player.Play(); else _player.Pause();
        _playing = playing;
        // Pausing is where the place matters most: save it
        // now rather than at the next periodic tick (which
        // only runs while playing).
        if (!playing)
            SaveQueue(CurrentPositionMsForSave());
        UpdateTransport();
    }

    // A-B repeat: Set A marks the passage start, Set B the
    // end (rejected unless TransportLogic.IsValidAbRepeat),
    // and a 250 ms poll jumps back to A at B. Points are
    // keyed to the queue index and path they were set on,
    // so a following track is never looped by them.
    private bool AbKeyMatchesCurrent() =>
        TransportLogic.HasCurrent(_queueIndex, _queue.Count) &&
        _abQueueIndex == _queueIndex &&
        string.Equals(
            _abPath, _queue[_queueIndex].Path,
            StringComparison.OrdinalIgnoreCase);

    private void RefreshAbUi(bool hasCurrent)
    {
        SetAButton.IsEnabled = hasCurrent;
        SetBButton.IsEnabled = hasCurrent &&
            _abStartSeconds != null && AbKeyMatchesCurrent();
        ClearAbButton.IsEnabled = _abStartSeconds != null;
        AbText.Text = "";
        if (_abStartSeconds is double start &&
            AbKeyMatchesCurrent())
        {
            AbText.Text = _abEndSeconds is double end
                ? $"A-B loop {FormatAbTime(start)} - " +
                  FormatAbTime(end)
                : $"A set at {FormatAbTime(start)}; " +
                  "play to B and click Set B";
        }
    }

    private static string FormatAbTime(double seconds) =>
        TimeSpan.FromSeconds(Math.Max(0, seconds))
            .ToString(@"m\:ss");

    private void OnSetAClicked(object sender, RoutedEventArgs e)
    {
        MediaPlaybackSession session = _player.PlaybackSession;
        if (!TransportLogic.HasCurrent(_queueIndex, _queue.Count) ||
            !session.CanSeek ||
            session.NaturalDuration <= TimeSpan.Zero)
            return;
        _abStartSeconds = session.Position.TotalSeconds;
        _abEndSeconds = null;
        _abQueueIndex = _queueIndex;
        _abPath = _queue[_queueIndex].Path;
        if (!_abTimerWired)
        {
            _abTimer.Tick += (_, _) => EnforceAbRepeat();
            _abTimerWired = true;
        }
        _abTimer.Start();
        RefreshAbUi(true);
    }

    private void OnSetBClicked(object sender, RoutedEventArgs e)
    {
        MediaPlaybackSession session = _player.PlaybackSession;
        if (_abStartSeconds is not double start ||
            !AbKeyMatchesCurrent() || !session.CanSeek ||
            !TransportLogic.IsValidAbRepeat(
                start, session.Position.TotalSeconds,
                session.NaturalDuration.TotalSeconds))
            return;
        _abEndSeconds = session.Position.TotalSeconds;
        RefreshAbUi(true);
    }

    private void OnClearAbClicked(object sender, RoutedEventArgs e)
    {
        _abStartSeconds = null;
        _abEndSeconds = null;
        _abQueueIndex = -1;
        _abPath = "";
        _abTimer.Stop();
        RefreshAbUi(
            TransportLogic.HasCurrent(_queueIndex, _queue.Count));
    }

    private void EnforceAbRepeat()
    {
        if (_abStartSeconds is not double start ||
            _abEndSeconds is not double end ||
            !AbKeyMatchesCurrent())
            return;
        MediaPlaybackSession session = _player.PlaybackSession;
        if (session.CanSeek &&
            TransportLogic.ShouldLoopAbRepeat(
                session.Position.TotalSeconds, start, end))
            session.Position = TimeSpan.FromSeconds(start);
    }

    private void OnPlayPauseClicked(object sender, RoutedEventArgs e) =>
        SetPlaying(!_playing);

    private void OnSeekBackClicked(object sender, RoutedEventArgs e) =>
        SeekBy(-TransportLogic.SeekSkipStepSeconds);

    private void OnSeekForwardClicked(
        object sender, RoutedEventArgs e) =>
        SeekBy(TransportLogic.SeekSkipStepSeconds);

    // Fixed-step seek from the session's live position (not a
    // possibly stale readout), clamped by TransportLogic.
    // No current track, an unseekable source, or an unknown
    // duration (live/zero-sample) makes the click a no-op,
    // exactly as Play/Pause refuse without a current track.
    // Play/pause state is left untouched.
    private void SeekBy(double deltaSeconds)
    {
        MediaPlaybackSession session = _player.PlaybackSession;
        if (!TransportLogic.HasCurrent(_queueIndex, _queue.Count) ||
            !session.CanSeek ||
            session.NaturalDuration <= TimeSpan.Zero)
            return;
        session.Position = TimeSpan.FromSeconds(
            TransportLogic.SeekSkipTargetSeconds(
                session.Position.TotalSeconds, deltaSeconds,
                session.NaturalDuration.TotalSeconds));
    }

    // Keyboard accelerators (MainWindow.xaml): each one calls
    // exactly the path its button calls, so the guards are the
    // same - SetPlaying refuses without a current track,
    // PreviousAsync decides restart vs step-back (play history
    // included), and MoveToQueueItemAsync ignores the -1
    // EffectiveManualNextIndex returns when Next is
    // unavailable. Handled is set so the chord does not also
    // reach the focused control (e.g. Ctrl+Left/Right moving
    // a list selection as well as changing track).
    private void OnPlayPauseAccelerator(
        KeyboardAccelerator sender,
        KeyboardAcceleratorInvokedEventArgs args)
    {
        args.Handled = true;
        SetPlaying(!_playing);
    }

    private async void OnPreviousAccelerator(
        KeyboardAccelerator sender,
        KeyboardAcceleratorInvokedEventArgs args)
    {
        args.Handled = true;
        await PreviousAsync();
    }

    private async void OnNextAccelerator(
        KeyboardAccelerator sender,
        KeyboardAcceleratorInvokedEventArgs args)
    {
        args.Handled = true;
        await MoveToQueueItemAsync(EffectiveManualNextIndex());
    }

    private void OnMuteAccelerator(
        KeyboardAccelerator sender,
        KeyboardAcceleratorInvokedEventArgs args)
    {
        args.Handled = true;
        _muted = !_muted;
        ApplyVolume(save: true);
    }

    private void OnVolumeUpAccelerator(
        KeyboardAccelerator sender,
        KeyboardAcceleratorInvokedEventArgs args)
    {
        args.Handled = true;
        StepVolume(+1);
    }

    private void OnVolumeDownAccelerator(
        KeyboardAccelerator sender,
        KeyboardAcceleratorInvokedEventArgs args)
    {
        args.Handled = true;
        StepVolume(-1);
    }

    // One keyboard volume step. Stepping up while muted
    // unmutes (the user is asking for sound, as with the
    // slider drag); stepping down keeps mute, so a muted
    // player cannot start sounding from a volume-down press.
    private void StepVolume(int steps)
    {
        _volumePercent = TransportLogic.SteppedVolumePercent(
            _volumePercent, steps);
        if (steps > 0 && _volumePercent > 0) _muted = false;
        ApplyVolume(save: true);
    }

    private void PopPlayHistory(int index)
    {
        if (_playHistory.Count > 0 &&
            _playHistory[_playHistory.Count - 1] == index)
            _playHistory.RemoveAt(_playHistory.Count - 1);
    }

    private async Task MoveToQueueItemAsync(
        int index, bool viaPreviousHistory = false)
    {
        if (index < 0 || index >= _queue.Count) return;
        // Inside the rolling window: switch within the playback
        // list (the preloaded next item is already open).
        if (_playbackList != null && FindInList(index) is { } track)
        {
            int listIndex = _listTracks.IndexOf(track);
            // This immediate switch is the user's latest transport
            // intent, so it must supersede async work still in
            // flight: without the generation bump, a slow
            // PlayQueueItemAsync prepare started before this
            // Next/Previous (e.g. a library click on a large .fls)
            // completes afterwards, still sees its generation as
            // current, and replaces the source -- silently undoing
            // the Next/Previous. The bump also discards a stale
            // preload append; OnCurrentItemChanged starts a fresh
            // preload for the new current track. Record the new
            // index now rather than waiting for that event, so a
            // rapid second Next/Previous advances from the track
            // just switched to instead of re-targeting it, and the
            // transport readout is correct immediately.
            ++_generation;
            int previousIndex = _queueIndex;
            _queueIndex = index;
            _playbackList.MoveTo((uint)listIndex);
            if (viaPreviousHistory)
                PopPlayHistory(index);
            else
                TransportLogic.PushPlayHistory(
                    _playHistory, previousIndex, index,
                    _queue.Count);
            _player.Play();
            _playing = true;
            // Latest transport intent: supersede a playlist still
            // resolving its paths (synchronous branch, so bumping
            // after MoveTo cannot interleave with its completion).
            ++_playIntentGeneration;
            UpdateTransport();
            return;
        }
        await PlayQueueItemAsync(
            index, recordHistory: !viaPreviousHistory,
            popHistory: viaPreviousHistory);
    }

    // Previous restarts the current track once it is past the
    // restart threshold and steps back only near the track
    // start: to the track actually played before this one
    // (the play history, so under shuffle it is the track
    // just heard, including from queue index 0), or to the
    // queue-previous item when no history exists yet.
    // TransportLogic.PreviousActionFor decides, shared by the
    // in-window button and the SMTC Previous command so the two
    // cannot disagree. Restarting seeks within the loaded item:
    // play/pause state is preserved, as on Android.
    private async Task PreviousAsync()
    {
        int historyTarget = TransportLogic.HistoryPreviousIndex(
            _playHistory, _queueIndex, _queue.Count);
        switch (TransportLogic.PreviousActionFor(
            _queueIndex, _queue.Count,
            _player.PlaybackSession.Position, historyTarget))
        {
            case TransportLogic.PreviousAction.PreviousTrack:
                await MoveToQueueItemAsync(
                    historyTarget >= 0
                        ? historyTarget
                        : _queueIndex - 1,
                    viaPreviousHistory: historyTarget >= 0);
                break;
            case TransportLogic.PreviousAction.RestartCurrent:
                // A degenerate source that cannot seek (a .fls
                // reporting zero samples sets CanSeek false in
                // FlitzStreamSource) cannot restart; leave it
                // playing rather than throwing on the seek.
                if (!_player.PlaybackSession.CanSeek) break;
                // Latest transport intent, exactly as the
                // in-window switch in MoveToQueueItemAsync: a
                // slow prepare or playlist load started before
                // this press must not complete afterwards and
                // undo the restart. The generation bump also
                // discards a preload append still in flight, and
                // a seek raises no CurrentItemChanged to start a
                // fresh one, so restart the preload explicitly
                // (it no-ops when the next item is already in
                // the list).
                ++_generation;
                ++_playIntentGeneration;
                _player.PlaybackSession.Position = TimeSpan.Zero;
                _pendingRestorePositionMs = 0;
                _pendingRestoreQueueIndex = -1;
                SaveQueue();
                UpdateTransport();
                StartPreloadNext(_generation);
                break;
        }
    }

    private async void OnPreviousClicked(object sender, RoutedEventArgs e) =>
        await PreviousAsync();

    private async void OnNextClicked(object sender, RoutedEventArgs e) =>
        await MoveToQueueItemAsync(EffectiveManualNextIndex());

    // Flyout repeat/shuffle requests, raised off the UI
    // thread like ButtonPressed: capture, marshal, then apply
    // through OnRepeatShuffleChanged - the same persistence,
    // stale-preload drop and re-push the in-window buttons
    // use. An unrecognised or already-current request changes
    // nothing but still re-pushes via UpdateTransport, so the
    // flyout cannot keep showing a state playback will not
    // follow (the documented ignore-and-republish pattern).
    private void OnSmtcAutoRepeatModeChangeRequested(
        SystemMediaTransportControls sender,
        AutoRepeatModeChangeRequestedEventArgs args)
    {
        TransportLogic.SmtcRepeatMode requested =
            args.RequestedAutoRepeatMode switch
            {
                MediaPlaybackAutoRepeatMode.List =>
                    TransportLogic.SmtcRepeatMode.List,
                MediaPlaybackAutoRepeatMode.Track =>
                    TransportLogic.SmtcRepeatMode.Track,
                MediaPlaybackAutoRepeatMode.None =>
                    TransportLogic.SmtcRepeatMode.None,
                // Outside the named modes: RepeatModeFromSmtc
                // returns null for it and the request is
                // ignored below.
                _ => (TransportLogic.SmtcRepeatMode)(-1),
            };
        DispatcherQueue.TryEnqueue(() =>
        {
            TransportLogic.RepeatMode? mode =
                TransportLogic.RepeatModeFromSmtc(requested);
            if (mode == null || mode == _repeatMode)
            {
                UpdateTransport();
                return;
            }
            _repeatMode = mode.Value;
            OnRepeatShuffleChanged();
        });
    }

    private void OnSmtcShuffleEnabledChangeRequested(
        SystemMediaTransportControls sender,
        ShuffleEnabledChangeRequestedEventArgs args)
    {
        bool requested = args.RequestedShuffleEnabled;
        DispatcherQueue.TryEnqueue(() =>
        {
            if (requested == _shuffleEnabled)
            {
                UpdateTransport();
                return;
            }
            _shuffleEnabled = requested;
            _shuffleNextIndex = -1;
            _shuffleForQueueIndex = -1;
            OnRepeatShuffleChanged();
        });
    }

    // Repeat/shuffle can be preset before any queue exists (as on
    // Android) and survive opening one; with a current track the
    // preloaded next item must be re-chosen under the new
    // setting, or gapless advance would follow the old one.
    private void OnRepeatClicked(object sender, RoutedEventArgs e)
    {
        _repeatMode = TransportLogic.NextRepeatMode(_repeatMode);
        OnRepeatShuffleChanged();
    }

    private void OnShuffleClicked(object sender, RoutedEventArgs e)
    {
        _shuffleEnabled = ShuffleButton.IsChecked == true;
        _shuffleNextIndex = -1;
        _shuffleForQueueIndex = -1;
        OnRepeatShuffleChanged();
    }

    // Cycles off -> 15 -> 30 -> 45 -> 60 -> end of track ->
    // off, mirroring Android P59. Arming is allowed before
    // any queue exists, like repeat/shuffle presets.
    private void OnSleepClicked(object sender, RoutedEventArgs e)
    {
        _sleepMinutes = _sleepMinutes switch
        {
            0 => 15,
            15 => 30,
            30 => 45,
            45 => 60,
            60 => -1,
            _ => 0,
        };
        _sleepTimer.Stop();
        _sleepAtEndOfTrack = _sleepMinutes < 0;
        if (_sleepMinutes > 0)
        {
            _sleepTimer.Interval =
                TimeSpan.FromMinutes(_sleepMinutes);
            _sleepTimer.Start();
        }
        UpdateTransport();
    }

    // Timed expiry and end-of-track share this: disarm first
    // (so the label reads off), then pause through the same
    // SetPlaying path as the button, which also saves the
    // queue position. Already paused: just disarm.
    private void OnSleepTimerFired()
    {
        _sleepTimer.Stop();
        _sleepMinutes = 0;
        _sleepAtEndOfTrack = false;
        if (_playing) SetPlaying(false);
        else UpdateTransport();
    }

    private void OnRepeatShuffleChanged()
    {
        SaveRepeatShuffle();
        DropStaleNextItem(EffectiveAutomaticNextIndex());
        UpdateTransport();
        StartPreloadNext(_generation);
    }

    // Best-effort persistence, exactly as the output setting:
    // unpackaged/debug runs may have no LocalSettings, and the
    // settings then simply do not persist. (The queue itself is
    // not restored on Windows, unlike Android.)
    private void RestoreRepeatShuffle()
    {
        try
        {
            var values = ApplicationData.Current.LocalSettings.Values;
            if (values["RepeatMode"] is int repeat &&
                repeat >= (int)TransportLogic.RepeatMode.Off &&
                repeat <= (int)TransportLogic.RepeatMode.One)
                _repeatMode = (TransportLogic.RepeatMode)repeat;
            if (values["ShuffleEnabled"] is bool shuffle)
                _shuffleEnabled = shuffle;
        }
        catch
        {
            // See RestoreOutputSetting.
        }
    }

    private void SaveRepeatShuffle()
    {
        try
        {
            var values = ApplicationData.Current.LocalSettings.Values;
            values["RepeatMode"] = (int)_repeatMode;
            values["ShuffleEnabled"] = _shuffleEnabled;
        }
        catch
        {
            // Persistence is best-effort; see RestoreRepeatShuffle.
        }
    }

    // Moving the slider while muted unmutes: the user is
    // plainly asking for that level, and leaving mute on
    // would make the drag appear to do nothing.
    private void OnVolumeValueChanged(
        object sender, RangeBaseValueChangedEventArgs e)
    {
        if (_updatingVolumeSlider) return;
        _volumePercent = e.NewValue;
        if (_volumePercent > 0) _muted = false;
        ApplyVolume(save: true);
    }

    private void OnMuteClicked(object sender, RoutedEventArgs e)
    {
        _muted = MuteButton.IsChecked == true;
        ApplyVolume(save: true);
    }

    // Single place that pushes volume state to the player and
    // reflects it in the controls, so restore, slider, and
    // mute can never disagree. The slider position survives
    // mute, so unmuting returns to the previous level.
    private void ApplyVolume(bool save)
    {
        _player.Volume =
            TransportLogic.VolumePercentToGain(_volumePercent);
        _player.IsMuted = _muted;
        _updatingVolumeSlider = true;
        VolumeSlider.Value = TransportLogic.GainToVolumePercent(
            TransportLogic.VolumePercentToGain(_volumePercent));
        _updatingVolumeSlider = false;
        MuteButton.IsChecked = _muted;
        VolumeText.Text =
            TransportLogic.VolumeLabel(_volumePercent, _muted);
        if (save) SaveVolume();
    }

    // Best-effort persistence, exactly as repeat/shuffle: a
    // corrupt or out-of-range saved percent is clamped by
    // the gain mapping, a non-finite one falls back to
    // unity, and no saved value leaves the unity default.
    private void RestoreVolume()
    {
        try
        {
            var values = ApplicationData.Current.LocalSettings.Values;
            if (values["VolumePercent"] is double percent)
                _volumePercent = percent;
            if (values["Muted"] is bool muted)
                _muted = muted;
        }
        catch
        {
            // See RestoreOutputSetting.
        }
        ApplyVolume(save: false);
    }

    private void SaveVolume()
    {
        try
        {
            var values = ApplicationData.Current.LocalSettings.Values;
            values["VolumePercent"] = _volumePercent;
            values["Muted"] = _muted;
        }
        catch
        {
            // Persistence is best-effort; see RestoreVolume.
        }
    }

    private void OnSpeedClicked(object sender, RoutedEventArgs e)
    {
        // Cycle from the rate the player actually reports, then
        // label from the rate it reports back, so the button
        // never claims a speed the player did not accept.
        _player.PlaybackRate =
            PlaybackSpeedLogic.Next(_player.PlaybackRate);
        SpeedButton.Content =
            PlaybackSpeedLogic.Label(_player.PlaybackRate);
    }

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
                    await MoveToQueueItemAsync(
                        EffectiveManualNextIndex());
                    break;
                case SystemMediaTransportControlsButton.Previous:
                    await PreviousAsync();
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
            // Reaching here with an effective next track means
            // preload had not appended it (prepare failure, a track
            // shorter than its successor's prepare time, or the
            // shuffle pick already sitting elsewhere in the
            // window): fall back to a direct play, which also
            // surfaces prepare errors.
            // Sleep end-of-track on the fallback paths below
            // (repeat-one restart, direct-play next): pause
            // instead of advancing. Queue-end (nextIndex < 0)
            // already stops, so it needs no special case.
            if (_sleepAtEndOfTrack &&
                EffectiveAutomaticNextIndex() >= 0)
            {
                OnSleepTimerFired();
                return;
            }
            int nextIndex = EffectiveAutomaticNextIndex();
            if (nextIndex >= 0 && nextIndex == _queueIndex &&
                TransportLogic.HasCurrent(_queueIndex, _queue.Count))
            {
                // Repeat-one (or a single-track repeat): restart
                // the loaded item. A degenerate source that cannot
                // seek is replayed from a fresh prepare instead of
                // throwing on the seek. This restart is not
                // gapless - no duplicate was preloaded - and is
                // not claimed to be.
                if (_player.PlaybackSession.CanSeek)
                {
                    _player.PlaybackSession.Position = TimeSpan.Zero;
                    _player.Play();
                    _playing = true;
                    SaveQueue();
                    UpdateTransport();
                }
                else
                {
                    await PlayQueueItemAsync(
                        nextIndex, currentEnded: true);
                }
            }
            else if (nextIndex >= 0 &&
                     FollowingTrack()?.QueueIndex != nextIndex)
            {
                await PlayQueueItemAsync(
                    nextIndex, currentEnded: true);
            }
            else if (nextIndex < 0)
            {
                _playing = false;
                // Queue finished: record the end position, so
                // the next launch restores this track at its
                // beginning (RestoredPositionMs), not seconds
                // from the end where the periodic save left it.
                SaveQueue(CurrentPositionMsForSave());
                UpdateTransport();
            }
            // Otherwise the effective next is already the
            // following item and the list's own advance owns the
            // transition; nothing to do here.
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

    // A probe result is only about the track/endpoint it ran on;
    // re-run on track change so the text never describes the
    // previous track's format as current.
    private void RefreshExclusiveProbeIfEnabled()
    {
        if (ExclusiveToggle.IsOn)
            RunExclusiveProbe();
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
        string period = result.DefaultPeriodMs is double defaultMs
            ? $" Device period: {defaultMs:0.0} ms default" +
              (result.MinPeriodMs is double minMs
                  ? $", {minMs:0.0} ms minimum." : ".")
            : "";
        // With no .fls track format known (nothing loaded, or a
        // common-format track whose PCM format the shell does not
        // know) the probe above ran on an assumed format; say so,
        // or the result reads as a claim about the current track.
        string assumed = haveTrackFormat
            ? ""
            : " (assumed 48000 Hz, 2 ch, 16-bit; no .fls track " +
              "format loaded)";
        OutputText.Text =
            $"Exclusive probe: {result.Message}{assumed}.{period} " +
            "Playback remains shared until the exclusive render " +
            "pipeline lands.";
    }
}
