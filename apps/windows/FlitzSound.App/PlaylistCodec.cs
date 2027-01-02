using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Security.Cryptography;
using System.Text;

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
    private PlaylistPrimaryRead(PlaylistPrimaryReadKind kind, PlaylistPrimaryStamp? stamp, IReadOnlyList<Playlist>? rows)
    {
        Kind = kind;
        Stamp = stamp;
        Rows = rows;
    }

    internal static PlaylistPrimaryRead Absent() =>
        new(PlaylistPrimaryReadKind.Absent, PlaylistPrimaryStamp.Absent, null);
    internal static PlaylistPrimaryRead Refused() => new(PlaylistPrimaryReadKind.Refused, null, null);
    internal static PlaylistPrimaryRead Unknown() => new(PlaylistPrimaryReadKind.Unknown, null, null);

    internal static PlaylistPrimaryRead FromBytes(ReadOnlySpan<byte> raw)
    {
        var stamp = PlaylistPrimaryStamp.FromBytes(raw);
        if (stamp is null) return Refused();
        var rows = BoundedPlaylistSnapshot.DecodeUtf8(raw);
        return rows is null ? Refused() : new(PlaylistPrimaryReadKind.Valid, stamp, rows.AsReadOnly());
    }
}

internal enum PlaylistPrimaryWriteKind { Committed, Retained, Unknown }
internal sealed record PlaylistPrimaryWrite(PlaylistPrimaryWriteKind Kind, PlaylistPrimaryStamp? Stamp)
{
    internal static PlaylistPrimaryWrite Unknown() => new(PlaylistPrimaryWriteKind.Unknown, null);
}

internal enum PlaylistOpenKind { Primary, LegacyMigration, Empty, ReadOnlyPrimary, ReadOnlyLegacy }
internal enum PlaylistCommitKind { Committed, NoChange, Refused, Stale, Busy, ReadOnly, Retained, Unknown }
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
    internal long Generation { get; private set; }
    internal PlaylistOpenKind OpenKind { get; }
    internal IReadOnlyList<Playlist> InitialRows { get; }

    private PlaylistPersistenceSession(IReadOnlyList<Playlist> rows, PlaylistPrimaryStamp? stamp,
        bool writable, PlaylistOpenKind kind)
    {
        InitialRows = rows;
        OpenKind = kind;
        _admitted = BoundedPlaylistSnapshot.Capture(rows);
        _stamp = stamp;
        Writable = writable && stamp is not null && _admitted is not null;
    }

    internal static PlaylistPersistenceSession Open(PlaylistPrimaryRead primary,
        bool legacyReadKnown, string? legacy)
    {
        if (primary.Kind == PlaylistPrimaryReadKind.Valid && primary.Rows is not null)
            return new(primary.Rows, primary.Stamp, true, PlaylistOpenKind.Primary);
        // Only positive absence permits a new or migrated primary. An unknown, corrupt,
        // empty-file or over-limit primary is untouched; legacy is recovery display only.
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
        Writable = false;
        return new(PlaylistCommitKind.Unknown);
    }

    internal PlaylistCommit Commit(IReadOnlyList<Playlist> live, IReadOnlyList<Playlist> candidate,
        long generation, Func<PlaylistPrimaryStamp, ReadOnlyMemory<byte>, PlaylistPrimaryWrite> writer)
    {
        if (_busy) return new(PlaylistCommitKind.Busy);
        var admitted = _admitted;
        var prior = _stamp;
        if (!Writable || admitted is null || prior is null) return new(PlaylistCommitKind.ReadOnly);
        if (generation != Generation || Generation == long.MaxValue) return new(PlaylistCommitKind.Stale);
        _busy = true; // before any list/indexer contact, including candidate capture
        bool writerAttempted = false;
        try
        {
            if (!admitted.Matches(live)) return new(PlaylistCommitKind.Stale);
            var selected = BoundedPlaylistSnapshot.Capture(candidate);
            if (selected is null) return new(PlaylistCommitKind.Refused);
            if (!admitted.Matches(live) || !selected.Matches(candidate)) return new(PlaylistCommitKind.Stale);
            if (string.Equals(selected.Encoded, admitted.Encoded, StringComparison.Ordinal))
                return new(PlaylistCommitKind.NoChange);
            byte[] raw = selected.Utf8Bytes();
            var wanted = PlaylistPrimaryStamp.FromBytes(raw);
            if (wanted is null) return new(PlaylistCommitKind.Refused);
            if (generation != Generation || !ReferenceEquals(_admitted, admitted) || _stamp != prior ||
                !admitted.Matches(live) || !selected.Matches(candidate)) return new(PlaylistCommitKind.Stale);
            PlaylistPrimaryWrite result;
            writerAttempted = true;
            try { result = writer(prior, raw); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return Unknown(); }
            catch { Writable = false; throw; }
            if (generation != Generation || !ReferenceEquals(_admitted, admitted) || _stamp != prior ||
                !admitted.Matches(live) || !selected.Matches(candidate) ||
                PlaylistPrimaryStamp.FromBytes(raw) != wanted || result is null)
                return Unknown();
            if (result.Kind == PlaylistPrimaryWriteKind.Retained && result.Stamp == prior)
                return new(PlaylistCommitKind.Retained);
            if (result.Kind != PlaylistPrimaryWriteKind.Committed || result.Stamp != wanted)
                return Unknown();
            _admitted = selected;
            _stamp = wanted;
            Generation++;
            return new(PlaylistCommitKind.Committed, selected.Rows);
        }
        catch
        {
            // Unexpected validation/collection failures after the writer may hide a mutation.
            if (writerAttempted) Writable = false;
            throw;
        }
        finally { _busy = false; }
    }
}

