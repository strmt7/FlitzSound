using System;
using System.Collections.Generic;

namespace FlitzSound.App;

/// <summary>
/// Playback-speed cycle for the transport speed button,
/// mirroring the Android player's speeds. Every speed is an
/// exact binary fraction, so equality against the player's
/// reported PlaybackRate is safe; an unknown rate (set by
/// anything else) restarts the cycle at unity rather than
/// guessing a neighbour. Non-unity rates resample and are
/// honestly not bit-perfect; shared-mode MediaPlayer never
/// claimed otherwise. Pure logic, link-compiled by the tests
/// like the rest of this file.
/// </summary>
internal static class PlaybackSpeedLogic
{
    internal static readonly double[] Speeds =
        { 0.5, 0.75, 1.0, 1.25, 1.5, 2.0 };

    internal static double Next(double current)
    {
        int index = Array.IndexOf(Speeds, current);
        return index < 0
            ? 1.0
            : Speeds[(index + 1) % Speeds.Length];
    }

    internal static string Label(double speed) =>
        speed.ToString(
            "0.##",
            System.Globalization.CultureInfo.InvariantCulture)
        + "\u00d7";
}

/// <summary>
/// Playback status as the transport UI and the system media
/// transport controls report it. Kept free of
/// Windows.Media.MediaPlaybackStatus so this file stays
/// dependency-light and link-compilable by the test project,
/// exactly as with LibraryLogic.cs and PlaylistCodec.cs;
/// MainWindow maps it to the Windows enum.
/// </summary>
internal enum TransportStatus
{
    Stopped,
    Playing,
    Paused,
}

/// <summary>
/// Everything UpdateTransport derives from the queue position:
/// button enablement, the "Track n of m" label, and the
/// reported playback status.
/// </summary>
internal sealed record TransportState(
    bool HasCurrent,
    bool PreviousEnabled,
    bool NextEnabled,
    string QueueText,
    TransportStatus Status);

/// <summary>
/// What MainWindow pushes to the system media transport
/// controls as the playback timeline: whether a timeline is
/// present at all, the clamped position and duration to
/// display, and whether the system controls may seek (the
/// seek range is the whole track when Seekable, and a
/// zero-width range at Position when not). Absent carries
/// zero position/duration, which clears any stale timeline
/// the previous track left in the system flyout.
/// </summary>
internal sealed record SmtcTimeline(
    bool Present,
    TimeSpan Position,
    TimeSpan Duration,
    bool Seekable);

internal static class TransportLogic
{
    /// <summary>
    /// A-B repeat: loop one passage of the current track
    /// (practice, language study, re-hearing a phrase);
    /// mirrors Android AbRepeatLogic (P68). Pure so the loop
    /// bounds are unit-testable. A loop needs at least
    /// AbRepeatMinLoopSeconds between the points so a stray
    /// double-click cannot trap playback in a sub-second
    /// stutter; a non-positive or NaN duration means
    /// unknown/live and applies no end bound. NaN points or
    /// position never validate and never loop.
    /// </summary>
    internal const double AbRepeatMinLoopSeconds = 1;

    internal static bool IsValidAbRepeat(
        double startSeconds, double endSeconds,
        double durationSeconds) =>
        !double.IsNaN(startSeconds) &&
        !double.IsNaN(endSeconds) &&
        startSeconds >= 0 &&
        endSeconds - startSeconds >= AbRepeatMinLoopSeconds &&
        (durationSeconds <= 0 || double.IsNaN(durationSeconds) ||
         endSeconds <= durationSeconds);

    /// <summary>
    /// Queue-view row prefix: the current track is marked, the
    /// rest carry their 1-based queue position. A stale or
    /// not-started index marks nothing.
    /// </summary>
    internal static string QueueRowPrefix(
        int index, int queueIndex) =>
        index == queueIndex ? "Now: " : $"{index + 1}. ";

    /// <summary>
    /// Whether a queue row may be removed from the queue view:
    /// in range, and strictly after the current track, so the
    /// current index and the prepared previous/current items
    /// never move (the caller evicts and re-prepares the
    /// following item). With nothing current (empty, not
    /// started, or a stale index) any in-range row may go:
    /// no loaded track's position depends on it.
    /// </summary>
    internal static bool CanRemoveFromQueue(
        int index, int queueIndex, int queueCount) =>
        index >= 0 && index < queueCount &&
        (!HasCurrent(queueIndex, queueCount) || index > queueIndex);

