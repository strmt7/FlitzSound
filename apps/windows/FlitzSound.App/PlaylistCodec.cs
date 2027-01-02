using System;
using System.Collections.Generic;

namespace FlitzSound.App;

/// <summary>
/// One user playlist: a display name and the track paths in
/// play order. Pure data (paths are strings, no StorageFile),
/// so it lives with <see cref="PlaylistCodec"/> in this
/// dependency-light file instead of LibraryModel.cs: the test
/// project link-compiles this file exactly as it does
/// WasapiFormatCandidates.cs, which LibraryModel.cs cannot be
/// (its LibraryEntry carries a Windows.Storage.StorageFile).
/// </summary>
internal sealed record Playlist(string Name, IReadOnlyList<string> Paths);

/// <summary>
/// The persisted playback queue: track paths in play order,
/// the current index, and the position within that track,
/// restored paused on the next launch (the Android player's
/// QueueState, minus metadata, which Windows re-reads from
/// the files). Repeat/shuffle and volume already persist
/// separately.
/// </summary>
internal sealed record QueueSnapshot(
    IReadOnlyList<string> Paths, int Index, long PositionMs);

// The last deliberate row click, independent of the ListView selection
// which is cleared to let a second click replay the same track.
internal sealed record PlaylistTrackIntent<T>(
    IReadOnlyList<T> Display, int Index, T Track, int LibraryGeneration)
    where T : class;

/// <summary>
/// Playlist persistence in one stored string: length-prefixed
/// fields ("&lt;length&gt;:&lt;chars&gt;") so names and paths
/// containing any separator survive round-trip. Decode returns null
/// on malformed input, never a partial list. The string lives in a
/// LocalFolder file, not LocalSettings: Microsoft caps each
/// settings value at 8192 bytes, which one snapshot of a modest
/// library already exceeds (about 65 typical 62-char paths if
/// counted as UTF-16, about 130 even at one byte per char), and
/// the old LocalSettings-only save swallowed that exception while
/// the UI still announced the playlist as created - it then
/// vanished (or an older set returned) on the next launch.
/// </summary>
internal static class PlaylistCodec
{
    /// <summary>
    /// The paths a new playlist snapshot can actually store,
    /// plus how many library entries were skipped. A playlist
    /// persists paths only, and broker-granted files can carry
    /// no path at all (see TransportLogic.SameQueueSlot), so
    /// those entries cannot be snapshotted. The caller must
    /// report the skipped count, and must not create (and
    /// persist) an empty playlist when every entry was
    /// skipped: before this, New playlist silently dropped
    /// pathless tracks and announced success, including
    /// "Created playlist ... with 0 tracks" for a library
    /// opened entirely through the picker/activation.
    /// </summary>
    internal static (List<string> Paths, int SkippedPathless)
        SnapshotPaths(IEnumerable<string?> libraryPaths)
    {
        var paths = new List<string>();
        int skipped = 0;
        foreach (string? path in libraryPaths)
        {
            if (string.IsNullOrEmpty(path))
                skipped++;
            else
                paths.Add(path);
        }
        return (paths, skipped);
    }

    /// <summary>
    /// Which stored string wins at startup. The LocalFolder
    /// file is authoritative once present - including a stored
    /// empty set ("1:0" after deleting the last playlist),
    /// which must not resurrect the stale legacy LocalSettings
    /// value it superseded. An absent, empty, or malformed
    /// file (interrupted write, first run after upgrade)
    /// falls back to the legacy LocalSettings value so
    /// playlists saved by older builds migrate instead of
    /// disappearing; both absent/malformed is an empty set.
    /// </summary>
    internal static List<Playlist> ResolveStored(
        string? fileEncoded, string? legacySettingsEncoded)
    {
        if (!string.IsNullOrEmpty(fileEncoded))
        {
            List<Playlist>? fromFile = Decode(fileEncoded);
            if (fromFile != null) return fromFile;
        }
        return Decode(legacySettingsEncoded)
            ?? new List<Playlist>();
    }

    /// <summary>
    /// The playlist with the track at
    /// <paramref name="trackIndex"/> removed, or null when
    /// the index names no track. Removal is by position, not
    /// path: the same path can legitimately appear twice and
    /// one removal must drop only the selected occurrence.
    /// The input playlist is not mutated.
    /// </summary>
    internal static Playlist? RemoveTrackAt(
        Playlist playlist, int trackIndex)
    {
        if (trackIndex < 0 || trackIndex >= playlist.Paths.Count)
            return null;
        var paths = new List<string>(playlist.Paths);
        paths.RemoveAt(trackIndex);
        return new Playlist(playlist.Name, paths);
    }