// App-owned local primary only. Exact bytes/readback and a process-owned single writer
// are the authority; this is not hostile NTFS namespace/ACL/file-ID or power-loss proof.
internal static class PlaylistPrimaryFile
{
    private const string PrimaryName = "PlaylistsV1.txt";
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

    private static PlaylistPrimaryRead ReadNamed(string path, string name)
    {
        try
        {
            string? parent = Parent(path, name);
            if (parent is null) return PlaylistPrimaryRead.Unknown();
            FileAttributes flags;
            try { flags = File.GetAttributes(path); }
            catch (FileNotFoundException)
            {
                if (Parent(path, name) != parent) return PlaylistPrimaryRead.Unknown();
                try { _ = File.GetAttributes(path); return PlaylistPrimaryRead.Unknown(); }
                catch (FileNotFoundException)
                {
                    return Parent(path, name) == parent ? PlaylistPrimaryRead.Absent() : PlaylistPrimaryRead.Unknown();
                }
            }
            if (!OrdinaryLeaf(flags) || Parent(path, name) != parent ||
                File.GetAttributes(path) != flags) return PlaylistPrimaryRead.Unknown();
            using var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read,
                8192, FileOptions.SequentialScan);
            long length = stream.Length;
            if (length <= 0 || length > BoundedPlaylistSnapshot.MaxWireBytes) return PlaylistPrimaryRead.Refused();
            var raw = new byte[(int)length];
            stream.ReadExactly(raw);
            if (stream.ReadByte() != -1 || stream.Length != length ||
                Parent(path, name) != parent || File.GetAttributes(path) != flags)
                return PlaylistPrimaryRead.Unknown();
            return PlaylistPrimaryRead.FromBytes(raw);
        }
        catch (Exception ex) when (OrdinaryFailure(ex)) { return PlaylistPrimaryRead.Unknown(); }
    }

    internal static PlaylistPrimaryRead Read(string path) => ReadNamed(path, PrimaryName);

    internal static PlaylistPrimaryWrite Write(string path, PlaylistPrimaryStamp expected, ReadOnlyMemory<byte> payload)
    {
        PlaylistPrimaryStamp? wanted = PlaylistPrimaryStamp.FromBytes(payload.Span);
        if (expected is null || wanted is null || BoundedPlaylistSnapshot.DecodeGeneratedUtf8(payload.Span) is null)
            return PlaylistPrimaryWrite.Unknown();
        try
        {
            string? parent = Parent(path, PrimaryName);
            if (parent is null) return PlaylistPrimaryWrite.Unknown();
            string name = ".PlaylistsV1." + Guid.NewGuid().ToString("N") + ".tmp";
            string temp = Path.Combine(parent, name);
            PlaylistPrimaryRead ObservePrimary() =>
                Parent(path, PrimaryName) == parent ? Read(path) : PlaylistPrimaryRead.Unknown();
            PlaylistPrimaryRead ObserveTemp() =>
                Parent(temp, name) == parent ? ReadNamed(temp, name) : PlaylistPrimaryRead.Unknown();
            void Birth()
            {
                if (Parent(temp, name) != parent) throw new IOException("playlist temporary parent changed");
                using var stream = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None);
                stream.Write(payload.Span);
                stream.Flush(flushToDisk: true);
                // Returning after using disposal is the known exclusive birth/write/flush/close.
            }
            void Replace(bool present)
            {
                if (Parent(path, PrimaryName) != parent || Parent(temp, name) != parent)
                    throw new IOException("playlist replacement parent changed");
                if (present) File.Replace(temp, path, null, ignoreMetadataErrors: false);
                else File.Move(temp, path, overwrite: false);
            }
            void DeleteKnownTemp()
            {
                if (Parent(temp, name) == parent) File.Delete(temp);
            }
            return PlaylistPrimaryWriteProtocol.Apply(expected, wanted, ObservePrimary, Birth,
                ObserveTemp, Replace, DeleteKnownTemp);
        }
        catch (Exception ex) when (OrdinaryFailure(ex)) { return PlaylistPrimaryWrite.Unknown(); }
    }
}