    /// <summary>
    /// True once playback reaches B and must jump back to A.
    /// A degenerate (too-short) loop never fires.
    /// </summary>
    internal static bool ShouldLoopAbRepeat(
        double positionSeconds, double startSeconds,
        double endSeconds) =>
        !double.IsNaN(positionSeconds) &&
        endSeconds - startSeconds >= AbRepeatMinLoopSeconds &&
        positionSeconds >= endSeconds;

    /// <summary>
    /// A queue position names a current track only inside the
    /// queue. Both out-of-range sides occur in MainWindow: -1
    /// before anything has played (including a replaced queue
    /// whose first track failed to prepare), and a stale index
    /// at or past the end after a shorter queue replaced a
    /// longer one and its first track failed to prepare, which
    /// leaves the old index untouched. Neither may be shown as
    /// a track position, enable Previous/Next, report Paused,
    /// or let Play resume the previous queue's source.
    /// </summary>
    internal static bool HasCurrent(int queueIndex, int queueCount) =>
        queueIndex >= 0 && queueIndex < queueCount;

    /// <summary>
    /// Fixed-step seek (-10s/+10s) for long tracks, where
    /// dragging a position slider cannot land precisely;
    /// mirrors Android SeekSkipLogic (P66). Pure so clamping
    /// is unit-testable. A non-positive or NaN duration means
    /// unknown/live: only the start bound applies (the UI
    /// handler still refuses to seek then). NaN position or
    /// delta counts as zero; the result is clamped to
    /// [0, duration] when the duration is known, so seeking
    /// past either end lands on the bound, never wraps.
    /// </summary>
    internal const double SeekSkipStepSeconds = 10;

    internal static double SeekSkipTargetSeconds(
        double positionSeconds, double deltaSeconds,
        double durationSeconds)
    {
        double position = double.IsNaN(positionSeconds)
            ? 0
            : Math.Max(0, positionSeconds);
        double delta = double.IsNaN(deltaSeconds)
            ? 0
            : deltaSeconds;
        double moved = Math.Max(0, position + delta);
        return durationSeconds > 0
            ? Math.Min(moved, durationSeconds)
            : moved;
    }

    /// <summary>What pressing Previous does.</summary>
    internal enum PreviousAction
    {
        /// <summary>No current track: Previous does nothing.</summary>
        None,

        /// <summary>Seek the current track back to its start.</summary>
        RestartCurrent,

        /// <summary>Step to the previous queue item.</summary>
        PreviousTrack,
    }

    /// <summary>
    /// How far into a track Previous still steps to the previous
    /// queue item instead of restarting the current one. Matches
    /// the Android player's Media3 seekToPrevious default
    /// (maxSeekToPreviousPosition, 3 s) so both players' Previous
    /// - in-window and system controls alike - behave the same.
    /// </summary>
    internal static readonly TimeSpan PreviousRestartThreshold =
        TimeSpan.FromSeconds(3);

    /// <summary>
    /// Standard transport semantics for Previous: step to the
    /// previous queue item only when one exists and the current
    /// track has barely started; otherwise restart the current
    /// track. The old behaviour always stepped back (and was
    /// disabled on the first or only track), so mid-track there
    /// was no way to restart a track at all - Windows has no
    /// seek bar - and on a single-track queue Previous never
    /// did anything.
    /// </summary>
    internal static PreviousAction PreviousActionFor(
        int queueIndex, int queueCount, TimeSpan position) =>
        PreviousActionFor(queueIndex, queueCount, position, -1);