    /// <summary>
    /// The playlist set with <paramref name="path"/> appended
    /// to the playlist at <paramref name="playlistIndex"/>
    /// only, plus whether it was actually added: false (set
    /// unchanged) when the track is already in that playlist,
    /// so a duplicate add is reported honestly instead of
    /// stacking copies. Membership in another playlist does
    /// not block. Null when the index names no playlist or
    /// the path is empty (a playlist persists paths only, so
    /// a pathless track cannot be stored). The input list and
    /// its playlists are not mutated.
    /// </summary>
    internal static (List<Playlist> Playlists, bool Added)?
        AddTrackToPlaylist(
            IReadOnlyList<Playlist> playlists,
            int playlistIndex, string path)
    {
        if (playlistIndex < 0 ||
            playlistIndex >= playlists.Count ||
            string.IsNullOrEmpty(path))
            return null;
        Playlist target = playlists[playlistIndex];
        var updated = new List<Playlist>(playlists);
        foreach (string existing in target.Paths)
        {
            if (existing == path)
                return (updated, false);
        }
        var paths = new List<string>(target.Paths) { path };
        updated[playlistIndex] =
            new Playlist(target.Name, paths);
        return (updated, true);
    }

    /// <summary>
    /// The playlist set plus a new playlist holding only
    /// <paramref name="path"/>, named "Playlist N" for the
    /// smallest unused N &gt;= 1 so the name cannot collide
    /// with an existing playlist after deletions. The caller
    /// must not pass an empty path. Input not mutated.
    /// </summary>
    internal static List<Playlist> NewPlaylistWithTrack(
        IReadOnlyList<Playlist> playlists, string path)
    {
        var names = new HashSet<string>();
        foreach (Playlist playlist in playlists)
            names.Add(playlist.Name);
        int number = 1;
        while (names.Contains($"Playlist {number}"))
            number++;
        return new List<Playlist>(playlists)
        {
            new Playlist(
                $"Playlist {number}",
                new List<string> { path }),
        };
    }

    // A modal chooser may outlive the displayed playlist set. Reference
    // identity (not name or record value equality) refuses replacement,
    // removal or reorder instead of mutating another playlist.
    internal static bool SamePlaylistSnapshot(
        IReadOnlyList<Playlist> current, IReadOnlyList<Playlist> snapshot)
    {
        if (current.Count != snapshot.Count)
            return false;
        for (int i = 0; i < current.Count; i++)
            if (!ReferenceEquals(current[i], snapshot[i]))
                return false;
        return true;
    }

    // The displayed list is replaced on every view rebuild. Keep its exact
    // identity, the clicked row and the unique object reference, not a path
    // or a value-equal replacement. The library scan generation also guards
    // a chooser that outlives a new folder/open request.
    internal static PlaylistTrackIntent<T>? CaptureTrackIntent<T>(
        IReadOnlyList<T> display, int index, int libraryGeneration)
        where T : class
    {
        if (index < 0 || index >= display.Count)
            return null;
        T track = display[index];
        return track is not null && UniqueTrackReference(display, track)
            ? new PlaylistTrackIntent<T>(display, index, track, libraryGeneration)
            : null;
    }

    internal static T? ResolveTrackIntent<T>(
        IReadOnlyList<T> display, int libraryGeneration,
        PlaylistTrackIntent<T>? intent) where T : class
    {
        if (intent == null || !ReferenceEquals(display, intent.Display) ||
            intent.LibraryGeneration != libraryGeneration ||
            intent.Index < 0 || intent.Index >= display.Count ||
            !ReferenceEquals(display[intent.Index], intent.Track) ||
            !UniqueTrackReference(display, intent.Track))
            return null;
        return intent.Track;
    }

    private static bool UniqueTrackReference<T>(
        IReadOnlyList<T> display, T track) where T : class
    {
        int matches = 0;
        foreach (T row in display)
            if (ReferenceEquals(row, track) && ++matches > 1)
                return false;
        return matches == 1;
    }

    // ResolveStored gives a valid primary file precedence over legacy
    // settings. A successful legacy write alone cannot confirm which
    // snapshot will return on the next launch. Keep the migration fallback,
    // but report success only after the authoritative file write completes.
    internal static bool SaveWithPrimaryAuthority(Action primary, Action legacy)
    {
        try
        {
            primary();
            return true;
        }
        catch
        {
            // Best-effort legacy fallback, not proof of durable authority.
        }
        try
        {
            legacy();
        }
        catch
        {
            // Neither path has a confirmed authoritative save.
        }
        return false;
    }

