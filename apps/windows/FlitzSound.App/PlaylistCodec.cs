using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using System.Threading.Tasks;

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

    // Rejoin a currently open playlist by unique reference, not an index/name that
    // may now name another row. Only the exact known replacement pair may retarget it.
    internal static int RejoinOpenPlaylist(IReadOnlyList<Playlist> before, int index,
        IReadOnlyList<Playlist> after, Playlist? replacedOld = null, Playlist? replacedNew = null)
    {
        if (index < 0 || index >= before.Count) return -1;
        Playlist target = before[index];
        if (target is null) return -1;
        int occurrences = 0;
        foreach (Playlist row in before)
            if (ReferenceEquals(row, target)) occurrences++;
        if (occurrences != 1) return -1;
        if (ReferenceEquals(target, replacedOld))
        {
            if (replacedNew is null || ReferenceEquals(replacedOld, replacedNew)) return -1;
            foreach (Playlist row in after)
                if (ReferenceEquals(row, replacedOld)) return -1;
            target = replacedNew;
        }
        int found = -1;
        for (int i = 0; i < after.Count; i++)
        {
            if (!ReferenceEquals(after[i], target)) continue;
            if (found >= 0) return -1;
            found = i;
        }
        return found;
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

// Shared complete ordinal row labels. A name is never a row identifier;
// both chooser types keep the same exact bounded source snapshot.
internal static class PlaylistOrdinalLabels
{
    internal const int MaxChars = 4 * 1024 * 1024;
    internal static string Number(int n) => n.ToString(CultureInfo.InvariantCulture);

    internal static bool AddCost(ref long total, long length)
    {
        if (length < 0 || length > MaxChars - total) return false;
        total += length;
        return true;
    }

    internal static IReadOnlyList<string>? Rows(BoundedPlaylistSnapshot snapshot,
        IReadOnlyList<Playlist> current)
    {
        if (snapshot.Rows.Count == 0) return null;
        long total = 0;
        for (int i = 0; i < snapshot.Rows.Count; i++)
            if (!AddCost(ref total, (long)Number(i + 1).Length +
                snapshot.Rows[i].Name.Length + Number(snapshot.TrackCountAt(i)).Length + 12))
                return null;
        if (!snapshot.Matches(current)) return null;
        var labels = new string[snapshot.Rows.Count];
        long actual = 0;
        for (int i = 0; i < labels.Length; i++)
        {
            labels[i] = Number(i + 1) + ". " + snapshot.Rows[i].Name +
                " (" + Number(snapshot.TrackCountAt(i)) + " tracks)";
            if (!AddCost(ref actual, labels[i].Length)) return null;
        }
        return actual == total && snapshot.Matches(current)
            ? Array.AsReadOnly(labels) : null;
    }
}

// A two-stage chooser owns one complete, bounded snapshot of the live rows.
// The second menu binds the selected row reference and each track occurrence
// by ordinal, not path or basename. Nothing here opens a track or changes live
// rows; the process persistence owner alone may publish a changed candidate.
internal sealed class PlaylistTrackReorderChooser
{
    internal const int MaxLabelChars = PlaylistOrdinalLabels.MaxChars;
    private readonly BoundedPlaylistSnapshot _snapshot;
    private readonly int _selectedRow;
    internal IReadOnlyList<string> PlaylistChoices { get; }
    internal IReadOnlyList<string>? TrackChoices { get; }

    private PlaylistTrackReorderChooser(BoundedPlaylistSnapshot snapshot,
        IReadOnlyList<string> playlists, int selectedRow, IReadOnlyList<string>? tracks)
    {
        _snapshot = snapshot;
        PlaylistChoices = playlists;
        _selectedRow = selectedRow;
        TrackChoices = tracks;
    }

    internal bool Matches(IReadOnlyList<Playlist> current) => _snapshot.Matches(current);

    internal static PlaylistTrackReorderChooser? Prepare(IReadOnlyList<Playlist> current)
    {
        var snapshot = BoundedPlaylistSnapshot.Capture(current);
        if (snapshot is null) return null;
        var labels = PlaylistOrdinalLabels.Rows(snapshot, current);
        return labels is null ? null : new(snapshot, labels, -1, null);
    }

    private static string PathLabel(string path) => path.Length == 0 ? "(no path)" : path;

    // The full path (not just its basename) and its ordinal identify each
    // displayed occurrence. Equal paths remain separate selectable rows.
    internal PlaylistTrackReorderChooser? ChoosePlaylist(
        IReadOnlyList<Playlist> current, int index)
    {
        if (_selectedRow != -1 || !Matches(current) || !_snapshot.UniqueRow(index)) return null;
        var paths = _snapshot.TrackPathsAt(index);
        if (paths.Count < 2) return null;
        long total = 0;
        for (int i = 0; i < paths.Count; i++)
            if (!PlaylistOrdinalLabels.AddCost(ref total, (long)PlaylistOrdinalLabels.Number(i + 1).Length + 2 +
                PathLabel(paths[i]).Length))
                return null;
        if (!Matches(current)) return null;
        var labels = new string[paths.Count];
        long actual = 0;
        for (int i = 0; i < labels.Length; i++)
        {
            labels[i] = PlaylistOrdinalLabels.Number(i + 1) + ". " + PathLabel(paths[i]);
            if (!PlaylistOrdinalLabels.AddCost(ref actual, labels[i].Length)) return null;
        }
        return actual == total && Matches(current)
            ? new(_snapshot, PlaylistChoices, index, Array.AsReadOnly(labels)) : null;
    }

    internal PlaylistTrackReorderResult? Move(
        IReadOnlyList<Playlist> current, int index, int delta)
    {
        if (TrackChoices is null || !_snapshot.UniqueRow(_selectedRow) || !Matches(current)) return null;
        var paths = _snapshot.TrackPathsAt(_selectedRow);
        if (TrackChoices.Count != paths.Count || index < 0 || index >= paths.Count) return null;
        Playlist old = _snapshot.Rows[_selectedRow];
        var unchanged = new PlaylistTrackReorderResult(false, _snapshot.Rows, old, old);
        long target = (long)index + delta;
        if (delta == 0 || target < 0 || target >= paths.Count)
            return Matches(current) ? unchanged : null;

        var reordered = new List<string>(paths);
        string moved = reordered[index];
        reordered.RemoveAt(index);
        reordered.Insert((int)target, moved);
        var replacement = new Playlist(old.Name, reordered.AsReadOnly());
        var candidate = new List<Playlist>(_snapshot.Rows);
        candidate[_selectedRow] = replacement;
        var selected = BoundedPlaylistSnapshot.Capture(candidate);
        if (selected is null || selected.Encoded.Length != _snapshot.Encoded.Length ||
            !Matches(current)) return null;
        // Exchanging indistinguishable adjacent values leaves the persisted
        // order identical. Do not start a writer for an unchanged v1 wire.
        if (string.Equals(selected.Encoded, _snapshot.Encoded, StringComparison.Ordinal))
            return unchanged;
        return new(true, selected.Rows, old, replacement);
    }
}

internal sealed record PlaylistTrackReorderResult(bool Moved,
    IReadOnlyList<Playlist> Rows, Playlist Old, Playlist Replacement);

// A duplicate chooser has no arbitrary row-index or mutable label authority.
// It returns one bounded independent candidate; the process persistence owner
// alone may commit and publish it.
internal sealed class PlaylistDuplicateChooser
{
    private readonly BoundedPlaylistSnapshot _snapshot;
    internal IReadOnlyList<string> Choices { get; }

    private PlaylistDuplicateChooser(BoundedPlaylistSnapshot snapshot, IReadOnlyList<string> choices)
    {
        _snapshot = snapshot;
        Choices = choices;
    }

    internal static PlaylistDuplicateChooser? Prepare(IReadOnlyList<Playlist> current)
    {
        var snapshot = BoundedPlaylistSnapshot.Capture(current);
        if (snapshot is null) return null;
        var labels = PlaylistOrdinalLabels.Rows(snapshot, current);
        return labels is null ? null : new(snapshot, labels);
    }

    internal bool Matches(IReadOnlyList<Playlist> current) => _snapshot.Matches(current);

    internal PlaylistDuplicateResult? Duplicate(IReadOnlyList<Playlist> current, int index) =>
        _snapshot.Duplicate(current, index);
}

internal sealed record PlaylistDuplicateResult(IReadOnlyList<Playlist> Rows,
    Playlist Original, Playlist Copy);

// Bounded, complete v1 persistence for the app-owned playlist store only.
// The old codec remains available for legacy tests/queue helpers; new mutation
// integration must use this exact snapshot and the primary-first session below.
internal sealed class BoundedPlaylistSnapshot
{
    internal const int MaxRows = 10_000;
    internal const int MaxRowTracks = 100_000;
    internal const int MaxTotalTracks = 200_000;
    internal const int MaxFieldChars = 32_768;
    internal const int MaxWireChars = 4 * 1024 * 1024;
    internal const int MaxWireBytes = 3 * MaxWireChars + 3; // strict UTF-8, optional legacy BOM

    private readonly Playlist[] _refs;
    private readonly IReadOnlyList<string>[] _pathRefs;
    private readonly string[][] _paths;
    internal IReadOnlyList<Playlist> Rows { get; }
    internal string Encoded { get; }
    internal int TrackCountAt(int index) => _paths[index].Length;
    internal IReadOnlyList<string> TrackPathsAt(int index) => Array.AsReadOnly(_paths[index]);

    private BoundedPlaylistSnapshot(Playlist[] refs, IReadOnlyList<string>[] pathRefs,
        string[][] paths, string encoded)
    {
        _refs = refs;
        _pathRefs = pathRefs;
        _paths = paths;
        Rows = Array.AsReadOnly(refs);
        Encoded = encoded;
    }

    private static int Digits(int n)
    {
        int count = 1;
        while (n >= 10) { n /= 10; count++; }
        return count;
    }

    private static long NumberFieldCost(int n) =>
        Digits(Digits(n)) + 1L + Digits(n);

    private static bool ValidUtf16(ReadOnlySpan<char> text)
    {
        for (int i = 0; i < text.Length; i++)
        {
            if (char.IsHighSurrogate(text[i]))
            {
                if (++i == text.Length || !char.IsLowSurrogate(text[i])) return false;
            }
            else if (char.IsLowSurrogate(text[i])) return false;
        }
        return true;
    }

    private static bool AddCost(ref long total, long amount)
    {
        if (amount < 0 || amount > MaxWireChars - total) return false;
        total += amount;
        return true;
    }

    private static bool FieldCost(ref long total, string? value) =>
        value is not null && value.Length <= MaxFieldChars &&
        AddCost(ref total, Digits(value.Length) + 1L + value.Length) &&
        ValidUtf16(value.AsSpan());

    private static bool Geometry(IReadOnlyList<Playlist> rows, Playlist[] refs,
        IReadOnlyList<string>[] pathRefs, int[] counts)
    {
        if (rows.Count != refs.Length) return false;
        for (int i = 0; i < refs.Length; i++)
            if (rows.Count != refs.Length || !ReferenceEquals(rows[i], refs[i]) ||
                !ReferenceEquals(refs[i].Paths, pathRefs[i]) || pathRefs[i].Count != counts[i])
                return false;
        return rows.Count == refs.Length;
    }

    internal static BoundedPlaylistSnapshot? Capture(IReadOnlyList<Playlist> rows)
    {
        try
        {
            int count = rows.Count;
            if (count < 0 || count > MaxRows) return null;
            var refs = new Playlist[count];
            var pathRefs = new IReadOnlyList<string>[count];
            var counts = new int[count];
            long total = NumberFieldCost(count);
            int tracks = 0;
            // First pass: bounded row references only, no track copies or string builder.
            for (int i = 0; i < count; i++)
            {
                if (rows.Count != count) return null;
                Playlist row = rows[i];
                if (row is null || row.Paths is null || !FieldCost(ref total, row.Name))
                    return null;
                var paths = row.Paths;
                int n = paths.Count;
                if (n < 0 || n > MaxRowTracks || n > MaxTotalTracks - tracks ||
                    !AddCost(ref total, NumberFieldCost(n))) return null;
                tracks += n;
                refs[i] = row;
                pathRefs[i] = paths;
                counts[i] = n;
                for (int j = 0; j < n; j++)
                    if (paths.Count != n || !FieldCost(ref total, paths[j])) return null;
            }
            if (!Geometry(rows, refs, pathRefs, counts)) return null;

            // Copy only after the complete v1 wire and occurrence budget is admitted.
            var values = new string[count][];
            long copiedCost = NumberFieldCost(count);
            for (int i = 0; i < count; i++)
            {
                if (!FieldCost(ref copiedCost, refs[i].Name) ||
                    !AddCost(ref copiedCost, NumberFieldCost(counts[i]))) return null;
                var pathCopy = new string[counts[i]];
                for (int j = 0; j < pathCopy.Length; j++)
                {
                    if (pathRefs[i].Count != counts[i]) return null;
                    string value = pathRefs[i][j];
                    if (!FieldCost(ref copiedCost, value)) return null;
                    pathCopy[j] = value;
                }
                values[i] = pathCopy;
            }
            if (copiedCost != total || !Geometry(rows, refs, pathRefs, counts)) return null;

            var builder = new StringBuilder((int)total);
            void Field(string value) =>
                builder.Append(value.Length.ToString(CultureInfo.InvariantCulture)).Append(':').Append(value);
            Field(count.ToString(CultureInfo.InvariantCulture));
            for (int i = 0; i < count; i++)
            {
                Field(refs[i].Name);
                Field(counts[i].ToString(CultureInfo.InvariantCulture));
                foreach (string value in values[i]) Field(value);
            }
            if (builder.Length != total) return null;
            var snapshot = new BoundedPlaylistSnapshot(refs, pathRefs, values, builder.ToString());
            return snapshot.Matches(rows) ? snapshot : null;
        }
        catch (ArgumentOutOfRangeException) { return null; }
        catch (IndexOutOfRangeException) { return null; }
        catch (InvalidOperationException) { return null; }
    }

    internal bool Matches(IReadOnlyList<Playlist> rows)
    {
        try
        {
            if (rows.Count != _refs.Length) return false;
            for (int i = 0; i < _refs.Length; i++)
            {
                if (rows.Count != _refs.Length || !ReferenceEquals(rows[i], _refs[i]) ||
                    !ReferenceEquals(_refs[i].Paths, _pathRefs[i]) || _pathRefs[i].Count != _paths[i].Length)
                    return false;
                for (int j = 0; j < _paths[i].Length; j++)
                    if (_pathRefs[i].Count != _paths[i].Length ||
                        !string.Equals(_pathRefs[i][j], _paths[i][j], StringComparison.Ordinal))
                        return false;
                if (_pathRefs[i].Count != _paths[i].Length) return false;
            }
            return rows.Count == _refs.Length;
        }
        catch (ArgumentOutOfRangeException) { return false; }
        catch (IndexOutOfRangeException) { return false; }
        catch (InvalidOperationException) { return false; }
    }

    // The chosen object must occur exactly once in the admitted ordered rows.
    internal bool UniqueRow(int index)
    {
        if (index < 0 || index >= _refs.Length) return false;
        int occurrences = 0;
        foreach (Playlist row in _refs)
            if (ReferenceEquals(row, _refs[index])) occurrences++;
        return occurrences == 1;
    }

    // Admit the complete old+copy v1 field and occurrence budgets before
    // allocating the independent path collection or a candidate row.
    internal PlaylistDuplicateResult? Duplicate(IReadOnlyList<Playlist> current, int index)
    {
        if (!UniqueRow(index) || _refs.Length >= MaxRows || !Matches(current)) return null;
        int existing = 0;
        foreach (string[] paths in _paths)
        {
            if (paths.Length > MaxTotalTracks - existing) return null;
            existing += paths.Length;
        }
        int count = _paths[index].Length;
        if (count > MaxTotalTracks - existing) return null;
        Playlist original = _refs[index];
        string baseName = string.IsNullOrWhiteSpace(original.Name) ? "Playlist" : original.Name;
        var names = new HashSet<string>(StringComparer.Ordinal);
        foreach (Playlist row in _refs) names.Add(row.Name);
        string? copyName = null;
        // At most Count occupied names can block a suffix. Preserve the
        // historical exact case-sensitive first-unused spelling.
        for (int suffix = 1; suffix <= _refs.Length + 1; suffix++)
        {
            string tail = suffix == 1 ? " (copy)" :
                " (copy " + suffix.ToString(CultureInfo.InvariantCulture) + ")";
            if (baseName.Length > MaxFieldChars - tail.Length) return null;
            string proposed = baseName + tail;
            if (!names.Contains(proposed)) { copyName = proposed; break; }
        }
        if (copyName is null) return null;
        long total = Encoded.Length - NumberFieldCost(_refs.Length) + NumberFieldCost(_refs.Length + 1);
        if (!FieldCost(ref total, copyName) || !AddCost(ref total, NumberFieldCost(count))) return null;
        foreach (string path in _paths[index])
            if (!FieldCost(ref total, path)) return null;
        if (!Matches(current)) return null;
        var copyPaths = (string[])_paths[index].Clone();
        Playlist copy = new(copyName, Array.AsReadOnly(copyPaths));
        var candidate = new List<Playlist>(Rows);
        candidate.Insert(index + 1, copy);
        var selected = Capture(candidate);
        if (selected is null || selected.Encoded.Length != total || !Matches(current)) return null;
        return new(selected.Rows, original, copy);
    }

    // Build the "new playlist from library" candidate only after the complete
    // old+new wire, row and occurrence budget is known; no partial path snapshot.
    internal static PlaylistLibraryCandidate CreateFromLibrary<T>(IReadOnlyList<Playlist> rows,
        IReadOnlyList<T> library, Func<T, string?> pathOf) where T : class
    {
        try
        {
            int n = library.Count;
            if (n < 0 || n > MaxRowTracks || rows.Count < 0 || rows.Count >= MaxRows)
                return PlaylistLibraryCandidate.Refused();
            var prior = Capture(rows);
            if (prior is null) return PlaylistLibraryCandidate.Refused();
            int existingTracks = 0;
            var names = new HashSet<string>();
            foreach (Playlist row in prior.Rows)
            {
                if (row.Paths.Count > MaxTotalTracks - existingTracks) return PlaylistLibraryCandidate.Refused();
                existingTracks += row.Paths.Count;
                names.Add(row.Name);
            }
            int number = 1;
            while (names.Contains($"Playlist {number}")) number++;
            string name = $"Playlist {number}";
            long total = prior.Encoded.Length - NumberFieldCost(prior.Rows.Count) +
                NumberFieldCost(prior.Rows.Count + 1);
            if (!FieldCost(ref total, name) || !prior.Matches(rows)) return PlaylistLibraryCandidate.Refused();

            // Bounded references only; no new playlist path array/string builder before full admission.
            var refs = new T[n];
            var observed = new string?[n];
            int stored = 0;
            for (int i = 0; i < n; i++)
            {
                if (library.Count != n) return PlaylistLibraryCandidate.Refused();
                T entry = library[i];
                if (entry is null) return PlaylistLibraryCandidate.Refused();
                refs[i] = entry;
                string? path = pathOf(entry);
                observed[i] = path;
                if (string.IsNullOrEmpty(path)) continue;
                if (stored >= MaxTotalTracks - existingTracks || !FieldCost(ref total, path))
                    return PlaylistLibraryCandidate.Refused();
                stored++;
            }
            bool MatchesLibrary()
            {
                if (library.Count != n) return false;
                for (int i = 0; i < n; i++)
                    if (library.Count != n || !ReferenceEquals(library[i], refs[i]) ||
                        !string.Equals(pathOf(refs[i]), observed[i], StringComparison.Ordinal)) return false;
                return library.Count == n;
            }
            if (!AddCost(ref total, NumberFieldCost(stored)) || !prior.Matches(rows) || !MatchesLibrary())
                return PlaylistLibraryCandidate.Refused();
            if (stored == 0) return new(PlaylistLibraryCandidateKind.Empty, null, null, 0, n);
            var paths = new string[stored];
            int at = 0;
            foreach (string? path in observed)
                if (!string.IsNullOrEmpty(path)) paths[at++] = path;
            if (at != stored) return PlaylistLibraryCandidate.Refused();
            var candidate = new List<Playlist>(prior.Rows) { new Playlist(name, Array.AsReadOnly(paths)) };
            var selected = Capture(candidate);
            if (selected is null || selected.Encoded.Length != total || !prior.Matches(rows) ||
                !MatchesLibrary()) return PlaylistLibraryCandidate.Refused();
            return new(PlaylistLibraryCandidateKind.Ready, selected.Rows, name, stored, n - stored);
        }
        catch (ArgumentException) { return PlaylistLibraryCandidate.Refused(); }
        catch (IndexOutOfRangeException) { return PlaylistLibraryCandidate.Refused(); }
        catch (InvalidOperationException) { return PlaylistLibraryCandidate.Refused(); }
    }

    internal byte[] Utf8Bytes() => new UTF8Encoding(false, true).GetBytes(Encoded);

    private static bool Number(ReadOnlySpan<char> value, int cap, out int result)
    {
        result = 0;
        if (value.IsEmpty || (value.Length > 1 && value[0] == '0')) return false;
        foreach (char ch in value)
        {
            int digit = ch - '0';
            if (digit < 0 || digit > 9 || result > cap / 10 ||
                (result == cap / 10 && digit > cap % 10)) return false;
            result = result * 10 + digit;
        }
        return true;
    }

    private static bool ReadField(string text, ref int pos, int cap, out ReadOnlySpan<char> field)
    {
        field = default;
        int start = pos;
        while (pos < text.Length && text[pos] != ':')
        {
            if (pos - start >= 7) return false;
            pos++;
        }
        if (pos == text.Length || !Number(text.AsSpan(start, pos - start), cap, out int length))
            return false;
        pos++;
        if (length > text.Length - pos) return false;
        field = text.AsSpan(pos, length);
        pos += length;
        return true;
    }

    private static bool Scan(string text, bool materialize, out List<Playlist>? rows)
    {
        rows = null;
        int pos = 0;
        if (!ReadField(text, ref pos, 5, out var countField) ||
            !Number(countField, MaxRows, out int count)) return false;
        List<Playlist>? result = materialize ? new List<Playlist>(count) : null;
        int tracks = 0;
        for (int i = 0; i < count; i++)
        {
            if (!ReadField(text, ref pos, MaxFieldChars, out var name) || !ValidUtf16(name) ||
                !ReadField(text, ref pos, 6, out var trackField) ||
                !Number(trackField, MaxRowTracks, out int n) || n > MaxTotalTracks - tracks)
                return false;
            tracks += n;
            string[]? paths = materialize ? new string[n] : null;
            for (int j = 0; j < n; j++)
            {
                if (!ReadField(text, ref pos, MaxFieldChars, out var path) || !ValidUtf16(path)) return false;
                if (paths is not null) paths[j] = path.ToString();
            }
            if (result is not null)
                result.Add(new Playlist(name.ToString(), Array.AsReadOnly(paths!)));
        }
        if (pos != text.Length) return false;
        rows = result;
        return true;
    }

    // Only canonical generated v1 wires are writable. Unsupported/malformed/over-limit
    // old text is retained by the store as read-only, not silently normalized or truncated.
    internal static List<Playlist>? Decode(string? text)
    {
        if (string.IsNullOrEmpty(text) || text.Length > MaxWireChars ||
            !Scan(text, false, out _)) return null; // complete preflight before materialization
        return Scan(text, true, out var rows) ? rows : null;
    }

    internal static List<Playlist>? DecodeGeneratedUtf8(ReadOnlySpan<byte> raw) =>
        raw.Length >= 3 && raw[0] == 0xef && raw[1] == 0xbb && raw[2] == 0xbf
            ? null : DecodeUtf8(raw);

    internal static List<Playlist>? DecodeUtf8(ReadOnlySpan<byte> raw)
    {
        if (raw.IsEmpty || raw.Length > MaxWireBytes) return null;
        if (raw.Length >= 3 && raw[0] == 0xef && raw[1] == 0xbb && raw[2] == 0xbf)
            raw = raw[3..];
        try
        {
            // Generated v1 file is UTF-8. Never replace invalid byte sequences.
            var encoding = new UTF8Encoding(false, true);
            int chars = encoding.GetCharCount(raw);
            if (chars == 0 || chars > MaxWireChars) return null;
            return Decode(encoding.GetString(raw));
        }
        catch (DecoderFallbackException) { return null; }
    }
}

internal enum PlaylistLibraryCandidateKind { Ready, Empty, Refused }
internal sealed record PlaylistLibraryCandidate(PlaylistLibraryCandidateKind Kind,
    IReadOnlyList<Playlist>? Rows, string? Name, int Stored, int Skipped)
{
    internal static PlaylistLibraryCandidate Refused() => new(PlaylistLibraryCandidateKind.Refused, null, null, 0, 0);
}

internal sealed record PlaylistPrimaryStamp
{
    internal bool Present { get; }
    internal int Extent { get; }
    internal string? Sha256 { get; }

    private PlaylistPrimaryStamp(bool present, int extent, string? sha256)
    {
        Present = present;
        Extent = extent;
        Sha256 = sha256;
    }

    internal static PlaylistPrimaryStamp Absent { get; } = new(false, 0, null);

    internal static PlaylistPrimaryStamp? FromBytes(ReadOnlySpan<byte> raw) =>
        raw.IsEmpty || raw.Length > BoundedPlaylistSnapshot.MaxWireBytes ? null :
            new(true, raw.Length, Convert.ToHexString(SHA256.HashData(raw)));
}

internal enum PlaylistPrimaryReadKind { Absent, Valid, Refused, Unknown }

internal sealed class PlaylistPrimaryRead
{
    internal PlaylistPrimaryReadKind Kind { get; }
    internal PlaylistPrimaryStamp? Stamp { get; }
    internal IReadOnlyList<Playlist>? Rows { get; }
    private readonly byte[]? _raw;

    private PlaylistPrimaryRead(PlaylistPrimaryReadKind kind, PlaylistPrimaryStamp? stamp,
        IReadOnlyList<Playlist>? rows, byte[]? raw = null)
    {
        Kind = kind;
        Stamp = stamp;
        Rows = rows;
        _raw = raw;
    }

    internal static PlaylistPrimaryRead Absent() =>
        new(PlaylistPrimaryReadKind.Absent, PlaylistPrimaryStamp.Absent, null);
    internal static PlaylistPrimaryRead Refused() => new(PlaylistPrimaryReadKind.Refused, null, null);
    internal static PlaylistPrimaryRead Unknown() => new(PlaylistPrimaryReadKind.Unknown, null, null);

    internal static PlaylistPrimaryRead FromBytes(ReadOnlySpan<byte> raw)
    {
        if (raw.IsEmpty || raw.Length > BoundedPlaylistSnapshot.MaxWireBytes) return Refused();
        // Own the exact original bytes, including an accepted legacy UTF-8 BOM.
        // Never reconstruct recovery bytes from decoded rows or caller-owned storage.
        byte[] owned = raw.ToArray();
        var stamp = PlaylistPrimaryStamp.FromBytes(owned);
        var rows = BoundedPlaylistSnapshot.DecodeUtf8(owned);
        return stamp is null || rows is null ? Refused() :
            new(PlaylistPrimaryReadKind.Valid, stamp, rows.AsReadOnly(), owned);
    }

    internal byte[]? CopyExactRaw() =>
        Kind == PlaylistPrimaryReadKind.Valid && _raw is not null &&
        PlaylistPrimaryStamp.FromBytes(_raw) == Stamp ? (byte[])_raw.Clone() : null;
}

internal enum PlaylistRecoveryKind { Absent, Valid, Refused, Unknown }

internal sealed record PlaylistRecoveryStamp(int Extent, string Sha256);

internal sealed class PlaylistRecoveryRead
{
    // Private app-owned recovery envelope, not a change to the PlaylistsV1 wire.
    // 8 magic, 32 lowercase GUID chars, 1 prior-presence byte, 4 little-endian
    // raw extent, 32 raw SHA-256, then exact bounded prior bytes (or no bytes).
    private static ReadOnlySpan<byte> Magic => "FPLREC1\0"u8;
    private const int TokenAt = 8, KindAt = 40, LengthAt = 41, DigestAt = 45;
    private const int Header = 77;
    internal const int MaxBytes = Header + BoundedPlaylistSnapshot.MaxWireBytes;
    private const string Prefix = ".PlaylistsV1.";
    private const string Suffix = ".tmp";

    internal PlaylistRecoveryKind Kind { get; }
    internal PlaylistRecoveryStamp? Marker { get; }
    internal PlaylistPrimaryRead? Prior { get; }
    internal string? CandidateName { get; }

    private PlaylistRecoveryRead(PlaylistRecoveryKind kind, PlaylistRecoveryStamp? marker = null,
        PlaylistPrimaryRead? prior = null, string? candidateName = null)
    {
        Kind = kind;
        Marker = marker;
        Prior = prior;
        CandidateName = candidateName;
    }

    internal static PlaylistRecoveryRead Absent() => new(PlaylistRecoveryKind.Absent);
    internal static PlaylistRecoveryRead Refused() => new(PlaylistRecoveryKind.Refused);
    internal static PlaylistRecoveryRead Unknown() => new(PlaylistRecoveryKind.Unknown);

    private static bool ValidToken(ReadOnlySpan<char> token)
    {
        if (token.Length != 32) return false;
        foreach (char c in token)
            if (!(c >= '0' && c <= '9' || c >= 'a' && c <= 'f')) return false;
        return true;
    }

    internal static bool IsCandidateName(string? name) =>
        name is not null && name.Length == Prefix.Length + 32 + Suffix.Length &&
        name.StartsWith(Prefix, StringComparison.Ordinal) &&
        name.EndsWith(Suffix, StringComparison.Ordinal) &&
        ValidToken(name.AsSpan(Prefix.Length, 32));

    internal static string NewCandidateName() => Prefix + Guid.NewGuid().ToString("N") + Suffix;

    internal static byte[]? Create(PlaylistPrimaryRead prior, string candidateName)
    {
        if (prior is null || !IsCandidateName(candidateName)) return null;
        bool present = prior.Kind == PlaylistPrimaryReadKind.Valid && prior.Stamp is { Present: true };
        bool absent = prior.Kind == PlaylistPrimaryReadKind.Absent && prior.Stamp == PlaylistPrimaryStamp.Absent;
        if (!present && !absent) return null;
        byte[]? raw = present ? prior.CopyExactRaw() : Array.Empty<byte>();
        if (raw is null || raw.Length > BoundedPlaylistSnapshot.MaxWireBytes ||
            (present && PlaylistPrimaryStamp.FromBytes(raw) != prior.Stamp)) return null;
        byte[] wire = new byte[Header + raw.Length];
        Magic.CopyTo(wire);
        Encoding.ASCII.GetBytes(candidateName.Substring(Prefix.Length, 32)).CopyTo(wire, TokenAt);
        wire[KindAt] = present ? (byte)1 : (byte)0;
        System.Buffers.Binary.BinaryPrimitives.WriteInt32LittleEndian(wire.AsSpan(LengthAt, 4), raw.Length);
        if (present)
        {
            SHA256.HashData(raw).CopyTo(wire, DigestAt);
            raw.CopyTo(wire, Header);
        }
        return wire;
    }

    internal static PlaylistRecoveryRead FromBytes(ReadOnlySpan<byte> input)
    {
        if (input.Length < Header || input.Length > MaxBytes) return Refused();
        // One private bounded snapshot is the authority for header, prior
        // bytes and marker digest; do not parse independently changing input.
        byte[] owned = input.ToArray();
        ReadOnlySpan<byte> wire = owned;
        if (!wire[..TokenAt].SequenceEqual(Magic)) return Refused();
        // Reject non-ASCII bytes before ASCII decoding could replace them.
        for (int i = TokenAt; i < KindAt; i++)
            if (!(wire[i] >= (byte)'0' && wire[i] <= (byte)'9' ||
                  wire[i] >= (byte)'a' && wire[i] <= (byte)'f')) return Refused();
        string candidateName = Prefix + Encoding.ASCII.GetString(wire.Slice(TokenAt, 32)) + Suffix;
        int length = System.Buffers.Binary.BinaryPrimitives.ReadInt32LittleEndian(wire.Slice(LengthAt, 4));
        if (length < 0 || length != wire.Length - Header || !IsCandidateName(candidateName)) return Refused();
        PlaylistPrimaryRead prior;
        if (wire[KindAt] == 0)
        {
            if (length != 0 || !wire.Slice(DigestAt, 32).SequenceEqual(new byte[32])) return Refused();
            prior = PlaylistPrimaryRead.Absent();
        }
        else if (wire[KindAt] == 1)
        {
            if (length == 0 || !wire.Slice(DigestAt, 32).SequenceEqual(SHA256.HashData(wire[Header..])))
                return Refused();
            prior = PlaylistPrimaryRead.FromBytes(wire[Header..]);
            if (prior.Kind != PlaylistPrimaryReadKind.Valid || prior.Stamp is null) return Refused();
        }
        else return Refused();
        return new(PlaylistRecoveryKind.Valid,
            new PlaylistRecoveryStamp(wire.Length, Convert.ToHexString(SHA256.HashData(wire))),
            prior, candidateName);
    }

    internal bool SameMarker(PlaylistRecoveryRead other) =>
        Kind == other.Kind && Marker == other.Marker && CandidateName == other.CandidateName &&
        Prior?.Stamp == other.Prior?.Stamp;
}

internal sealed record PlaylistStartupRead(PlaylistPrimaryRead Primary, PlaylistRecoveryRead Recovery,
    bool NoUnresolvedTemp);

internal enum PlaylistPrimaryWriteKind { Committed, Retained, RetainedRecovery, Unknown }
internal sealed record PlaylistPrimaryWrite(PlaylistPrimaryWriteKind Kind, PlaylistPrimaryStamp? Stamp)
{
    internal static PlaylistPrimaryWrite Unknown() => new(PlaylistPrimaryWriteKind.Unknown, null);
}

internal enum PlaylistOpenKind { Primary, LegacyMigration, Empty, ReadOnlyPrimary, ReadOnlyLegacy, ReadOnlyRecovery }
internal enum PlaylistCommitKind { Committed, NoChange, Refused, Stale, Busy, ReadOnly, Retained, RetainedRecovery, Unknown, Closing }
internal sealed record PlaylistCommit(PlaylistCommitKind Kind, IReadOnlyList<Playlist>? Rows = null);

// Process/main-thread-confined transaction authority. A caller computes a candidate without
// touching its live rows, calls Commit synchronously (or holds the sole worker generation),
// and publishes only a Committed exact returned row roster. No fallback write on failure.
internal sealed class PlaylistPersistenceSession
{
    private BoundedPlaylistSnapshot? _admitted;
    private PlaylistPrimaryStamp? _stamp;
    private bool _busy;
    internal bool Writable { get; private set; }
    // This is a conservative review state, not proof a marker exists.
    internal bool RecoveryReviewRequired { get; private set; }
    internal long Generation { get; private set; }
    internal PlaylistOpenKind OpenKind { get; }
    internal IReadOnlyList<Playlist> InitialRows { get; }

    private PlaylistPersistenceSession(IReadOnlyList<Playlist> rows, PlaylistPrimaryStamp? stamp,
        bool writable, PlaylistOpenKind kind)
    {
        InitialRows = rows;
        OpenKind = kind;
        RecoveryReviewRequired = kind == PlaylistOpenKind.ReadOnlyRecovery;
        _admitted = BoundedPlaylistSnapshot.Capture(rows);
        _stamp = stamp;
        Writable = writable && stamp is not null && _admitted is not null;
    }

    internal static PlaylistPersistenceSession Open(PlaylistStartupRead startup,
        bool legacyReadKnown, string? legacy)
    {
        var primary = startup?.Primary ?? PlaylistPrimaryRead.Unknown();
        var recovery = startup?.Recovery ?? PlaylistRecoveryRead.Unknown();
        // A known primary can still be displayed, but any unresolved marker,
        // legacy/new temp, partial/malformed marker or unknown observation
        // prevents automatic migration and all new writes across restart.
        if (recovery.Kind != PlaylistRecoveryKind.Absent || startup?.NoUnresolvedTemp != true)
        {
            IReadOnlyList<Playlist>? readOnly = primary.Kind == PlaylistPrimaryReadKind.Valid ? primary.Rows : null;
            if (readOnly is null && recovery.Kind == PlaylistRecoveryKind.Valid &&
                recovery.Prior is { Kind: PlaylistPrimaryReadKind.Valid } recovered)
                readOnly = recovered.Rows;
            if (readOnly is null && legacyReadKnown && legacy is not null)
                readOnly = BoundedPlaylistSnapshot.Decode(legacy)?.AsReadOnly();
            return new(readOnly ?? Array.Empty<Playlist>(), null, false, PlaylistOpenKind.ReadOnlyRecovery);
        }
        if (primary.Kind == PlaylistPrimaryReadKind.Valid && primary.Rows is not null)
            return new(primary.Rows, primary.Stamp, true, PlaylistOpenKind.Primary);
        // Only positive absence, with no unresolved recovery state, permits
        // a new/migrated primary. Unknown primary is never replaced by legacy.
        var old = legacyReadKnown && legacy is not null ? BoundedPlaylistSnapshot.Decode(legacy) : null;
        IReadOnlyList<Playlist> rows = old is null ? Array.Empty<Playlist>() : old.AsReadOnly();
        if (primary.Kind != PlaylistPrimaryReadKind.Absent)
            return new(rows, null, false, PlaylistOpenKind.ReadOnlyPrimary);
        if (!legacyReadKnown || (legacy is not null && old is null))
            return new(rows, null, false, PlaylistOpenKind.ReadOnlyLegacy);
        return new(rows, primary.Stamp, true, old is null ? PlaylistOpenKind.Empty : PlaylistOpenKind.LegacyMigration);
    }

    private PlaylistCommit Unknown()
    {
        Invalidate();
        return new(PlaylistCommitKind.Unknown);
    }

    private sealed class Prepared
    {
        internal readonly BoundedPlaylistSnapshot Admitted, Selected;
        internal readonly IReadOnlyList<Playlist> Live, Candidate;
        internal readonly PlaylistPrimaryStamp Prior, Wanted;
        internal readonly byte[] Raw;
        internal readonly long Generation;

        internal Prepared(BoundedPlaylistSnapshot admitted, BoundedPlaylistSnapshot selected,
            IReadOnlyList<Playlist> live, IReadOnlyList<Playlist> candidate, PlaylistPrimaryStamp prior,
            PlaylistPrimaryStamp wanted, byte[] raw, long generation)
        {
            Admitted = admitted;
            Selected = selected;
            Live = live;
            Candidate = candidate;
            Prior = prior;
            Wanted = wanted;
            Raw = raw;
            Generation = generation;
        }
    }

    private Prepared? Prepare(IReadOnlyList<Playlist> live, IReadOnlyList<Playlist> candidate,
        long generation, out PlaylistCommit? refusal)
    {
        refusal = null;
        if (_busy) { refusal = new(PlaylistCommitKind.Busy); return null; }
        var admitted = _admitted;
        var prior = _stamp;
        if (!Writable || admitted is null || prior is null)
        {
            refusal = new(PlaylistCommitKind.ReadOnly);
            return null;
        }
        if (generation != Generation || Generation == long.MaxValue)
        {
            refusal = new(PlaylistCommitKind.Stale);
            return null;
        }
        _busy = true; // before any list/indexer contact
        bool keep = false;
        try
        {
            if (!admitted.Matches(live)) { refusal = new(PlaylistCommitKind.Stale); return null; }
            var selected = BoundedPlaylistSnapshot.Capture(candidate);
            if (selected is null) { refusal = new(PlaylistCommitKind.Refused); return null; }
            if (!admitted.Matches(live) || !selected.Matches(candidate))
            {
                refusal = new(PlaylistCommitKind.Stale);
                return null;
            }
            if (string.Equals(selected.Encoded, admitted.Encoded, StringComparison.Ordinal))
            {
                refusal = new(PlaylistCommitKind.NoChange);
                return null;
            }
            byte[] raw = selected.Utf8Bytes();
            var wanted = PlaylistPrimaryStamp.FromBytes(raw);
            if (wanted is null) { refusal = new(PlaylistCommitKind.Refused); return null; }
            if (generation != Generation || !ReferenceEquals(_admitted, admitted) || _stamp != prior ||
                !admitted.Matches(live) || !selected.Matches(candidate))
            {
                refusal = new(PlaylistCommitKind.Stale);
                return null;
            }
            var prepared = new Prepared(admitted, selected, live, candidate, prior, wanted, raw, generation);
            keep = true;
            return prepared;
        }
        finally { if (!keep) _busy = false; }
    }

    private PlaylistCommit Complete(Prepared p, PlaylistPrimaryWrite? result)
    {
        // Only the calling UI/process owner after known worker terminal applies this.
        if (!_busy || !Writable || p.Generation != Generation || !ReferenceEquals(_admitted, p.Admitted) ||
            _stamp != p.Prior || !p.Admitted.Matches(p.Live) || !p.Selected.Matches(p.Candidate) ||
            PlaylistPrimaryStamp.FromBytes(p.Raw) != p.Wanted || result is null)
            return Unknown();
        if (result.Kind == PlaylistPrimaryWriteKind.RetainedRecovery && result.Stamp == p.Prior)
        {
            Invalidate();
            return new(PlaylistCommitKind.RetainedRecovery);
        }
        if (result.Kind == PlaylistPrimaryWriteKind.Retained && result.Stamp == p.Prior)
            return new(PlaylistCommitKind.Retained);
        if (result.Kind != PlaylistPrimaryWriteKind.Committed || result.Stamp != p.Wanted)
            return Unknown();
        _admitted = p.Selected;
        _stamp = p.Wanted;
        Generation++;
        return new(PlaylistCommitKind.Committed, p.Selected.Rows);
    }

    // Existing pure synchronous protocol tests use this exact shared prepare/complete path.
    internal PlaylistCommit Commit(IReadOnlyList<Playlist> live, IReadOnlyList<Playlist> candidate,
        long generation, Func<PlaylistPrimaryStamp, ReadOnlyMemory<byte>, PlaylistPrimaryWrite> writer)
    {
        var p = Prepare(live, candidate, generation, out var refusal);
        if (p is null) return refusal!;
        try
        {
            PlaylistPrimaryWrite result;
            try { result = writer(p.Prior, p.Raw); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return Unknown(); }
            return Complete(p, result);
        }
        catch { Invalidate(); throw; } // any unexpected post-attempt uncertainty is sticky
        finally { _busy = false; }
    }

    // Calling WinUI dispatcher owns prepare/complete. The worker closure receives only
    // immutable authority/payload and the process-owned file writer; no view/list/window.
    // No cancellation request can clear busy while the worker remains physically pending.
    internal async Task<PlaylistCommit> CommitAsync(IReadOnlyList<Playlist> live, IReadOnlyList<Playlist> candidate,
        long generation, Func<PlaylistPrimaryStamp, ReadOnlyMemory<byte>, PlaylistPrimaryWrite> writer)
    {
        var p = Prepare(live, candidate, generation, out var refusal);
        if (p is null) return refusal!;
        try
        {
            PlaylistPrimaryStamp prior = p.Prior;
            ReadOnlyMemory<byte> payload = p.Raw;
            PlaylistPrimaryWrite result;
            try
            {
                Task<PlaylistPrimaryWrite> worker = Task.Run(() => writer(prior, payload));
                result = await worker; // same dispatcher; known terminal before completion/release
                if (!worker.IsCompletedSuccessfully) return Unknown();
            }
            catch (OperationCanceledException) { return Unknown(); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return Unknown(); }
            return Complete(p, result);
        }
        catch { Invalidate(); throw; }
        finally { _busy = false; }
    }

    internal void Invalidate()
    {
        Writable = false;
        RecoveryReviewRequired = true;
    }
}

internal enum PlaylistCloseKind { Immediate, WaitForOwner, AlreadyPending }
internal readonly record struct PlaylistCloseRequest(PlaylistCloseKind Kind, Task? Completion = null);

// One process-owned writer and canonical playlist generation, independent of any window.
// In WinUI the custom Program entry point redirects same-key launches before creating App;
// methods here are confined to its dispatcher after the bounded initial load.
internal sealed class PlaylistPersistenceOwner
{
    private readonly PlaylistPersistenceSession _session;
    private readonly Func<PlaylistPrimaryStamp, ReadOnlyMemory<byte>, PlaylistPrimaryWrite> _writer;
    private IReadOnlyList<Playlist> _rows;
    private Task<PlaylistCommit>? _pending;
    private Task? _closeWait;
    private bool _closeReady;

    internal IReadOnlyList<Playlist> Rows => _rows;
    internal bool Writable => _session.Writable;
    internal bool RecoveryReviewRequired => _session.RecoveryReviewRequired;
    internal long Generation => _session.Generation;
    internal PlaylistOpenKind OpenKind => _session.OpenKind;
    internal bool Busy => _pending is not null;
    internal bool GracefulClosePending => _closeWait is not null;
    // Completion includes owner publication, not just worker return.
    internal Task WhenIdle => _pending is Task pending ? pending : Task.CompletedTask;

    // Dispatcher-confined: one synchronous close request captures the exact
    // pending owner completion and closes admission before the UI awaits it.
    // This is orderly user close only, not a forced shutdown/crash guarantee.
    internal PlaylistCloseRequest RequestGracefulClose()
    {
        if (_closeReady) return new(PlaylistCloseKind.Immediate);
        if (_closeWait is not null) return new(PlaylistCloseKind.AlreadyPending);
        if (_pending is null) return new(PlaylistCloseKind.Immediate);
        _closeWait = WhenIdle;
        return new(PlaylistCloseKind.WaitForOwner, _closeWait);
    }

    internal bool CompleteGracefulClose(Task terminal)
    {
        if (_closeReady || _closeWait is null || !ReferenceEquals(terminal, _closeWait) ||
            !terminal.IsCompleted || Busy) return false;
        _closeReady = true;
        // Never reopen write admission on a closing/recreated window. After
        // known terminal even a failed save may close; success is not implied.
        return true;
    }

    internal PlaylistPersistenceOwner(PlaylistPersistenceSession session,
        Func<PlaylistPrimaryStamp, ReadOnlyMemory<byte>, PlaylistPrimaryWrite> writer)
    {
        _session = session;
        _writer = writer;
        _rows = session.InitialRows;
    }

    internal Task<PlaylistCommit> Submit(IReadOnlyList<Playlist> viewRows,
        IReadOnlyList<Playlist> candidate, long generation)
    {
        if (GracefulClosePending) return Task.FromResult(new PlaylistCommit(PlaylistCommitKind.Closing));
        if (_pending is not null) return Task.FromResult(new PlaylistCommit(PlaylistCommitKind.Busy));
        if (!Writable) return Task.FromResult(new PlaylistCommit(PlaylistCommitKind.ReadOnly));
        if (!ReferenceEquals(viewRows, _rows) || generation != Generation)
            return Task.FromResult(new PlaylistCommit(PlaylistCommitKind.Stale));
        var completion = new TaskCompletionSource<PlaylistCommit>(TaskCreationOptions.RunContinuationsAsynchronously);
        _pending = completion.Task; // even reentrant candidate indexers see the owned pending commit
        _ = RunCommitAsync(completion, candidate, generation);
        return completion.Task;
    }

    private async Task RunCommitAsync(TaskCompletionSource<PlaylistCommit> completion,
        IReadOnlyList<Playlist> candidate, long generation)
    {
        try
        {
            PlaylistCommit result = await _session.CommitAsync(_rows, candidate, generation, _writer);
            if (result.Kind == PlaylistCommitKind.Committed)
            {
                if (result.Rows is null)
                {
                    _session.Invalidate();
                    result = new(PlaylistCommitKind.Unknown);
                }
                else _rows = result.Rows;
            }
            _pending = null;
            completion.SetResult(result);
        }
        catch (Exception ex)
        {
            _session.Invalidate();
            _pending = null;
            completion.SetException(ex);
        }
    }
}

// App-owned local primary only. Exact bytes/readback and a process-owned single writer
// are the authority; this is not hostile NTFS namespace/ACL/file-ID or power-loss proof.
internal static class PlaylistPrimaryFile
{
    private const string PrimaryName = "PlaylistsV1.txt";
    private const string RecoveryName = ".PlaylistsV1.recovery";
    private const FileAttributes NonLocal = FileAttributes.ReparsePoint | FileAttributes.Offline |
        FileAttributes.Device | (FileAttributes)0x00440000;

    internal static bool OrdinaryFailure(Exception ex) =>
        ex is IOException or UnauthorizedAccessException or ArgumentException or
        InvalidOperationException or NotSupportedException or System.Security.SecurityException;

    private static string? Parent(string path, string name)
    {
        if (!OperatingSystem.IsWindows() || !Path.IsPathFullyQualified(path) ||
            !string.Equals(Path.GetFullPath(path), path, StringComparison.Ordinal) ||
            !string.Equals(Path.GetFileName(path), name, StringComparison.Ordinal)) return null;
        string? root = Path.GetPathRoot(path);
        string? parent = Path.GetDirectoryName(path);
        if (root is null || parent is null || root.Length != 3 || !char.IsAsciiLetter(root[0]) ||
            root[1] != ':' || root[2] != '\\' || new DriveInfo(root).DriveType != DriveType.Fixed) return null;
        var chain = new Stack<string>();
        for (string? p = parent; p is not null; p = Path.GetDirectoryName(p))
        {
            if (chain.Count == 256) return null;
            chain.Push(p);
        }
        if (chain.Count == 0 || !string.Equals(chain.Peek(), root, StringComparison.OrdinalIgnoreCase)) return null;
        var admitted = new List<(string Path, FileAttributes Flags)>(chain.Count);
        while (chain.Count > 0)
        {
            foreach (var old in admitted)
                if (File.GetAttributes(old.Path) != old.Flags) return null;
            string next = chain.Pop();
            FileAttributes flags = File.GetAttributes(next);
            if ((flags & (FileAttributes.Directory | NonLocal)) != FileAttributes.Directory) return null;
            admitted.Add((next, flags));
        }
        foreach (var old in admitted)
            if (File.GetAttributes(old.Path) != old.Flags) return null;
        return parent;
    }

    private static bool OrdinaryLeaf(FileAttributes flags) =>
        (flags & (FileAttributes.Directory | NonLocal)) == 0;

    private sealed record NamedRead(PlaylistPrimaryReadKind Kind, byte[]? Raw = null);

    private static NamedRead ReadRawNamed(string path, string name, int maximum)
    {
        try
        {
            string? parent = Parent(path, name);
            if (parent is null || maximum <= 0) return new(PlaylistPrimaryReadKind.Unknown);
            FileAttributes flags;
            try { flags = File.GetAttributes(path); }
            catch (FileNotFoundException)
            {
                if (Parent(path, name) != parent) return new(PlaylistPrimaryReadKind.Unknown);
                try { _ = File.GetAttributes(path); return new(PlaylistPrimaryReadKind.Unknown); }
                catch (FileNotFoundException)
                {
                    return new(Parent(path, name) == parent ? PlaylistPrimaryReadKind.Absent : PlaylistPrimaryReadKind.Unknown);
                }
            }
            if (!OrdinaryLeaf(flags) || Parent(path, name) != parent ||
                File.GetAttributes(path) != flags) return new(PlaylistPrimaryReadKind.Unknown);
            using var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read,
                8192, FileOptions.SequentialScan);
            long length = stream.Length;
            if (length <= 0 || length > maximum) return new(PlaylistPrimaryReadKind.Refused);
            var raw = new byte[(int)length];
            stream.ReadExactly(raw);
            if (stream.ReadByte() != -1 || stream.Length != length ||
                Parent(path, name) != parent || File.GetAttributes(path) != flags)
                return new(PlaylistPrimaryReadKind.Unknown);
            return new(PlaylistPrimaryReadKind.Valid, raw);
        }
        catch (Exception ex) when (OrdinaryFailure(ex)) { return new(PlaylistPrimaryReadKind.Unknown); }
    }

    private static PlaylistPrimaryRead ReadNamed(string path, string name)
    {
        var read = ReadRawNamed(path, name, BoundedPlaylistSnapshot.MaxWireBytes);
        return read.Kind switch
        {
            PlaylistPrimaryReadKind.Absent => PlaylistPrimaryRead.Absent(),
            PlaylistPrimaryReadKind.Valid when read.Raw is not null => PlaylistPrimaryRead.FromBytes(read.Raw),
            PlaylistPrimaryReadKind.Refused => PlaylistPrimaryRead.Refused(),
            _ => PlaylistPrimaryRead.Unknown(),
        };
    }

    private static PlaylistRecoveryRead ReadRecovery(string path)
    {
        var read = ReadRawNamed(path, RecoveryName, PlaylistRecoveryRead.MaxBytes);
        return read.Kind switch
        {
            PlaylistPrimaryReadKind.Absent => PlaylistRecoveryRead.Absent(),
            PlaylistPrimaryReadKind.Valid when read.Raw is not null => PlaylistRecoveryRead.FromBytes(read.Raw),
            PlaylistPrimaryReadKind.Refused => PlaylistRecoveryRead.Refused(),
            _ => PlaylistRecoveryRead.Unknown(),
        };
    }

    internal static bool IsUnresolvedTempName(string name) =>
        string.Equals(name, PrimaryName + ".tmp", StringComparison.OrdinalIgnoreCase) ||
        name.StartsWith(".PlaylistsV1.", StringComparison.OrdinalIgnoreCase) &&
        name.EndsWith(".tmp", StringComparison.OrdinalIgnoreCase);

    // Pure finite name admission. Only the exact current candidate may
    // be present during a known transaction; all other recognized temp
    // names (including case aliases) and excess/unknown enumeration refuse.
    internal static bool TempNamespaceAdmission(IEnumerable<string> names, string? candidate)
    {
        if (candidate is not null && !PlaylistRecoveryRead.IsCandidateName(candidate)) return false;
        int visited = 0, admitted = 0;
        try
        {
            foreach (string name in names)
            {
                if (++visited > 4096 || string.IsNullOrEmpty(name) || name == "." || name == ".." ||
                    name.Length > 255 || name.Contains('/') || name.Contains('\\') || name.Contains('\0')) return false;
                if (IsUnresolvedTempName(name) &&
                    (candidate is null || !string.Equals(name, candidate, StringComparison.Ordinal) || ++admitted != 1))
                    return false;
            }
            return admitted == (candidate is null ? 0 : 1);
        }
        catch (Exception ex) when (OrdinaryFailure(ex)) { return false; }
    }

    // Names only in one qualified app-owned LocalFolder; no recursive walk,
    // temp body read or arbitrary deletion. Exact parent rejoin around the
    // bounded name roster; no claim about a hostile same-SID namespace.
    private static bool NoUnresolvedTempExcept(string primary, string parent, string? candidate = null)
    {
        try
        {
            if (Parent(primary, PrimaryName) != parent) return false;
            IEnumerable<string> Names()
            {
                foreach (string entry in Directory.EnumerateFileSystemEntries(parent, "*", SearchOption.TopDirectoryOnly))
                {
                    string? leaf = Path.GetFileName(entry);
                    if (string.IsNullOrEmpty(leaf)) throw new IOException("playlist temp name unknown");
                    yield return leaf;
                }
            }
            return TempNamespaceAdmission(Names(), candidate) && Parent(primary, PrimaryName) == parent;
        }
        catch (Exception ex) when (OrdinaryFailure(ex)) { return false; }
    }

    internal static PlaylistPrimaryRead Read(string path) => ReadNamed(path, PrimaryName);

    internal static PlaylistStartupRead ReadStartup(string path)
    {
        try
        {
            string? parent = Parent(path, PrimaryName);
            if (parent is null)
                return new(PlaylistPrimaryRead.Unknown(), PlaylistRecoveryRead.Unknown(), false);
            string marker = Path.Combine(parent, RecoveryName);
            var prior = ReadRecovery(marker);
            bool clear = NoUnresolvedTempExcept(path, parent);
            var primary = Read(path);
            var after = ReadRecovery(marker);
            if (!prior.SameMarker(after) || Parent(path, PrimaryName) != parent)
                return new(PlaylistPrimaryRead.Unknown(), PlaylistRecoveryRead.Unknown(), false);
            return new(primary, after, clear && NoUnresolvedTempExcept(path, parent));
        }
        catch (Exception ex) when (OrdinaryFailure(ex))
        { return new(PlaylistPrimaryRead.Unknown(), PlaylistRecoveryRead.Unknown(), false); }
    }

    internal static PlaylistPrimaryWrite Write(string path, PlaylistPrimaryStamp expected, ReadOnlyMemory<byte> payload)
    {
        PlaylistPrimaryStamp? wanted = PlaylistPrimaryStamp.FromBytes(payload.Span);
        if (expected is null || wanted is null || BoundedPlaylistSnapshot.DecodeGeneratedUtf8(payload.Span) is null)
            return PlaylistPrimaryWrite.Unknown();
        try
        {
            string? parent = Parent(path, PrimaryName);
            if (parent is null) return PlaylistPrimaryWrite.Unknown();
            string name = PlaylistRecoveryRead.NewCandidateName();
            string temp = Path.Combine(parent, name);
            string marker = Path.Combine(parent, RecoveryName);
            PlaylistPrimaryRead ObservePrimary() =>
                Parent(path, PrimaryName) == parent ? Read(path) : PlaylistPrimaryRead.Unknown();
            PlaylistPrimaryRead ObserveTemp() =>
                Parent(temp, name) == parent ? ReadNamed(temp, name) : PlaylistPrimaryRead.Unknown();
            PlaylistRecoveryRead ObserveRecovery() =>
                Parent(marker, RecoveryName) == parent ? ReadRecovery(marker) : PlaylistRecoveryRead.Unknown();
            void BirthNamed(string target, string leaf, ReadOnlySpan<byte> raw)
            {
                if (Parent(target, leaf) != parent) throw new IOException("playlist temporary parent changed");
                using var stream = new FileStream(target, FileMode.CreateNew, FileAccess.Write, FileShare.None);
                stream.Write(raw);
                stream.Flush(flushToDisk: true);
                // Returning after disposal is a known exclusive write/flush/close,
                // not a guarantee of persistence through power loss.
            }
            void Replace(bool present)
            {
                if (Parent(path, PrimaryName) != parent || Parent(temp, name) != parent)
                    throw new IOException("playlist replacement parent changed");
                if (present) File.Replace(temp, path, null, ignoreMetadataErrors: false);
                else File.Move(temp, path, overwrite: false);
            }
            void DeleteKnownRecovery(PlaylistRecoveryStamp stamp)
            {
                // A fixed named previously admitted recovery marker only.
                // No candidate deletion, rollback or blind cleanup after uncertainty.
                if (ObservePrimary().Stamp != wanted || ObserveTemp().Kind != PlaylistPrimaryReadKind.Absent ||
                    !NoUnresolvedTempExcept(path, parent) || ObserveRecovery().Marker != stamp ||
                    Parent(marker, RecoveryName) != parent)
                    throw new IOException("playlist recovery cleanup authority changed");
                File.Delete(marker);
            }
            return PlaylistPrimaryWriteProtocol.Apply(expected, wanted, name, ObservePrimary, ObserveRecovery,
                () => NoUnresolvedTempExcept(path, parent), () => NoUnresolvedTempExcept(path, parent, name),
                bytes => BirthNamed(marker, RecoveryName, bytes),
                () => BirthNamed(temp, name, payload.Span), ObserveTemp, Replace, DeleteKnownRecovery);
        }
        catch (Exception ex) when (OrdinaryFailure(ex)) { return PlaylistPrimaryWrite.Unknown(); }
    }
}