    /// <summary>
    /// Previous with a play history: near the track start it
    /// steps to the track actually played before this one
    /// (historyPreviousIndex, -1 when none), falling back to
    /// the queue-previous item only when no history exists.
    /// Without this, Previous under shuffle stepped to the
    /// queue-previous track - a track the user may not have
    /// heard at all - and at queue index 0 it could only
    /// restart, even when shuffle had just arrived there from
    /// another track. Past the restart threshold it still
    /// restarts the current track, history or not.
    /// </summary>
    internal static PreviousAction PreviousActionFor(
        int queueIndex, int queueCount, TimeSpan position,
        int historyPreviousIndex) =>
        !HasCurrent(queueIndex, queueCount)
            ? PreviousAction.None
            : position <= PreviousRestartThreshold &&
              (HasCurrent(historyPreviousIndex, queueCount) &&
                   historyPreviousIndex != queueIndex ||
               queueIndex > 0)
                ? PreviousAction.PreviousTrack
                : PreviousAction.RestartCurrent;

    /// <summary>Most play-history entries kept; older ones
    /// drop off. Bounds memory on an endless shuffle/repeat
    /// session while keeping far more back-steps than a user
    /// will press.</summary>
    internal const int PlayHistoryLimit = 512;

    /// <summary>
    /// The track Previous steps to from the play history (a
    /// stack whose last entry is the most recently played
    /// track before the current one), or -1 when the history
    /// is empty or its top no longer names a different queue
    /// item. Only the top is consulted: entries below it were
    /// valid when pushed, and the caller clears the whole
    /// history when the queue is replaced, so a stale top
    /// means no usable history rather than a reason to dig.
    /// </summary>
    internal static int HistoryPreviousIndex(
        IReadOnlyList<int> history, int queueIndex,
        int queueCount)
    {
        if (history.Count == 0) return -1;
        int top = history[history.Count - 1];
        return HasCurrent(top, queueCount) && top != queueIndex
            ? top
            : -1;
    }

    /// <summary>
    /// Records that playback moved from previousIndex to
    /// queueIndex, so Previous can return to previousIndex.
    /// No-ops for a move from nowhere (first play, restored
    /// queue), a same-track restart (repeat-one), an index
    /// outside the queue, or a duplicate of the current top
    /// (which would make one Previous press appear to do
    /// nothing). The oldest entries drop past the limit.
    /// </summary>
    internal static void PushPlayHistory(
        List<int> history, int previousIndex, int queueIndex,
        int queueCount)
    {
        if (!HasCurrent(previousIndex, queueCount) ||
            previousIndex == queueIndex ||
            (history.Count > 0 &&
             history[history.Count - 1] == previousIndex))
            return;
        history.Add(previousIndex);
        while (history.Count > PlayHistoryLimit)
            history.RemoveAt(0);
    }

    /// <summary>
    /// Where a seek-bar scrub lands, in seconds. The Windows
    /// player had no seek bar at all (the Android player has
    /// one), so mid-track there was no way to move within a
    /// track except Previous-restart to zero. A scrub value
    /// outside the track - the slider maximum still holds the
    /// previous, longer track's duration across a transition,
    /// or a keyboard step past either end - clamps into
    /// [0, duration] instead of throwing on the Position set;
    /// an unknown/zero duration or a non-finite request seeks
    /// nowhere (0), matching the disabled slider.
    /// </summary>
    internal static double SeekTargetSeconds(
        double requestedSeconds, double durationSeconds)
    {
        if (!double.IsFinite(requestedSeconds) ||
            !double.IsFinite(durationSeconds) ||
            durationSeconds <= 0)
            return 0;
        return Math.Clamp(requestedSeconds, 0, durationSeconds);
    }

    /// <summary>
    /// "m:ss" (or "h:mm:ss" past an hour) for the seek-bar
    /// position/duration readout, mirroring the Android
    /// player's formatTime. Negative or non-finite input -
    /// an unknown duration before the item opens - reads
    /// "0:00", never a negative or NaN label.
    /// </summary>
    internal static string FormatTimeSeconds(double seconds)
    {
        if (!double.IsFinite(seconds) || seconds <= 0)
            return "0:00";
        long total = (long)seconds;
        long hours = total / 3600;
        long minutes = total % 3600 / 60;
        long secs = total % 60;
        return hours > 0
            ? $"{hours}:{minutes:D2}:{secs:D2}"
            : $"{minutes}:{secs:D2}";
    }

    /// <summary>Repeat setting, mirroring the Android player's
    /// Media3 repeat modes (off / all / one). The Windows player
    /// had no repeat or shuffle at all: playback always stopped
    /// at the end of the queue and always advanced in order.</summary>
    internal enum RepeatMode
    {
        Off,
        All,
        One,
    }