    internal static string Encode(IReadOnlyList<Playlist> playlists)
    {
        var builder = new System.Text.StringBuilder();
        void Field(string value) =>
            builder.Append(value.Length).Append(':').Append(value);
        Field(playlists.Count.ToString());
        foreach (Playlist playlist in playlists)
        {
            Field(playlist.Name);
            Field(playlist.Paths.Count.ToString());
            foreach (string path in playlist.Paths)
                Field(path);
        }
        return builder.ToString();
    }

    /// <summary>
    /// Rename one playlist, preserving its paths and every
    /// other playlist. Returns null for a bad index or a name
    /// blank after trimming; the stored name is trimmed.
    /// Renaming to the current name or to a name another
    /// playlist already uses (exact match) is a no-op
    /// (Renamed false, list unchanged) so playlists stay
    /// distinguishable by name. Input is not mutated.
    /// </summary>
    internal static (List<Playlist> Playlists, bool Renamed)?
        RenamePlaylist(
            IReadOnlyList<Playlist> playlists, int index,
            string? newName)
    {
        string name = newName?.Trim() ?? "";
        if (index < 0 || index >= playlists.Count ||
            name.Length == 0)
            return null;
        for (int i = 0; i < playlists.Count; i++)
        {
            if (playlists[i].Name == name)
                return (new List<Playlist>(playlists), false);
        }
        var updated = new List<Playlist>(playlists);
        updated[index] = new Playlist(
            name, playlists[index].Paths);
        return (updated, true);
    }

    /// <summary>
    /// Move the playlist at <paramref name="index"/> by
    /// <paramref name="delta"/> positions (the UI passes -1/+1),
    /// preserving every playlist's name and paths. Returns null
    /// when the index names no playlist; a move that would
    /// leave the list and a zero delta are honest no-ops
    /// (Moved false, list unchanged) rather than wrapping or
    /// clamping onto a neighbour the user did not choose.
    /// Input is not mutated; the persisted order is simply the
    /// list order, so no format change.
    /// </summary>
    internal static (List<Playlist> Playlists, bool Moved)?
        MovePlaylist(
            IReadOnlyList<Playlist> playlists, int index,
            int delta)
    {
        if (index < 0 || index >= playlists.Count)
            return null;
        // long arithmetic: a hostile delta must not overflow
        // into a valid-looking target.
        long target = (long)index + delta;
        if (delta == 0 || target < 0 ||
            target >= playlists.Count)
            return (new List<Playlist>(playlists), false);
        var updated = new List<Playlist>(playlists);
        Playlist moved = updated[index];
        updated.RemoveAt(index);
        updated.Insert((int)target, moved);
        return (updated, true);
    }


    // The chooser shows complete rows, never a truncated subset. Bound the
    // displayed metadata before building labels; path bodies are not opened.
    private const int MaxMoveChooserRows = 10_000;
    private const int MaxMoveChooserNameChars = 32_768;
    private const int MaxMoveChooserChars = 4 * 1024 * 1024;

    private static bool MatchesMoveChooserRows(
        IReadOnlyList<Playlist> current,
        IReadOnlyList<Playlist> snapshot,
        IReadOnlyList<int> pathCounts)
    {
        if (snapshot.Count < 2 || snapshot.Count > MaxMoveChooserRows ||
            pathCounts.Count != snapshot.Count ||
            !SamePlaylistSnapshot(current, snapshot))
            return false;
        for (int i = 0; i < snapshot.Count; i++)
        {
            Playlist row = snapshot[i];
            if (row is null || row.Paths is null || pathCounts[i] < 0 ||
                row.Paths.Count != pathCounts[i])
                return false;
        }
        return SamePlaylistSnapshot(current, snapshot);
    }

