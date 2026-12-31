using System;
using System.Collections.Generic;

namespace FlitzSound.App.Tests;

/// <summary>
/// TransportLogic pure-logic tests: the transport derivation
/// extracted from MainWindow.UpdateTransport/SetPlaying.
/// Pins the pre-extraction semantics for a valid queue
/// position, and the fix for out-of-range positions: before
/// anything played the label read "Track 0 of m", and a stale
/// index left by a replaced, shorter queue whose first track
/// failed to prepare read "Track 6 of 2", enabled Previous,
/// reported Paused, and let Play resume the old source.
/// WinUI buttons and SMTC themselves are not exercised here.
/// </summary>
internal static class TransportLogicTests
{
    public static void Register(
        List<(string Name, Action Run)> tests)
    {
        tests.Add(("transport/empty-queue", EmptyQueue));
        tests.Add(("transport/playback-speed-cycle",
                   PlaybackSpeedCycle));
        tests.Add(("transport/not-started-multi-track",
                   NotStartedMultiTrack));
        tests.Add(("transport/stale-index-past-end",
                   StaleIndexPastEnd));
        tests.Add(("transport/first-track", FirstTrack));
        tests.Add(("transport/middle-track", MiddleTrack));
        tests.Add(("transport/queue-append-outcome",
                   QueueAppendOutcomeCases));
        tests.Add(("transport/last-track", LastTrack));
        tests.Add(("transport/single-track-no-label",
                   SingleTrackNoLabel));
        tests.Add(("transport/playing-paused-stopped",
                   PlayingPausedStopped));
        tests.Add(("transport/ab-repeat-loop-bounds",
                   AbRepeatLoopBounds));
        tests.Add(("transport/has-current-bounds",
                   HasCurrentBounds));
        tests.Add(("transport/seek-skip-target-clamps",
                   SeekSkipTargetClamps));
        tests.Add(("transport/prepare-failed-keeps-current",
                   PrepareFailedKeepsCurrent));
        tests.Add(("transport/prepare-failed-stops-replaced-queue",
                   PrepareFailedStopsReplacedQueue));
        tests.Add(("transport/prepare-failed-first-play",
                   PrepareFailedFirstPlay));
        tests.Add(("transport/prepare-failed-after-end",
                   PrepareFailedAfterEnd));
        tests.Add(("transport/play-next-insert-index",
                   PlayNextInsertIndexCases));
        tests.Add(("transport/queue-view-row-and-remove",
                   QueueViewRowAndRemove));
        tests.Add(("transport/same-queue-slot-object",
                   SameQueueSlotObject));
        tests.Add(("transport/same-queue-slot-path",
                   SameQueueSlotPath));
        tests.Add(("transport/same-queue-slot-no-match",
                   SameQueueSlotNoMatch));
        tests.Add(("transport/previous-restarts-past-threshold",
                   PreviousRestartsPastThreshold));
        tests.Add(("transport/previous-steps-back-near-start",
                   PreviousStepsBackNearStart));
        tests.Add(("transport/previous-first-and-single-restart",
                   PreviousFirstAndSingleRestart));
        tests.Add(("transport/previous-none-without-current",
                   PreviousNoneWithoutCurrent));
        tests.Add(("transport/previous-uses-play-history",
                   PreviousUsesPlayHistory));
        tests.Add(("transport/play-history-stack",
                   PlayHistoryStack));
        tests.Add(("transport/metadata-update-latest-applies",
                   MetadataUpdateLatestApplies));
        tests.Add(("transport/metadata-update-superseded",
                   MetadataUpdateSuperseded));
        tests.Add(("transport/seek-target-clamps",
                   SeekTargetClamps));
        tests.Add(("transport/seek-target-unknown-duration",
                   SeekTargetUnknownDuration));
        tests.Add(("transport/format-time-seconds",
                   FormatTimeSeconds));
        tests.Add(("transport/metadata-update-no-token",
                   MetadataUpdateNoToken));
        tests.Add(("transport/repeat-mode-cycle",
                   RepeatModeCycle));
        tests.Add(("transport/automatic-next-repeat",
                   AutomaticNextRepeat));
        tests.Add(("transport/manual-next-repeat-one",
                   ManualNextRepeatOne));
        tests.Add(("transport/shuffle-pick-never-current",
                   ShufflePickNeverCurrent));
        tests.Add(("transport/next-enabled-wraps",
                   NextEnabledWraps));
        tests.Add(("transport/volume-percent-gain",
                   VolumePercentGain));
        tests.Add(("transport/volume-step-percent",
                   VolumeStepPercent));
        tests.Add(("transport/supported-audio-name",
                   SupportedAudioName));
        tests.Add(("transport/volume-label-unity",
                   VolumeLabelUnity));
        tests.Add(("transport/smtc-timeline-present",
                   SmtcTimelinePresent));
        tests.Add(("transport/smtc-timeline-absent-clamps",
                   SmtcTimelineAbsentClamps));
        tests.Add(("transport/smtc-repeat-mode-names",
                   SmtcRepeatModeNames));
        tests.Add(("transport/smtc-repeat-mode-unknown",
                   SmtcRepeatModeUnknown));
    }

