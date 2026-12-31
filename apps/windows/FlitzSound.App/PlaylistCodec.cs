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