// Independently testable ordered primary-write protocol. Only an observed exact
// primary authorizes birth; only a known complete temp and re-observed original
// authorize replacement; only known replacement and exact post-read authorize live apply.
internal static class PlaylistPrimaryWriteProtocol
{
    internal static PlaylistPrimaryWrite Apply(PlaylistPrimaryStamp expected, PlaylistPrimaryStamp wanted,
        Func<PlaylistPrimaryRead> primary, Action birthFlushClose, Func<PlaylistPrimaryRead> temporary,
        Action<bool> replace, Action deleteKnownTemporary)
    {
        PlaylistPrimaryRead Observe(Func<PlaylistPrimaryRead> read)
        {
            try { return read() ?? PlaylistPrimaryRead.Unknown(); }
            catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return PlaylistPrimaryRead.Unknown(); }
        }
        PlaylistPrimaryWrite RetainedOrUnknown() => Observe(primary).Stamp == expected
            ? new(PlaylistPrimaryWriteKind.Retained, expected) : PlaylistPrimaryWrite.Unknown();

        if (expected is null || wanted is null || !wanted.Present || Observe(primary).Stamp != expected)
            return PlaylistPrimaryWrite.Unknown();
        bool flushed = false, tempProved = false, replacementAttempted = false;
        try
        {
            birthFlushClose();
            flushed = true;
            if (Observe(temporary).Stamp != wanted) return RetainedOrUnknown();
            tempProved = true;
            if (Observe(primary).Stamp != expected) return RetainedOrUnknown();
            if (Observe(temporary).Stamp != wanted)
            {
                tempProved = false;
                return RetainedOrUnknown();
            }
            replacementAttempted = true;
            replace(expected.Present);
            if (Observe(primary).Stamp != wanted ||
                Observe(temporary).Kind != PlaylistPrimaryReadKind.Absent)
                return PlaylistPrimaryWrite.Unknown();
            return new(PlaylistPrimaryWriteKind.Committed, wanted);
        }
        catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { return RetainedOrUnknown(); }
        finally
        {
            // Only a known complete, exclusively created own temp before any replacement
            // attempt can be cleaned, and only after exact candidate proof once again.
            // Unknown partial/replacement paths remain; no arbitrary deletion or retry.
            if (flushed && tempProved && !replacementAttempted)
            {
                try
                {
                    if (Observe(temporary).Stamp == wanted) deleteKnownTemporary();
                }
                catch (Exception ex) when (PlaylistPrimaryFile.OrdinaryFailure(ex)) { /* leave uncertain temp */ }
            }
        }
    }
}