    private static void PlaybackSpeedCycle()
    {
        Check.Equal(0.75, PlaybackSpeedLogic.Next(0.5), "step");
        Check.Equal(1.25, PlaybackSpeedLogic.Next(1.0), "from unity");
        Check.Equal(0.5, PlaybackSpeedLogic.Next(2.0), "wrap");
        Check.Equal(1.0, PlaybackSpeedLogic.Next(0.9),
                    "unknown restarts at unity");
        Check.Equal("1\u00d7", PlaybackSpeedLogic.Label(1.0),
                    "unity label");
        Check.Equal("1.5\u00d7", PlaybackSpeedLogic.Label(1.5),
                    "fraction label");
        Check.Equal("0.75\u00d7", PlaybackSpeedLogic.Label(0.75),
                    "slow label");
    }


    private static void QueueAppendOutcomeCases()
    {
        // A current track anywhere in the queue: append only,
        // playback and existing indices untouched.
        Check.Equal(
            TransportLogic.QueueAppendOutcome.AppendOnly,
            TransportLogic.OnQueueAppend(0, 1),
            "append while single track current");
        Check.Equal(
            TransportLogic.QueueAppendOutcome.AppendOnly,
            TransportLogic.OnQueueAppend(2, 3),
            "append while last track current");
        // No current track: appended files would be
        // unreachable, so the first one must start playing.
        Check.Equal(
            TransportLogic.QueueAppendOutcome.AppendAndPlay,
            TransportLogic.OnQueueAppend(-1, 0),
            "append to empty queue plays");
        Check.Equal(
            TransportLogic.QueueAppendOutcome.AppendAndPlay,
            TransportLogic.OnQueueAppend(-1, 3),
            "append with no current plays");
        Check.Equal(
            TransportLogic.QueueAppendOutcome.AppendAndPlay,
            TransportLogic.OnQueueAppend(3, 3),
            "append with stale index plays");
    }

    private static void EmptyQueue()
    {
        TransportState state = TransportLogic.Compute(-1, 0, false);
        Check.True(!state.HasCurrent, "no current in empty queue");
        Check.True(!state.PreviousEnabled, "previous disabled");
        Check.True(!state.NextEnabled, "next disabled");
        Check.Equal("", state.QueueText, "no label");
        Check.Equal(
            TransportStatus.Stopped, state.Status, "stopped");
    }

    private static void NotStartedMultiTrack()
    {
        // Queue loaded, first prepare failed: index still -1.
        // Regression: the label used to read "Track 0 of 3".
        TransportState state = TransportLogic.Compute(-1, 3, false);
        Check.True(!state.HasCurrent, "nothing current yet");
        Check.True(!state.PreviousEnabled, "previous disabled");
        Check.True(!state.NextEnabled, "next disabled");
        Check.Equal("", state.QueueText, "no Track 0 label");
        Check.Equal(
            TransportStatus.Stopped, state.Status, "stopped");
    }

    private static void StaleIndexPastEnd()
    {
        // Shorter queue replaced a longer one and its first
        // track failed to prepare, leaving index 5 of 2.
        // Regression: "Track 6 of 2", Previous enabled, Paused.
        TransportState state = TransportLogic.Compute(5, 2, false);
        Check.True(!state.HasCurrent, "stale index not current");
        Check.True(!state.PreviousEnabled, "previous disabled");
        Check.True(!state.NextEnabled, "next disabled");
        Check.Equal("", state.QueueText, "no Track 6 of 2 label");
        Check.Equal(
            TransportStatus.Stopped, state.Status, "stopped");
        // Even a stale playing flag cannot resurrect it.
        Check.Equal(
            TransportStatus.Stopped,
            TransportLogic.Compute(5, 2, true).Status,
            "stale index never reports playing");
    }

    private static void FirstTrack()
    {
        TransportState state = TransportLogic.Compute(0, 3, true);
        Check.True(state.HasCurrent, "first is current");
        // Previous restarts the first track, so it stays enabled.
        Check.True(state.PreviousEnabled, "previous restarts first");
        Check.True(state.NextEnabled, "next enabled");
        Check.Equal("Track 1 of 3", state.QueueText, "label");
        Check.Equal(
            TransportStatus.Playing, state.Status, "playing");
    }

    private static void MiddleTrack()
    {
        TransportState state = TransportLogic.Compute(1, 3, false);
        Check.True(state.PreviousEnabled, "previous enabled");
        Check.True(state.NextEnabled, "next enabled");
        Check.Equal("Track 2 of 3", state.QueueText, "label");
        Check.Equal(
            TransportStatus.Paused, state.Status, "paused");
    }

    private static void LastTrack()
    {
        TransportState state = TransportLogic.Compute(2, 3, true);
        Check.True(state.PreviousEnabled, "previous enabled");
        Check.True(!state.NextEnabled, "no next");
        Check.Equal("Track 3 of 3", state.QueueText, "label");
    }

    private static void SingleTrackNoLabel()
    {
        TransportState state = TransportLogic.Compute(0, 1, true);
        Check.True(state.HasCurrent, "sole track current");
        // Previous restarts the sole track, so it stays enabled.
        Check.True(state.PreviousEnabled, "previous restarts sole");
        Check.True(!state.NextEnabled, "no next");
        Check.Equal("", state.QueueText, "label earns no place");
        Check.Equal(
            TransportStatus.Playing, state.Status, "playing");
    }

    private static void PlayingPausedStopped()
    {
        Check.Equal(
            TransportStatus.Playing,
            TransportLogic.Compute(0, 2, true).Status, "playing");
        Check.Equal(
            TransportStatus.Paused,
            TransportLogic.Compute(0, 2, false).Status, "paused");
        Check.Equal(
            TransportStatus.Stopped,
            TransportLogic.Compute(-1, 2, true).Status,
            "no current is stopped even if flagged playing");
    }

