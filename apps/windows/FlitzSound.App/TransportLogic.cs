namespace FlitzSound.App;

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

internal static class TransportLogic
{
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

    internal static TransportState Compute(
        int queueIndex, int queueCount, bool playing)
    {
        bool hasCurrent = HasCurrent(queueIndex, queueCount);
        return new TransportState(
            HasCurrent: hasCurrent,
            PreviousEnabled: hasCurrent && queueIndex > 0,
            NextEnabled: hasCurrent && queueIndex < queueCount - 1,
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
}