    /// <summary>The Repeat button cycle: off -> all -> one -> off,
    /// as on Android.</summary>
    internal static RepeatMode NextRepeatMode(RepeatMode mode) =>
        mode switch
        {
            RepeatMode.Off => RepeatMode.All,
            RepeatMode.All => RepeatMode.One,
            _ => RepeatMode.Off,
        };

    /// <summary>Repeat mode as the system transport controls
    /// name it (MediaPlaybackAutoRepeatMode: None / Track /
    /// List). Kept as its own enum because the numeric values
    /// do NOT line up with RepeatMode: the system orders Track
    /// (1) before List (2), this player orders All (1) before
    /// One (2), so a cast either way would silently swap
    /// repeat-all and repeat-one in the flyout. Conversion is
    /// by name only, in the two functions below.</summary>
    internal enum SmtcRepeatMode
    {
        None,
        Track,
        List,
    }

    /// <summary>The system-controls name for a repeat mode;
    /// an out-of-range internal value (corrupt state) reads as
    /// no repeat rather than claiming a repeat that automatic
    /// advance will not perform.</summary>
    internal static SmtcRepeatMode SmtcRepeatModeFor(
        RepeatMode mode) =>
        mode switch
        {
            RepeatMode.All => SmtcRepeatMode.List,
            RepeatMode.One => SmtcRepeatMode.Track,
            _ => SmtcRepeatMode.None,
        };

    /// <summary>The repeat mode a system-controls change
    /// request asks for, or null for a value outside the three
    /// named modes: the caller then keeps its current mode and
    /// re-pushes it, instead of guessing (turning repeat off
    /// on an unrecognised request would lose the setting).</summary>
    internal static RepeatMode? RepeatModeFromSmtc(
        SmtcRepeatMode mode) =>
        mode switch
        {
            SmtcRepeatMode.None => RepeatMode.Off,
            SmtcRepeatMode.List => RepeatMode.All,
            SmtcRepeatMode.Track => RepeatMode.One,
            _ => null,
        };

    private static bool ValidShuffleNext(
        int queueIndex, int queueCount, int shuffleNextIndex) =>
        shuffleNextIndex >= 0 && shuffleNextIndex < queueCount &&
        shuffleNextIndex != queueIndex;

    /// <summary>
    /// The queue index automatic end-of-track advance moves to,
    /// or -1 to stop. Repeat-one (and repeat-all/shuffle on a
    /// single-track queue) returns the current index: the caller
    /// restarts the loaded item instead of preloading a duplicate
    /// of it into the rolling window. A valid shuffle pick wins
    /// over sequential order; otherwise advance is sequential,
    /// wrapping to the first track only under repeat-all.
    /// </summary>
    internal static int AutomaticNextIndex(
        int queueIndex, int queueCount, RepeatMode repeat,
        int shuffleNextIndex)
    {
        if (!HasCurrent(queueIndex, queueCount)) return -1;
        if (repeat == RepeatMode.One) return queueIndex;
        if (ValidShuffleNext(queueIndex, queueCount, shuffleNextIndex))
            return shuffleNextIndex;
        if (queueIndex < queueCount - 1) return queueIndex + 1;
        return repeat == RepeatMode.All ? 0 : -1;
    }

    /// <summary>
    /// The queue index a manual Next press moves to, or -1 when
    /// Next is unavailable. Repeat-one does not trap manual Next
    /// on the current track (it governs automatic advance only),
    /// and a manual Next never targets the current track itself,
    /// so single-track repeat-all leaves Next disabled while
    /// automatic advance still repeats.
    /// </summary>
    internal static int ManualNextIndex(
        int queueIndex, int queueCount, RepeatMode repeat,
        int shuffleNextIndex)
    {
        int next = AutomaticNextIndex(
            queueIndex, queueCount,
            repeat == RepeatMode.One ? RepeatMode.Off : repeat,
            shuffleNextIndex);
        return next == queueIndex ? -1 : next;
    }