    internal static (IReadOnlyList<Playlist> Snapshot,
        IReadOnlyList<string> Choices, IReadOnlyList<int> PathCounts)?
        PrepareMovePlaylistChooser(IReadOnlyList<Playlist> current)
    {
        int count = current.Count;
        if (count < 2 || count > MaxMoveChooserRows)
            return null;

        var snapshot = new List<Playlist>(count);
        var pathCounts = new int[count];
        var labelChars = new int[count];
        long total = 0;
        for (int i = 0; i < count; i++)
        {
            if (current.Count != count)
                return null;
            Playlist row = current[i];
            if (row is null || row.Name is null || row.Paths is null ||
                row.Name.Length > MaxMoveChooserNameChars)
                return null;
            int paths = row.Paths.Count;
            if (paths < 0)
                return null;
            // Exact existing label: "<index>. <name> (<count> tracks)".
            long length = (long)(i + 1).ToString().Length +
                row.Name.Length + paths.ToString().Length + 12;
            if (length > MaxMoveChooserChars - total)
                return null;
            total += length;
            labelChars[i] = (int)length;
            pathCounts[i] = paths;
            snapshot.Add(row);
        }
        if (!MatchesMoveChooserRows(current, snapshot, pathCounts))
            return null;

        // Only after the complete label budget and reference rejoin.
        var choices = new List<string>(count);
        long actual = 0;
        for (int i = 0; i < count; i++)
        {
            Playlist row = snapshot[i];
            if (row.Paths.Count != pathCounts[i])
                return null;
            string label = $"{i + 1}. {row.Name} ({pathCounts[i]} tracks)";
            if (label.Length != labelChars[i] || label.Length > MaxMoveChooserChars - actual)
                return null;
            actual += label.Length;
            choices.Add(label);
        }
        if (actual != total || !MatchesMoveChooserRows(current, snapshot, pathCounts))
            return null;
        return (snapshot.AsReadOnly(), choices.AsReadOnly(), Array.AsReadOnly(pathCounts));
    }

    // Rejoin the same displayed path counts as well as exact row identities
    // after the chooser returns. Moving a row never edits its paths.
    internal static (List<Playlist> Playlists, bool Moved)?
        MovePlaylistFromChooser(
            IReadOnlyList<Playlist> current,
            IReadOnlyList<Playlist> snapshot,
            IReadOnlyList<int> pathCounts, int index, int delta)
    {
        return MatchesMoveChooserRows(current, snapshot, pathCounts)
            ? MovePlaylistFromSnapshot(current, snapshot, index, delta)
            : null;
    }

    /// <summary>
    /// Resolve the explicitly chosen row against the entire reference snapshot
    /// taken before the chooser. A same-name/value replacement, reorder, or
    /// changed count is stale. An identical object reference appearing more
    /// than once is ambiguous; distinct same-name playlists remain selectable.
    /// </summary>
    internal static (List<Playlist> Playlists, bool Moved)?
        MovePlaylistFromSnapshot(
            IReadOnlyList<Playlist> current,
            IReadOnlyList<Playlist> snapshot, int index, int delta)
    {
        if (index < 0 || index >= snapshot.Count ||
            !SamePlaylistSnapshot(current, snapshot))
            return null;
        Playlist chosen = snapshot[index];
        int occurrences = 0;
        foreach (Playlist playlist in current)
            if (ReferenceEquals(playlist, chosen))
                occurrences++;
        return occurrences == 1
            ? MovePlaylist(current, index, delta)
            : null;
    }

    internal static List<Playlist>? Decode(string? encoded)
    {
        if (string.IsNullOrEmpty(encoded))
            return new List<Playlist>();
        int pos = 0;
        string? Field()
        {
            int colon = encoded.IndexOf(':', pos);
            if (colon < 0) return null;
            if (!int.TryParse(encoded.AsSpan(pos, colon - pos), out int length))
                return null;
            if (length < 0 || length > encoded.Length - colon - 1)
                return null;
            string value = encoded.Substring(colon + 1, length);
            pos = colon + 1 + length;
            return value;
        }
        if (!int.TryParse(Field(), out int count) || count < 0)
            return null;
        var playlists = new List<Playlist>();
        for (int i = 0; i < count; i++)
        {
            string? name = Field();
            if (name == null ||
                !int.TryParse(Field(), out int trackCount) || trackCount < 0)
                return null;
            var paths = new List<string>();
            for (int j = 0; j < trackCount; j++)
            {
                string? path = Field();
                if (path == null) return null;
                paths.Add(path);
            }
            playlists.Add(new Playlist(name, paths));
        }
        return pos == encoded.Length ? playlists : null;
    }

    /// <summary>Same cap as the Android queue codec: a queue
    /// beyond it is not saved at all (the caller clears any
    /// older saved queue) rather than truncated into a
    /// different queue than the one playing.</summary>
    internal const int MaxQueueItems = 10000;

