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
        tests.Add(("transport/not-started-multi-track",
                   NotStartedMultiTrack));
        tests.Add(("transport/stale-index-past-end",
                   StaleIndexPastEnd));
        tests.Add(("transport/first-track", FirstTrack));
        tests.Add(("transport/middle-track", MiddleTrack));
        tests.Add(("transport/last-track", LastTrack));
        tests.Add(("transport/single-track-no-label",
                   SingleTrackNoLabel));
        tests.Add(("transport/playing-paused-stopped",
                   PlayingPausedStopped));
        tests.Add(("transport/has-current-bounds",
                   HasCurrentBounds));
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
        Check.True(!state.PreviousEnabled, "no previous");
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
        Check.True(!state.PreviousEnabled, "no previous");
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
}