    /// <summary>
    /// Maps a roll below queueCount - 1 to a shuffle pick that
    /// is never the current track; -1 when no pick exists
    /// (no current track, or a single-track queue). Out-of-range
    /// rolls wrap, so the mapping is total.
    /// </summary>
    internal static int ShufflePick(
        int queueIndex, int queueCount, int roll)
    {
        if (!HasCurrent(queueIndex, queueCount) || queueCount < 2)
            return -1;
        int span = queueCount - 1;
        int slot = ((roll % span) + span) % span;
        return slot < queueIndex ? slot : slot + 1;
    }

    /// <summary>
    /// In-app volume, as a slider percent mapped to the
    /// MediaPlayer gain. The Windows player had no volume
    /// control at all - the player gain sat at its unity
    /// default and the only way to turn playback down was the
    /// system mixer, which scales every app. The default here
    /// is exactly that old behaviour (100%, unmuted, unity
    /// gain); anything below unity scales the samples, so the
    /// label says so plainly instead of letting a scaled
    /// output pass as untouched, mirroring the Android
    /// player's unity-volume check for its bit-perfect chain.
    /// A non-finite percent (a corrupt persisted setting)
    /// falls back to unity, never to silence or a throw on
    /// the gain set; out-of-range values clamp.
    /// </summary>
    internal static double VolumePercentToGain(double percent) =>
        double.IsFinite(percent)
            ? Math.Clamp(percent, 0, 100) / 100.0
            : 1.0;

    /// <summary>The slider percent for a gain, the inverse of
    /// VolumePercentToGain; non-finite gain reads as unity.</summary>
    internal static double GainToVolumePercent(double gain) =>
        double.IsFinite(gain)
            ? Math.Clamp(gain, 0, 1) * 100.0
            : 100.0;

    /// <summary>Whether playback reaches the output unscaled:
    /// unmuted at full percent. 99.6% displays rounded to
    /// 100% but is not unity, so this tests the percent
    /// itself, not the rounded label.</summary>
    internal static bool IsUnityVolume(double percent, bool muted) =>
        !muted && VolumePercentToGain(percent) == 1.0;

    /// <summary>The volume readout: muted wins over the
    /// percent (the slider position is kept for unmute), full
    /// percent is named unity, and anything below it is
    /// named scaled.</summary>
    internal static string VolumeLabel(double percent, bool muted)
    {
        if (muted) return "Volume: muted";
        double clamped = GainToVolumePercent(
            VolumePercentToGain(percent));
        long shown = (long)Math.Round(clamped);
        return IsUnityVolume(percent, muted)
            ? "Volume: 100% (unity)"
            : $"Volume: {shown}% (scaled, not unity)";
    }

    /// <summary>Percent one keyboard volume step moves
    /// (Ctrl+Up / Ctrl+Down): five slider steps, so the full
    /// range is twenty presses.</summary>
    internal const double VolumeStepPercent = 5;

    /// <summary>
    /// The volume percent after a keyboard step. Clamps into
    /// [0, 100] exactly as the gain mapping does, so stepping
    /// up at unity stays at unity (never past it into
    /// amplification this player does not offer) and stepping
    /// down at silence stays silent. A non-finite current
    /// percent (a corrupt persisted setting) steps from the
    /// unity fallback VolumePercentToGain uses.
    /// </summary>
    internal static double SteppedVolumePercent(
        double percent, int steps)
    {
        double current = GainToVolumePercent(
            VolumePercentToGain(percent));
        return Math.Clamp(
            current + steps * VolumeStepPercent, 0, 100);
    }

    /// <summary>
    /// Whether a file's name carries one of the supported
    /// audio extensions (MainWindow.AudioExtensions, the same
    /// list the file picker filters to). Shared by drag-and-
    /// drop and file activation, so both accept exactly the
    /// names the picker offers. The match is on the final
    /// extension only, case-insensitively, so
    /// "Song.FLAC" and "archive.tar.flac" count and
    /// "notes.flac.txt" does not. A name with no stem before
    /// the dot (".flac"), no dot at all, a trailing dot, or a
    /// blank name is not an audio file to open: Explorer drops
    /// and activations carry real file names, and guessing at
    /// near-misses would queue files the picker would never
    /// have offered.
    /// </summary>
    internal static bool IsSupportedAudioFileName(
        string? name, IReadOnlyList<string> extensions)
    {
        if (string.IsNullOrEmpty(name)) return false;
        int dot = name.LastIndexOf('.');
        if (dot <= 0 || dot == name.Length - 1) return false;
        string extension = name.Substring(dot);
        foreach (string supported in extensions)
        {
            if (string.Equals(extension, supported,
                    StringComparison.OrdinalIgnoreCase))
                return true;
        }
        return false;
    }