    /// <summary>
    /// Encodes the queue for the next launch, or null when it
    /// cannot be restored faithfully: empty, over the cap,
    /// index out of range, or any entry without a path
    /// (broker-granted files can carry none). Saving only the
    /// path-carrying subset would shift every later index and
    /// restore a queue the user never had, so - as on
    /// Android - the caller clears the saved queue instead.
    /// </summary>
    internal static string? EncodeQueue(
        IReadOnlyList<string?> paths, int index,
        long positionMs = 0)
    {
        if (paths.Count == 0 || paths.Count > MaxQueueItems ||
            index < 0 || index >= paths.Count ||
            positionMs < 0)
            return null;
        foreach (string? path in paths)
            if (string.IsNullOrEmpty(path))
                return null;
        var builder = new System.Text.StringBuilder();
        void Field(string value) =>
            builder.Append(value.Length).Append(':').Append(value);
        Field("2"); // version (1 had no position field)
        Field(paths.Count.ToString());
        foreach (string? path in paths)
            Field(path!);
        Field(index.ToString());
        Field(positionMs.ToString());
        return builder.ToString();
    }

    /// <summary>Decodes a saved queue; null on any malformed
    /// input, never a partial queue.</summary>
    internal static QueueSnapshot? DecodeQueue(string? encoded)
    {
        if (string.IsNullOrEmpty(encoded))
            return null;
        int pos = 0;
        string? Field()
        {
            int colon = encoded.IndexOf(':', pos);
            if (colon < 0) return null;
            if (!int.TryParse(encoded.AsSpan(pos, colon - pos),
                    out int length))
                return null;
            if (length < 0 || length > encoded.Length - colon - 1)
                return null;
            string value = encoded.Substring(colon + 1, length);
            pos = colon + 1 + length;
            return value;
        }
        string? version = Field();
        if (version != "1" && version != "2")
            return null;
        if (!int.TryParse(Field(), out int count) ||
            count <= 0 || count > MaxQueueItems)
            return null;
        var paths = new List<string>();
        for (int i = 0; i < count; i++)
        {
            string? path = Field();
            if (string.IsNullOrEmpty(path))
                return null;
            paths.Add(path);
        }
        if (!int.TryParse(Field(), out int index) ||
            index < 0 || index >= count)
            return null;
        // A version-1 queue (written before position was
        // persisted) restores at the track start, exactly as
        // it did when written; it is not malformed.
        long positionMs = 0;
        if (version == "2" &&
            (!long.TryParse(Field(), out positionMs) ||
             positionMs < 0))
            return null;
        if (pos != encoded.Length)
            return null;
        return new QueueSnapshot(paths, index, positionMs);
    }

    /// <summary>
    /// Where the saved current track lands after entries that
    /// no longer resolve (moved/deleted, or outside the
    /// packaged app's access) are dropped: its new index if
    /// it survived, else the next surviving track after it,
    /// else the last surviving track before it, else -1
    /// (nothing survived; restore nothing).
    /// </summary>
    internal static int RestoredQueueIndex(
        int savedIndex, IReadOnlyList<bool> kept)
    {
        if (savedIndex < 0 || savedIndex >= kept.Count)
            return -1;
        int newIndex = 0;
        for (int i = 0; i < kept.Count; i++)
        {
            if (!kept[i]) continue;
            if (i >= savedIndex)
                return newIndex;
            newIndex++;
        }
        return newIndex > 0 ? newIndex - 1 : -1;
    }

    /// <summary>
    /// The saved position applies only when the saved current
    /// track itself survived: when it is missing and restore
    /// lands on a neighbouring track, that track starts at
    /// its beginning, not at the missing track's position.
    /// </summary>
    internal static long RestoredQueuePositionMs(
        int savedIndex, IReadOnlyList<bool> kept,
        long positionMs)
    {
        return savedIndex >= 0 && savedIndex < kept.Count &&
               kept[savedIndex] && positionMs > 0
            ? positionMs
            : 0;
    }

    /// <summary>
    /// Where a restored track actually starts once its
    /// duration is known: the saved position, unless it is
    /// at/past the end (the track had finished, or the file
    /// was replaced by a shorter one), in which case the
    /// beginning - seeking to the exact end would end or
    /// advance the track the moment the user presses Play.
    /// </summary>
    internal static long RestoredPositionMs(
        long savedPositionMs, long durationMs)
    {
        return savedPositionMs > 0 && durationMs > 0 &&
               savedPositionMs < durationMs
            ? savedPositionMs
            : 0;
    }
}