    private static void AbRepeatLoopBounds()
    {
        Check.Equal(
            1.0, TransportLogic.AbRepeatMinLoopSeconds,
            "1s minimum loop");
        Check.True(
            TransportLogic.IsValidAbRepeat(10, 20, 60), "valid");
        Check.True(
            TransportLogic.IsValidAbRepeat(10, 11, 60),
            "exactly the minimum");
        // Too short, backwards, negative, past the end, and
        // NaN points all reject.
        Check.True(
            !TransportLogic.IsValidAbRepeat(10, 10.5, 60),
            "too short");
        Check.True(
            !TransportLogic.IsValidAbRepeat(20, 10, 60),
            "backwards");
        Check.True(
            !TransportLogic.IsValidAbRepeat(-1, 10, 60),
            "negative start");
        Check.True(
            !TransportLogic.IsValidAbRepeat(10, 61, 60),
            "past the end");
        Check.True(
            !TransportLogic.IsValidAbRepeat(double.NaN, 10, 60),
            "NaN start");
        // Unknown duration applies no end bound.
        Check.True(
            TransportLogic.IsValidAbRepeat(10, 61, 0),
            "unknown duration");
        Check.True(
            !TransportLogic.ShouldLoopAbRepeat(19.5, 10, 20),
            "before B");
        Check.True(
            TransportLogic.ShouldLoopAbRepeat(20, 10, 20),
            "at B loops");
        Check.True(
            TransportLogic.ShouldLoopAbRepeat(25, 10, 20),
            "past B loops");
        // A degenerate loop never traps playback.
        Check.True(
            !TransportLogic.ShouldLoopAbRepeat(20, 19.5, 20),
            "degenerate loop");
        Check.True(
            !TransportLogic.ShouldLoopAbRepeat(double.NaN, 10, 20),
            "NaN position");
    }

    private static void HasCurrentBounds()
    {
        // SetPlaying's guard: Play/Pause act only on a current
        // track, never on the previous queue's source.
        Check.True(!TransportLogic.HasCurrent(-1, 3), "before start");
        Check.True(TransportLogic.HasCurrent(0, 3), "first");
        Check.True(TransportLogic.HasCurrent(2, 3), "last");
        Check.True(!TransportLogic.HasCurrent(3, 3), "past end");
        Check.True(!TransportLogic.HasCurrent(0, 0), "empty queue");
    }

    private static void SeekSkipTargetClamps()
    {
        Check.Equal(
            10.0, TransportLogic.SeekSkipStepSeconds, "10s step");
        Check.Equal(
            25.0,
            TransportLogic.SeekSkipTargetSeconds(15, 10, 60),
            "forward step");
        Check.Equal(
            5.0,
            TransportLogic.SeekSkipTargetSeconds(15, -10, 60),
            "back step");
        Check.Equal(
            0.0,
            TransportLogic.SeekSkipTargetSeconds(5, -10, 60),
            "clamped at start");
        Check.Equal(
            60.0,
            TransportLogic.SeekSkipTargetSeconds(55, 10, 60),
            "clamped at end");
        // Unknown duration: no end bound, start bound applies.
        Check.Equal(
            65.0,
            TransportLogic.SeekSkipTargetSeconds(55, 10, 0),
            "unknown duration has no end bound");
        Check.Equal(
            0.0,
            TransportLogic.SeekSkipTargetSeconds(-5, -10, 0),
            "negative position clamped");
        Check.Equal(
            10.0,
            TransportLogic.SeekSkipTargetSeconds(double.NaN, 10, 60),
            "NaN position counts as zero");
        Check.Equal(
            60.0,
            TransportLogic.SeekSkipTargetSeconds(
                double.PositiveInfinity, 10, 60),
            "infinite position saturates at end");
    }