    internal static TransportState Compute(
        int queueIndex, int queueCount, bool playing) =>
        Compute(queueIndex, queueCount, playing,
            HasCurrent(queueIndex, queueCount) &&
                    queueIndex < queueCount - 1
                ? queueIndex + 1
                : -1);

    internal static TransportState Compute(
        int queueIndex, int queueCount, bool playing,
        int manualNextIndex)
    {
        bool hasCurrent = HasCurrent(queueIndex, queueCount);
        return new TransportState(
            HasCurrent: hasCurrent,
            // Previous restarts the current track when it is
            // the first/only one or already past the restart
            // threshold (PreviousActionFor), so it is enabled
            // whenever a track is current, like Play.
            PreviousEnabled: hasCurrent,
            // Next follows the effective manual target, so it
            // stays enabled at the last track under repeat-all
            // or shuffle, and only then.
            NextEnabled: hasCurrent && manualNextIndex >= 0 &&
                manualNextIndex < queueCount &&
                manualNextIndex != queueIndex,
            // The label only earns its place in a multi-track
            // queue, and only once a track is actually current:
            // before that it read "Track 0 of m" (or, with a
            // stale index, "Track 6 of 2").
            QueueText: hasCurrent && queueCount > 1
                ? $"Track {queueIndex + 1} of {queueCount}"
                : "",
            Status: !hasCurrent
                ? TransportStatus.Stopped
                : playing
                    ? TransportStatus.Playing
                    : TransportStatus.Paused);
    }

    /// <summary>
    /// What appending files to the end of the queue must do.
    /// With a current track, append only: playback, the
    /// preloaded next item, and every existing queue index
    /// are untouched. Without one (empty queue, or a stale
    /// index from a replaced queue), append-only tracks
    /// would be unreachable - Play requires a current track
    /// and selecting a library row replaces the queue - so
    /// the first appended track starts playing instead.
    /// </summary>
    internal enum QueueAppendOutcome
    {
        AppendOnly,
        AppendAndPlay,
    }

    internal static QueueAppendOutcome OnQueueAppend(
        int queueIndex, int queueCount) =>
        HasCurrent(queueIndex, queueCount)
            ? QueueAppendOutcome.AppendOnly
            : QueueAppendOutcome.AppendAndPlay;

    /// <summary>
    /// Where "Play files next" inserts: immediately after the
    /// current track, so the inserted files are next in queue
    /// order and every earlier index (previous, current) is
    /// untouched. Inserting after the last track is an append
    /// (index == count). Null when nothing is current (empty
    /// queue, not started, or a stale index from a replaced
    /// queue): there is no track to follow, so the caller
    /// appends and plays the first picked file instead of
    /// inserting at a guessed position.
    /// </summary>
    internal static int? PlayNextInsertIndex(
        int queueIndex, int queueCount) =>
        HasCurrent(queueIndex, queueCount)
            ? queueIndex + 1
            : null;

    /// <summary>
    /// Whether the track loaded in the player is still the track
    /// the queue slot at the current index names. Object identity
    /// covers a queue rebuilt from the same library entries; equal
    /// non-empty paths cover a queue rebuilt from fresh
    /// StorageFile objects for the same files (a playlist resolves
    /// paths anew). Empty paths never match: broker-granted files
    /// can carry no path, and two pathless files are not thereby
    /// the same track. Windows paths compare case-insensitively.
    /// </summary>
    internal static bool SameQueueSlot(
        bool sameObject, string? currentPath, string? slotPath) =>
        sameObject ||
        (!string.IsNullOrEmpty(currentPath) &&
         string.Equals(
             currentPath, slotPath, StringComparison.OrdinalIgnoreCase));