// Independently testable ordered primary-write protocol. A fixed exclusive recovery
// marker of exact prior raw bytes (or explicit prior absence) is known and rejoined
// before candidate birth and replacement. Any unresolved attempted transaction
// remains read-only across restart. Neither a thrown ReplaceFile nor Flush(true)
// proves rollback, file-ID/ACL continuity or power-loss durability.
internal static class PlaylistPrimaryWriteProtocol
{
    internal static PlaylistPrimaryWrite Apply(PlaylistPrimaryStamp expected, PlaylistPrimaryStamp wanted,
        string candidateName, Func<PlaylistPrimaryRead> primary, Func<PlaylistRecoveryRead> recovery,
        Func<bool> noUnresolvedTemp, Func<bool> onlyCurrentTemp,
        Action<byte[]> birthRecoveryFlushClose, Action birthFlushClose,
        Func<PlaylistPrimaryRead> temporary, Action<bool> replace, Action<PlaylistRecoveryStamp> deleteKnownRecovery)
    {
        PlaylistPrimaryRead Observe(Func<PlaylistPrimaryRead> read)
        {
            try { return read() ?? PlaylistPrimaryRead.Unknown(); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return PlaylistPrimaryRead.Unknown(); }
        }
        PlaylistRecoveryRead ObserveRecovery()
        {
            try { return recovery() ?? PlaylistRecoveryRead.Unknown(); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return PlaylistRecoveryRead.Unknown(); }
        }
        bool Clear()
        {
            try { return noUnresolvedTemp(); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return false; }
        }
        bool OnlyCurrent()
        {
            try { return onlyCurrentTemp(); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return false; }
        }
        PlaylistPrimaryWrite RetainedOrUnknown() => Observe(primary).Stamp == expected
            ? new(PlaylistPrimaryWriteKind.RetainedRecovery, expected) : PlaylistPrimaryWrite.Unknown();

        if (expected is null || wanted is null || !wanted.Present || !PlaylistRecoveryRead.IsCandidateName(candidateName))
            return PlaylistPrimaryWrite.Unknown();
        var initial = Observe(primary);
        if (initial.Stamp != expected || ObserveRecovery().Kind != PlaylistRecoveryKind.Absent ||
            !Clear() || Observe(temporary).Kind != PlaylistPrimaryReadKind.Absent)
            return PlaylistPrimaryWrite.Unknown();
        byte[]? markerBytes = PlaylistRecoveryRead.Create(initial, candidateName);
        if (markerBytes is null) return PlaylistPrimaryWrite.Unknown();
        var admitted = PlaylistRecoveryRead.FromBytes(markerBytes);
        if (admitted.Kind != PlaylistRecoveryKind.Valid || admitted.Marker is null ||
            admitted.Prior?.Stamp != expected || admitted.CandidateName != candidateName)
            return PlaylistPrimaryWrite.Unknown();
        bool MarkerExact() => admitted.SameMarker(ObserveRecovery());

        try
        {
            // After any birth attempt, even before a known close, uncertainty
            // remains visible and blocks another write. No automatic restore.
            birthRecoveryFlushClose(markerBytes);
            if (!MarkerExact() || Observe(primary).Stamp != expected || !Clear() ||
                Observe(temporary).Kind != PlaylistPrimaryReadKind.Absent)
                return RetainedOrUnknown();
            birthFlushClose();
            if (Observe(temporary).Stamp != wanted || Observe(primary).Stamp != expected ||
                !MarkerExact() || !OnlyCurrent() || Observe(temporary).Stamp != wanted)
                return RetainedOrUnknown();
            replace(expected.Present);
            if (Observe(primary).Stamp != wanted || Observe(temporary).Kind != PlaylistPrimaryReadKind.Absent ||
                !MarkerExact() || !Clear()) return PlaylistPrimaryWrite.Unknown();
            // The one known commit path only: no marker deletion after an
            // uncertain return and no deletion of any candidate/orphan.
            deleteKnownRecovery(admitted.Marker);
            if (ObserveRecovery().Kind != PlaylistRecoveryKind.Absent ||
                Observe(primary).Stamp != wanted || Observe(temporary).Kind != PlaylistPrimaryReadKind.Absent || !Clear())
                return PlaylistPrimaryWrite.Unknown();
            return new(PlaylistPrimaryWriteKind.Committed, wanted);
        }
        catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return RetainedOrUnknown(); }
    }
}