    private static void PrepareFailedKeepsCurrent()
    {
        // Next to a corrupt track, or clicking one in the list
        // already playing: preparation never touched the player,
        // so the current track keeps its state. Regression: the
        // playing flag was forced false, leaving audio playing
        // under a Play button and a Paused SMTC status.
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.KeepCurrentState,
            TransportLogic.OnPrepareFailed(0, 3, true),
            "first track current, later track failed");
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.KeepCurrentState,
            TransportLogic.OnPrepareFailed(2, 3, true),
            "last track current, earlier track failed");
    }

    private static void PrepareFailedStopsReplacedQueue()
    {
        // Another album / opened files / a playlist replaced the
        // queue and its first track failed: the loaded track
        // belongs to the old queue. Its index may still be
        // in range for the new queue while naming a different
        // track, so in-range alone must not keep it playing.
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.StopPlayback,
            TransportLogic.OnPrepareFailed(1, 3, false),
            "stale index in range, different track");
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.StopPlayback,
            TransportLogic.OnPrepareFailed(5, 2, false),
            "stale index past the new queue's end");
        // A matching slot cannot resurrect an out-of-range
        // index: there is no current track to keep.
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.StopPlayback,
            TransportLogic.OnPrepareFailed(5, 2, true),
            "match reported but index out of range");
    }

    private static void PrepareFailedFirstPlay()
    {
        // Nothing has ever loaded: stopping is a no-op pause and
        // the transport stays Stopped, as before the fix.
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.StopPlayback,
            TransportLogic.OnPrepareFailed(-1, 3, false),
            "first prepare failed");
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.StopPlayback,
            TransportLogic.OnPrepareFailed(-1, 0, false),
            "empty queue");
    }

    private static void PrepareFailedAfterEnd()
    {
        // MediaEnded fallback: current track ended, next failed
        // to prepare. Silence must not read as Playing, but the
        // finished queue position stays valid (no StopPlayback).
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.MarkEnded,
            TransportLogic.OnPrepareFailed(0, 3, true, true),
            "advance after end failed");
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.KeepCurrentState,
            TransportLogic.OnPrepareFailed(0, 3, true, false),
            "same failure without end keeps state");
        Check.Equal(
            TransportLogic.PrepareFailureOutcome.StopPlayback,
            TransportLogic.OnPrepareFailed(0, 3, false, true),
            "ended but queue replaced still stops");
    }

    private static void PlayNextInsertIndexCases()
    {
        // After the current track, wherever it sits; after
        // the last track the insert index is the append index.
        Check.Equal(
            (int?)1,
            TransportLogic.PlayNextInsertIndex(0, 3),
            "play-next after first track");
        Check.Equal(
            (int?)2,
            TransportLogic.PlayNextInsertIndex(1, 3),
            "play-next after middle track");
        Check.Equal(
            (int?)3,
            TransportLogic.PlayNextInsertIndex(2, 3),
            "play-next after last track appends");
        Check.Equal(
            (int?)1,
            TransportLogic.PlayNextInsertIndex(0, 1),
            "play-next after single track appends");
        // Nothing current: no track to follow, caller appends
        // and plays instead of inserting at a guessed index.
        Check.Equal(
            (int?)null,
            TransportLogic.PlayNextInsertIndex(-1, 0),
            "play-next empty queue");
        Check.Equal(
            (int?)null,
            TransportLogic.PlayNextInsertIndex(-1, 3),
            "play-next not started");
        Check.Equal(
            (int?)null,
            TransportLogic.PlayNextInsertIndex(3, 3),
            "play-next stale index");
    }

    private static void QueueViewRowAndRemove()
    {
        // Current row marked, others numbered; a stale index
        // past the end and a not-started -1 mark nothing.
        Check.Equal("1. ", TransportLogic.QueueRowPrefix(0, 1),
                    "queue row before current numbered");
        Check.Equal("Now: ", TransportLogic.QueueRowPrefix(1, 1),
                    "queue row current marked");
        Check.Equal("3. ", TransportLogic.QueueRowPrefix(2, 1),
                    "queue row after current numbered");
        Check.Equal("1. ", TransportLogic.QueueRowPrefix(0, -1),
                    "queue row not started unmarked");
        Check.Equal("1. ", TransportLogic.QueueRowPrefix(0, 3),
                    "queue row stale index unmarked");
        // Removal: only strictly after the current track.
        Check.True(!TransportLogic.CanRemoveFromQueue(0, 1, 3),
                   "queue remove earlier refused");
        Check.True(!TransportLogic.CanRemoveFromQueue(1, 1, 3),
                   "queue remove current refused");
        Check.True(TransportLogic.CanRemoveFromQueue(2, 1, 3),
                   "queue remove upcoming allowed");
        Check.True(!TransportLogic.CanRemoveFromQueue(3, 1, 3),
                   "queue remove past end refused");
        Check.True(!TransportLogic.CanRemoveFromQueue(-1, 1, 3),
                   "queue remove negative refused");
        // Nothing current: any in-range row may go.
        Check.True(TransportLogic.CanRemoveFromQueue(0, -1, 3),
                   "queue remove not started allowed");
        Check.True(TransportLogic.CanRemoveFromQueue(2, 5, 3),
                   "queue remove stale index allowed");
        Check.True(!TransportLogic.CanRemoveFromQueue(0, -1, 0),
                   "queue remove empty refused");
    }

    private static void SameQueueSlotObject()
    {
        // Queue rebuilt from the same library entries: identity
        // matches even when neither file carries a path.
        Check.True(
            TransportLogic.SameQueueSlot(true, "", ""),
            "same object, no paths");
        Check.True(
            TransportLogic.SameQueueSlot(true, null, null),
            "same object, null paths");
    }

    private static void SameQueueSlotPath()
    {
        // Playlist resolution builds fresh StorageFile objects
        // for the same files: equal paths match, Windows paths
        // case-insensitively.
        Check.True(
            TransportLogic.SameQueueSlot(
                false, @"C:\Music\Song.fls", @"C:\Music\Song.fls"),
            "equal paths");
        Check.True(
            TransportLogic.SameQueueSlot(
                false, @"C:\Music\Song.fls", @"c:\music\song.FLS"),
            "paths differ only by case");
    }

    private static void SameQueueSlotNoMatch()
    {
        Check.True(
            !TransportLogic.SameQueueSlot(
                false, @"C:\Music\A.fls", @"C:\Music\B.fls"),
            "different files");
        // Broker-granted files can carry no path; two pathless
        // files are not thereby the same track.
        Check.True(
            !TransportLogic.SameQueueSlot(false, "", ""),
            "both pathless");
        Check.True(
            !TransportLogic.SameQueueSlot(false, null, @"C:\Music\A.fls"),
            "current pathless");
        Check.True(
            !TransportLogic.SameQueueSlot(false, @"C:\Music\A.fls", ""),
            "slot pathless");
    }

    private static void MetadataUpdateLatestApplies()
    {
        // The only update in flight, and the newest of several:
        // both may apply their thumbnail.
        Check.True(
            TransportLogic.ShouldApplyMetadataUpdate(1, 1),
            "sole update applies");
        Check.True(
            TransportLogic.ShouldApplyMetadataUpdate(7, 7),
            "latest update applies");
        // Past int.MaxValue the token must still apply: with an
        // int counter this is where it wrapped negative and
        // artwork silently stopped applying.
        Check.True(
            TransportLogic.ShouldApplyMetadataUpdate(
                2147483648L, 2147483648L),
            "token past int range applies");
    }

    private static void MetadataUpdateSuperseded()
    {
        // A rapid track change started a newer SMTC update while
        // this one was writing its artwork: applying now would
        // pair the newer track's title with this track's cover.
        Check.True(
            !TransportLogic.ShouldApplyMetadataUpdate(1, 2),
            "superseded by the next track");
        Check.True(
            !TransportLogic.ShouldApplyMetadataUpdate(2, 5),
            "superseded several tracks ago");
        // A token ahead of the latest cannot occur from the
        // counter, but equality (not >=) must reject it anyway:
        // only the exact latest update may apply.
        Check.True(
            !TransportLogic.ShouldApplyMetadataUpdate(5, 2),
            "future token never applies");
    }

    private static void MetadataUpdateNoToken()
    {
        // Token 0 means no update has started; it must never
        // apply, not even against an equally uninitialised
        // latest value.
        Check.True(
            !TransportLogic.ShouldApplyMetadataUpdate(0, 0),
            "no update started");
        Check.True(
            !TransportLogic.ShouldApplyMetadataUpdate(0, 1),
            "tokenless against a real update");
        Check.True(
            !TransportLogic.ShouldApplyMetadataUpdate(-1, -1),
            "negative token never applies");
    }

    private static void PreviousRestartsPastThreshold()
    {
        // Mid-track Previous restarts instead of skipping back a
        // whole track (there is no seek bar to do it with).
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                1, 3, TimeSpan.FromSeconds(60)),
            "60 s into track 2 restarts it");
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                2, 3, TimeSpan.FromSeconds(3.001)),
            "just past the threshold restarts");
    }

    private static void PreviousStepsBackNearStart()
    {
        Check.Equal(
            TransportLogic.PreviousAction.PreviousTrack,
            TransportLogic.PreviousActionFor(
                1, 3, TimeSpan.FromSeconds(1)),
            "1 s into track 2 steps back");
        // The threshold itself still steps back, matching
        // Media3's <= maxSeekToPreviousPosition comparison.
        Check.Equal(
            TransportLogic.PreviousAction.PreviousTrack,
            TransportLogic.PreviousActionFor(
                1, 3, TransportLogic.PreviousRestartThreshold),
            "exactly at the threshold steps back");
        Check.Equal(
            TimeSpan.FromSeconds(3),
            TransportLogic.PreviousRestartThreshold,
            "threshold matches Android/Media3 default");
    }

    private static void PreviousFirstAndSingleRestart()
    {
        // No previous item exists: restart at any position,
        // including near the start.
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                0, 3, TimeSpan.FromSeconds(60)),
            "first track restarts");
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                0, 3, TimeSpan.FromSeconds(1)),
            "first track restarts near start too");
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                0, 1, TimeSpan.FromSeconds(60)),
            "sole track restarts");
    }

    private static void PreviousNoneWithoutCurrent()
    {
        Check.Equal(
            TransportLogic.PreviousAction.None,
            TransportLogic.PreviousActionFor(
                -1, 3, TimeSpan.FromSeconds(60)),
            "nothing started");
        Check.Equal(
            TransportLogic.PreviousAction.None,
            TransportLogic.PreviousActionFor(
                5, 2, TimeSpan.FromSeconds(60)),
            "stale index past end");
        Check.Equal(
            TransportLogic.PreviousAction.None,
            TransportLogic.PreviousActionFor(
                0, 0, TimeSpan.Zero),
            "empty queue");
    }

    private static void PreviousUsesPlayHistory()
    {
        // Shuffle arrived at queue index 0 from track 6:
        // Previous near the start steps back to track 6, it
        // does not merely restart (the old queue-previous
        // step had nowhere to go from index 0).
        Check.Equal(
            TransportLogic.PreviousAction.PreviousTrack,
            TransportLogic.PreviousActionFor(
                0, 6, TimeSpan.FromSeconds(1), 5),
            "index 0 with history steps back");
        // Mid-queue, the history target wins over the
        // queue-previous item (the decision only needs to
        // know a step back exists; MainWindow resolves the
        // target from the same history).
        Check.Equal(
            TransportLogic.PreviousAction.PreviousTrack,
            TransportLogic.PreviousActionFor(
                3, 6, TimeSpan.FromSeconds(1), 5),
            "history step near start");
        // Past the threshold, history does not turn Previous
        // into a skip: it still restarts the current track.
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                3, 6, TimeSpan.FromSeconds(60), 5),
            "history ignored past threshold");
        // No history, or a history top naming the current
        // track itself, falls back to the old behaviour.
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                0, 6, TimeSpan.FromSeconds(1), -1),
            "index 0 without history restarts");
        Check.Equal(
            TransportLogic.PreviousAction.RestartCurrent,
            TransportLogic.PreviousActionFor(
                0, 6, TimeSpan.FromSeconds(1), 0),
            "history naming current restarts at index 0");
        Check.Equal(
            TransportLogic.PreviousAction.PreviousTrack,
            TransportLogic.PreviousActionFor(
                1, 6, TimeSpan.FromSeconds(1), 1),
            "history naming current falls back to queue step");
    }

    private static void PlayHistoryStack()
    {
        // Shuffle walk 3 -> 6 -> 2 (indices 2, 5, 1):
        // Previous from 2 targets 5, then (after the caller
        // pops) 2's predecessor 5's predecessor, index 2.
        var history = new List<int>();
        TransportLogic.PushPlayHistory(history, 2, 5, 6);
        TransportLogic.PushPlayHistory(history, 5, 1, 6);
        Check.Equal(
            5,
            TransportLogic.HistoryPreviousIndex(history, 1, 6),
            "top is the track just heard");
        history.RemoveAt(history.Count - 1);
        Check.Equal(
            2,
            TransportLogic.HistoryPreviousIndex(history, 5, 6),
            "next top walks further back");
        // Nothing usable: empty, top is current, top stale.
        Check.Equal(
            -1,
            TransportLogic.HistoryPreviousIndex(
                new List<int>(), 0, 6),
            "empty history");
        Check.Equal(
            -1,
            TransportLogic.HistoryPreviousIndex(history, 2, 6),
            "top naming current is unusable");
        Check.Equal(
            -1,
            TransportLogic.HistoryPreviousIndex(history, 0, 2),
            "top outside a shrunk queue is unusable");
        // Pushes that must not record: from nowhere, a
        // same-track restart, outside the queue, a duplicate
        // of the top.
        var guarded = new List<int>();
        TransportLogic.PushPlayHistory(guarded, -1, 0, 6);
        TransportLogic.PushPlayHistory(guarded, 3, 3, 6);
        TransportLogic.PushPlayHistory(guarded, 9, 0, 6);
        TransportLogic.PushPlayHistory(guarded, 3, 4, 6);
        TransportLogic.PushPlayHistory(guarded, 3, 5, 6);
        Check.Equal(1, guarded.Count, "only the real move records");
        Check.Equal(3, guarded[0], "recorded predecessor");
        // The cap drops the oldest entries, keeping the most
        // recent PlayHistoryLimit predecessors.
        var capped = new List<int>();
        for (int i = 0; i < 600; i++)
            TransportLogic.PushPlayHistory(
                capped, i % 6, (i + 1) % 6, 6);
        Check.Equal(
            TransportLogic.PlayHistoryLimit, capped.Count,
            "history is capped");
        Check.Equal(
            599 % 6, capped[capped.Count - 1],
            "newest predecessor kept");
    }

    private static void SeekTargetClamps()
    {
        Check.Equal(
            30.0, TransportLogic.SeekTargetSeconds(30, 120),
            "inside the track passes through");
        Check.Equal(
            0.0, TransportLogic.SeekTargetSeconds(-5, 120),
            "before the start clamps to zero");
        Check.Equal(
            120.0, TransportLogic.SeekTargetSeconds(999, 120),
            "past the end (stale longer maximum) clamps");
        Check.Equal(
            0.0, TransportLogic.SeekTargetSeconds(double.NaN, 120),
            "NaN request seeks nowhere");
    }

    private static void SeekTargetUnknownDuration()
    {
        Check.Equal(
            0.0, TransportLogic.SeekTargetSeconds(30, 0),
            "zero duration seeks nowhere");
        Check.Equal(
            0.0, TransportLogic.SeekTargetSeconds(30, -1),
            "negative duration seeks nowhere");
        Check.Equal(
            0.0,
            TransportLogic.SeekTargetSeconds(
                30, double.PositiveInfinity),
            "infinite duration seeks nowhere");
    }

    private static void RepeatModeCycle()
    {
        Check.Equal(
            TransportLogic.RepeatMode.All,
            TransportLogic.NextRepeatMode(
                TransportLogic.RepeatMode.Off), "off to all");
        Check.Equal(
            TransportLogic.RepeatMode.One,
            TransportLogic.NextRepeatMode(
                TransportLogic.RepeatMode.All), "all to one");
        Check.Equal(
            TransportLogic.RepeatMode.Off,
            TransportLogic.NextRepeatMode(
                TransportLogic.RepeatMode.One), "one to off");
    }

    private static void AutomaticNextRepeat()
    {
        Check.Equal(-1, TransportLogic.AutomaticNextIndex(
            2, 3, TransportLogic.RepeatMode.Off, -1),
            "off stops at queue end");
        Check.Equal(0, TransportLogic.AutomaticNextIndex(
            2, 3, TransportLogic.RepeatMode.All, -1),
            "all wraps to first");
        Check.Equal(1, TransportLogic.AutomaticNextIndex(
            1, 3, TransportLogic.RepeatMode.One, -1),
            "one restarts current");
        Check.Equal(0, TransportLogic.AutomaticNextIndex(
            1, 3, TransportLogic.RepeatMode.Off, 0),
            "valid shuffle pick wins over sequential");
        Check.Equal(2, TransportLogic.AutomaticNextIndex(
            1, 3, TransportLogic.RepeatMode.Off, 1),
            "shuffle pick equal to current is ignored");
        Check.Equal(0, TransportLogic.AutomaticNextIndex(
            0, 1, TransportLogic.RepeatMode.All, -1),
            "single-track repeat-all repeats");
        Check.Equal(-1, TransportLogic.AutomaticNextIndex(
            -1, 3, TransportLogic.RepeatMode.All, -1),
            "no current, no advance");
    }

    private static void ManualNextRepeatOne()
    {
        Check.Equal(2, TransportLogic.ManualNextIndex(
            1, 3, TransportLogic.RepeatMode.One, -1),
            "manual next escapes repeat-one");
        Check.Equal(-1, TransportLogic.ManualNextIndex(
            2, 3, TransportLogic.RepeatMode.One, -1),
            "manual next at end under repeat-one stops");
        Check.Equal(0, TransportLogic.ManualNextIndex(
            2, 3, TransportLogic.RepeatMode.All, -1),
            "manual next wraps under repeat-all");
        Check.Equal(-1, TransportLogic.ManualNextIndex(
            0, 1, TransportLogic.RepeatMode.All, -1),
            "manual next never targets the only track");
    }

    private static void ShufflePickNeverCurrent()
    {
        for (int roll = -5; roll < 10; roll++)
        {
            int pick = TransportLogic.ShufflePick(1, 4, roll);
            Check.True(pick >= 0 && pick < 4 && pick != 1,
                $"roll {roll} picks another track");
        }
        Check.Equal(-1, TransportLogic.ShufflePick(0, 1, 0),
            "single track has no shuffle pick");
        Check.Equal(-1, TransportLogic.ShufflePick(-1, 4, 0),
            "no current has no shuffle pick");
    }

    private static void NextEnabledWraps()
    {
        Check.True(TransportLogic.Compute(2, 3, true, 0)
            .NextEnabled, "next enabled at last track when wrapping");
        Check.True(!TransportLogic.Compute(2, 3, true, -1)
            .NextEnabled, "next disabled at last track without wrap");
        Check.True(!TransportLogic.Compute(0, 1, true, 0)
            .NextEnabled, "next disabled when target is current");
    }

    private static void VolumePercentGain()
    {
        Check.Equal(1.0, TransportLogic.VolumePercentToGain(100),
            "full percent is unity gain");
        Check.Equal(0.0, TransportLogic.VolumePercentToGain(0),
            "zero percent is silence");
        Check.Equal(0.5, TransportLogic.VolumePercentToGain(50),
            "half percent is half gain");
        Check.Equal(1.0, TransportLogic.VolumePercentToGain(150),
            "over-range percent clamps to unity");
        Check.Equal(0.0, TransportLogic.VolumePercentToGain(-5),
            "negative percent clamps to silence");
        Check.Equal(1.0,
            TransportLogic.VolumePercentToGain(double.NaN),
            "non-finite percent falls back to unity");
        Check.Equal(100.0, TransportLogic.GainToVolumePercent(1),
            "unity gain is full percent");
        Check.Equal(25.0, TransportLogic.GainToVolumePercent(0.25),
            "quarter gain is 25 percent");
        Check.Equal(100.0,
            TransportLogic.GainToVolumePercent(double.NaN),
            "non-finite gain reads as unity");
    }

    private static void VolumeStepPercent()
    {
        Check.Equal(55.0,
            TransportLogic.SteppedVolumePercent(50, +1),
            "one step up adds five percent");
        Check.Equal(45.0,
            TransportLogic.SteppedVolumePercent(50, -1),
            "one step down removes five percent");
        Check.Equal(100.0,
            TransportLogic.SteppedVolumePercent(100, +1),
            "stepping up at unity stays at unity");
        Check.Equal(100.0,
            TransportLogic.SteppedVolumePercent(98, +1),
            "stepping up clamps at unity, never amplifies");
        Check.Equal(0.0,
            TransportLogic.SteppedVolumePercent(0, -1),
            "stepping down at silence stays silent");
        Check.Equal(0.0,
            TransportLogic.SteppedVolumePercent(3, -1),
            "stepping down clamps at silence");
        Check.Equal(100.0,
            TransportLogic.SteppedVolumePercent(double.NaN, +1),
            "non-finite percent steps from the unity fallback");
        Check.Equal(95.0,
            TransportLogic.SteppedVolumePercent(double.NaN, -1),
            "non-finite percent steps down from unity");
        Check.Equal(50.0,
            TransportLogic.SteppedVolumePercent(50, 0),
            "zero steps leaves the percent unchanged");
    }

    private static void SupportedAudioName()
    {
        string[] extensions =
            { ".fls", ".flsound", ".flac", ".mp3", ".wav",
              ".m4a", ".aac", ".ogg", ".opus", ".wma" };
        Check.True(TransportLogic.IsSupportedAudioFileName(
            "Song.fls", extensions), "own format counts");
        Check.True(TransportLogic.IsSupportedAudioFileName(
            "Song.FLAC", extensions), "extension case ignored");
        Check.True(TransportLogic.IsSupportedAudioFileName(
            "archive.tar.mp3", extensions),
            "final extension decides");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            "notes.mp3.txt", extensions),
            "audio extension not final does not count");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            "cover.jpg", extensions), "unsupported type refused");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            "README", extensions), "no extension refused");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            ".flac", extensions), "no stem refused");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            "Song.", extensions), "trailing dot refused");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            "", extensions), "blank name refused");
        Check.True(!TransportLogic.IsSupportedAudioFileName(
            null, extensions), "null name refused");
    }

    private static void VolumeLabelUnity()
    {
        Check.True(TransportLogic.IsUnityVolume(100, false),
            "full percent unmuted is unity");
        Check.True(!TransportLogic.IsUnityVolume(100, true),
            "muted is not unity");
        Check.True(!TransportLogic.IsUnityVolume(99.6, false),
            "99.6 percent rounds to 100 but is not unity");
        Check.Equal("Volume: 100% (unity)",
            TransportLogic.VolumeLabel(100, false),
            "unity label");
        Check.Equal("Volume: muted",
            TransportLogic.VolumeLabel(100, true),
            "muted label wins over percent");
        Check.Equal("Volume: 70% (scaled, not unity)",
            TransportLogic.VolumeLabel(70, false),
            "scaled label below unity");
        Check.Equal("Volume: 0% (scaled, not unity)",
            TransportLogic.VolumeLabel(0, false),
            "zero percent is scaled silence, not mute");
    }

    private static void FormatTimeSeconds()
    {
        Check.Equal(
            "0:00", TransportLogic.FormatTimeSeconds(0), "zero");
        Check.Equal(
            "0:00", TransportLogic.FormatTimeSeconds(-3),
            "negative reads zero");
        Check.Equal(
            "0:00", TransportLogic.FormatTimeSeconds(double.NaN),
            "NaN reads zero");
        Check.Equal(
            "1:05", TransportLogic.FormatTimeSeconds(65.9),
            "minutes and padded seconds, floored");
        Check.Equal(
            "1:02:03", TransportLogic.FormatTimeSeconds(3723),
            "hours past one hour");
    }

    private static void SmtcTimelinePresent()
    {
        SmtcTimeline seekable = TransportLogic.SmtcTimelineFor(
            true, true, TimeSpan.FromSeconds(30),
            TimeSpan.FromSeconds(180));
        Check.True(seekable.Present, "current track has timeline");
        Check.Equal(TimeSpan.FromSeconds(30), seekable.Position,
            "position passes through inside the track");
        Check.Equal(TimeSpan.FromSeconds(180), seekable.Duration,
            "duration passes through");
        Check.True(seekable.Seekable, "seekable track may seek");
        SmtcTimeline displayOnly = TransportLogic.SmtcTimelineFor(
            true, false, TimeSpan.FromSeconds(30),
            TimeSpan.FromSeconds(180));
        Check.True(displayOnly.Present,
            "non-seekable track still displays position");
        Check.True(!displayOnly.Seekable,
            "non-seekable track gets no seek range");
    }

    private static void SmtcTimelineAbsentClamps()
    {
        SmtcTimeline none = TransportLogic.SmtcTimelineFor(
            false, true, TimeSpan.FromSeconds(30),
            TimeSpan.FromSeconds(180));
        Check.True(!none.Present, "no current track, no timeline");
        Check.Equal(TimeSpan.Zero, none.Position,
            "absent timeline clears position");
        Check.Equal(TimeSpan.Zero, none.Duration,
            "absent timeline clears duration");
        Check.True(!none.Seekable, "absent timeline cannot seek");
        Check.True(!TransportLogic.SmtcTimelineFor(
            true, true, TimeSpan.Zero, TimeSpan.Zero).Present,
            "zero duration has no timeline");
        Check.True(!TransportLogic.SmtcTimelineFor(
            true, true, TimeSpan.Zero,
            TimeSpan.FromDays(1)).Present,
            "day-plus duration has no timeline");
        Check.Equal(TimeSpan.FromSeconds(180),
            TransportLogic.SmtcTimelineFor(
                true, true, TimeSpan.FromSeconds(999),
                TimeSpan.FromSeconds(180)).Position,
            "position past the end clamps to duration");
        Check.Equal(TimeSpan.Zero,
            TransportLogic.SmtcTimelineFor(
                true, true, TimeSpan.FromSeconds(-5),
                TimeSpan.FromSeconds(180)).Position,
            "negative position clamps to zero");
    }

    private static void SmtcRepeatModeNames()
    {
        // By name, never by cast: the system enum orders Track
        // (1) before List (2), the internal one All (1) before
        // One (2).
        Check.Equal(TransportLogic.SmtcRepeatMode.None,
            TransportLogic.SmtcRepeatModeFor(
                TransportLogic.RepeatMode.Off), "off is none");
        Check.Equal(TransportLogic.SmtcRepeatMode.List,
            TransportLogic.SmtcRepeatModeFor(
                TransportLogic.RepeatMode.All), "all is list");
        Check.Equal(TransportLogic.SmtcRepeatMode.Track,
            TransportLogic.SmtcRepeatModeFor(
                TransportLogic.RepeatMode.One), "one is track");
        Check.Equal<TransportLogic.RepeatMode?>(
            TransportLogic.RepeatMode.Off,
            TransportLogic.RepeatModeFromSmtc(
                TransportLogic.SmtcRepeatMode.None),
            "none requests off");
        Check.Equal<TransportLogic.RepeatMode?>(
            TransportLogic.RepeatMode.All,
            TransportLogic.RepeatModeFromSmtc(
                TransportLogic.SmtcRepeatMode.List),
            "list requests all");
        Check.Equal<TransportLogic.RepeatMode?>(
            TransportLogic.RepeatMode.One,
            TransportLogic.RepeatModeFromSmtc(
                TransportLogic.SmtcRepeatMode.Track),
            "track requests one");
    }

    private static void SmtcRepeatModeUnknown()
    {
        Check.Equal<TransportLogic.RepeatMode?>(null,
            TransportLogic.RepeatModeFromSmtc(
                (TransportLogic.SmtcRepeatMode)(-1)),
            "unknown request ignored, not read as off");
        Check.Equal(TransportLogic.SmtcRepeatMode.None,
            TransportLogic.SmtcRepeatModeFor(
                (TransportLogic.RepeatMode)99),
            "corrupt internal mode claims no repeat");
    }
}