    /// <summary>
    /// What a failed track preparation means for the player.
    /// Preparation never touches the player, so forcing the
    /// playing flag false on failure (the pre-extraction
    /// behaviour) desynced the UI from audible playback: Next to
    /// a corrupt track, or clicking one in the list already
    /// playing, left the current track playing while the button
    /// read Play and SMTC reported Paused, and the first
    /// Play/Pause press then did nothing audible. The opposite
    /// case is just as dishonest if left alone: the queue was
    /// replaced (another album, opened files, a playlist) and
    /// its first track failed, so the previous queue's track is
    /// still loaded - and possibly playing - under a queue it
    /// does not belong to, at an index that now names a
    /// different track or none.
    /// </summary>
    internal enum PrepareFailureOutcome
    {
        /// <summary>
        /// The loaded track is still the queue's current track:
        /// leave the player and the playing flag exactly as they
        /// are; only the error is reported.
        /// </summary>
        KeepCurrentState,

        /// <summary>
        /// Nothing loaded belongs to this queue position: pause
        /// the player, clear the playing flag, and forget the
        /// queue index so transport reports Stopped and Play
        /// cannot resume the previous queue's source.
        /// </summary>
        StopPlayback,

        /// <summary>
        /// The loaded track is still the queue's current track
        /// but has already ended (the MediaEnded fallback tried
        /// to advance and the next track failed to prepare):
        /// nothing is sounding, so clear the playing flag, but
        /// keep the queue index - the finished position is
        /// legitimate and Previous/Play must still work from it.
        /// Keeping current state here would leave the button
        /// reading Pause and SMTC reporting Playing over silence.
        /// </summary>
        MarkEnded,
    }

    internal static PrepareFailureOutcome OnPrepareFailed(
        int queueIndex, int queueCount, bool currentMatchesQueueSlot,
        bool currentEnded = false) =>
        !(HasCurrent(queueIndex, queueCount) && currentMatchesQueueSlot)
            ? PrepareFailureOutcome.StopPlayback
            : currentEnded
                ? PrepareFailureOutcome.MarkEnded
                : PrepareFailureOutcome.KeepCurrentState;

    /// <summary>
    /// Whether an asynchronous SMTC metadata update may still
    /// apply its result. Writing the embedded picture to the
    /// thumbnail stream is awaited, so a rapid track change can
    /// start (and finish) a newer track's update while an older
    /// one is still writing its artwork. Without a guard the
    /// older update then resumes and applies its thumbnail over
    /// the newer track's title/artist - and replaces the
    /// thumbnail stream the newer update is keeping alive - so
    /// the system flyout pairs one track's name with another
    /// track's cover. Each update takes the next token when it
    /// starts; only the latest token may apply. Token 0 (and
    /// below) means no update has started and never applies,
    /// so a default/uninitialised token cannot win by matching
    /// an equally uninitialised latest value. Tokens are long
    /// so the counter cannot wrap into that fail-closed range
    /// in any realistic session (an int wraps at 2^31 updates).
    /// </summary>
    internal static bool ShouldApplyMetadataUpdate(
        long updateToken, long latestToken) =>
        updateToken > 0 && updateToken == latestToken;

    /// <summary>
    /// The SMTC timeline for the loaded item. Manual SMTC
    /// integration (CommandManager disabled) means the system
    /// flyout shows no position and offers no seek unless the
    /// app pushes timeline properties itself; the player
    /// never did, so the flyout had metadata and buttons but
    /// no progress, and seeking meant opening the window -
    /// even after the in-window seek bar landed. Present
    /// mirrors the seek bar's enablement duration bounds
    /// (known, positive, under a day) but not its CanSeek
    /// requirement: a non-seekable track still displays its
    /// position, it just gets no seek range. Position clamps
    /// into the track - the session can report past the end
    /// across a gapless transition, and a negative or
    /// over-duration position must not reach the flyout.
    /// </summary>
    internal static SmtcTimeline SmtcTimelineFor(
        bool hasCurrent, bool canSeek,
        TimeSpan position, TimeSpan duration)
    {
        if (!hasCurrent || duration <= TimeSpan.Zero ||
            duration >= TimeSpan.FromDays(1))
            return new SmtcTimeline(
                false, TimeSpan.Zero, TimeSpan.Zero, false);
        TimeSpan clamped = position < TimeSpan.Zero
            ? TimeSpan.Zero
            : position > duration ? duration : position;
        return new SmtcTimeline(true, clamped, duration, canSeek);
    }
}
