using System;
using System.Collections.Generic;

namespace FlitzSound.App.Tests;

/// <summary>
/// PlaylistCodec pure-logic tests: the PlaylistsV1
/// stored-string wire format (length-prefixed fields), its
/// round-trip through separator/unicode content, absent vs
/// malformed input (empty list vs null, never partial), and
/// the overflow-safe field-length bounds check, mirroring
/// the Android QueueStateCodec tests for the same format
/// family, and which stored source wins at startup.
/// Persistence itself (LocalFolder file / legacy
/// LocalSettings read/write in MainWindow) is not
/// exercised here.
/// </summary>
internal static class PlaylistCodecTests
{
    public static void Register(
        List<(string Name, Action Run)> tests)
    {
        tests.Add(("playlists/wire-format-pinned", WireFormat));
        tests.Add(("playlists/round-trip-separators",
                   RoundTripSeparators));
        tests.Add(("playlists/round-trip-empty-parts",
                   RoundTripEmptyParts));
        tests.Add(("playlists/absent-decodes-empty",
                   AbsentDecodesEmpty));
        tests.Add(("playlists/malformed-decodes-null",
                   MalformedDecodesNull));
        tests.Add(("playlists/count-mismatch-decodes-null",
                   CountMismatch));
        tests.Add(("playlists/overflowing-length-decodes-null",
                   OverflowingLength));
        tests.Add(("playlists/remove-track-at",
                   RemoveTrackAt));
        tests.Add(("playlists/unicode-round-trip",
                   UnicodeRoundTrip));
        tests.Add(("playlists/snapshot-paths-skips-pathless",
                   SnapshotPathsSkipsPathless));
        tests.Add(("playlists/stored-source-resolution",
                   StoredSourceResolution));
        tests.Add(("playlists/large-playlist-round-trip",
                   LargePlaylistRoundTrip));
        tests.Add(("queue/round-trip-index",
                   QueueRoundTrip));
        tests.Add(("queue/unsavable-and-malformed",
                   QueueUnsavableAndMalformed));
        tests.Add(("queue/restored-index-after-skips",
                   QueueRestoredIndex));
        tests.Add(("queue/position-round-trip-and-v1",
                   QueuePositionRoundTrip));
        tests.Add(("queue/restored-position-guards",
                   QueueRestoredPosition));
    }

    private static void RemoveTrackAt()
    {
        // Removal is by position: a duplicated path loses
        // only the selected occurrence, the remaining order
        // is kept, and the input playlist is not mutated.
        var playlist = new Playlist("Mix",
            new[] { "a.fls", "b.fls", "a.fls" });
        Playlist? removed =
            PlaylistCodec.RemoveTrackAt(playlist, 2);
        Check.True(removed != null, "remove duplicate not null");
        Check.Equal("Mix", removed!.Name, "remove keeps name");
        Check.Equal(2, removed.Paths.Count, "remove count");
        Check.Equal("a.fls", removed.Paths[0],
                    "first duplicate kept");
        Check.Equal("b.fls", removed.Paths[1],
                    "order kept after removal");
        Check.Equal(3, playlist.Paths.Count,
                    "input playlist not mutated");
        Playlist? middle =
            PlaylistCodec.RemoveTrackAt(playlist, 1);
        Check.True(middle != null, "remove middle not null");
        Check.Equal("a.fls", middle!.Paths[1],
                    "middle removal closes the gap");
        // An index naming no track removes nothing.
        Check.True(PlaylistCodec.RemoveTrackAt(playlist, -1)
                   == null, "negative index removes nothing");
        Check.True(PlaylistCodec.RemoveTrackAt(playlist, 3)
                   == null, "past-end index removes nothing");
        Check.True(PlaylistCodec.RemoveTrackAt(
                       new Playlist("Empty", new string[0]), 0)
                   == null, "empty playlist removes nothing");
    }

    // Playlist record equality compares Paths by reference,
    // so compare name and paths element by element.
    private static void CheckPlaylists(
        IReadOnlyList<Playlist> expected,
        List<Playlist>? actual, string what)
    {
        Check.True(actual != null, $"{what}: decode not null");
        Check.Equal(expected.Count, actual!.Count,
                    $"{what}: playlist count");
        for (int i = 0; i < expected.Count; i++)
        {
            Check.Equal(expected[i].Name, actual[i].Name,
                        $"{what}: name[{i}]");
            Check.Equal(expected[i].Paths.Count,
                        actual[i].Paths.Count,
                        $"{what}: path count[{i}]");
            for (int j = 0; j < expected[i].Paths.Count; j++)
                Check.Equal(expected[i].Paths[j],
                            actual[i].Paths[j],
                            $"{what}: path[{i}][{j}]");
        }
    }

    private static void WireFormat()
    {
        // Pins the stored PlaylistsV1 format byte for byte:
        // count, then per playlist name, path count, paths,
        // each as "<length>:<chars>".
        var playlists = new List<Playlist>
        {
            new("A", new[] { "x", "yy" }),
        };
        Check.Equal("1:11:A1:21:x2:yy",
                    PlaylistCodec.Encode(playlists),
                    "encoded form");
        Check.Equal("1:0",
                    PlaylistCodec.Encode(new List<Playlist>()),
                    "empty encoded form");
    }

    private static void RoundTripSeparators()
    {
        var playlists = new List<Playlist>
        {
            new("Mix: 1\n2", new[]
            {
                @"C:\Music\a:b.fls",
                "3:not-a-field",
                "line1\nline2",
            }),
            new("Second", new[] { "only.fls" }),
        };
        CheckPlaylists(playlists,
            PlaylistCodec.Decode(PlaylistCodec.Encode(playlists)),
            "separator round-trip");
    }

    private static void RoundTripEmptyParts()
    {
        var playlists = new List<Playlist>
        {
            new("", new string[0]),
            new("Named", new[] { "" }),
        };
        CheckPlaylists(playlists,
            PlaylistCodec.Decode(PlaylistCodec.Encode(playlists)),
            "empty name/paths round-trip");
    }

    private static void AbsentDecodesEmpty()
    {
        // No stored value (first run) is an empty library,
        // not corruption: Decode returns an empty list, and
        // only malformed non-empty input returns null.
        CheckPlaylists(new List<Playlist>(),
                       PlaylistCodec.Decode(null), "null input");
        CheckPlaylists(new List<Playlist>(),
                       PlaylistCodec.Decode(""), "empty input");
        CheckPlaylists(new List<Playlist>(),
                       PlaylistCodec.Decode("1:0"), "stored empty");
    }

    private static void MalformedDecodesNull()
    {
        string good = PlaylistCodec.Encode(new List<Playlist>
        {
            new("A", new[] { "x" }),
        });
        string[] malformed =
        {
            "garbage",          // no length prefix
            "1:x",              // count not a number
            "2:-1",             // negative count
            "-1:x",             // negative field length
            "3:1.5",            // non-integer count
            good.Substring(0, good.Length - 2), // truncated
            good + "1:x",       // trailing junk
        };
        foreach (string input in malformed)
        {
            Check.True(PlaylistCodec.Decode(input) == null,
                       $"malformed decodes null: {input}");
        }
    }

    private static void CountMismatch()
    {
        // Header counts that the fields do not satisfy must
        // not yield a partial list.
        Check.True(PlaylistCodec.Decode("1:2") == null,
                   "two playlists claimed, none present");
        Check.True(PlaylistCodec.Decode("1:11:A1:2") == null,
                   "two paths claimed, none present");
        Check.True(
            PlaylistCodec.Decode("1:11:A1:11:x1:y") == null,
            "extra field after one complete playlist");
    }

    private static void OverflowingLength()
    {
        // Int32.MaxValue field length must not overflow the
        // bounds check (colon + 1 + length wraps negative in
        // unchecked arithmetic and Substring would throw);
        // malformed input decodes to null per the contract.
        Check.True(
            PlaylistCodec.Decode("2147483647:x") == null,
            "overflowing first field length");
        Check.True(
            PlaylistCodec.Decode("1:11:A2147483647:x") == null,
            "overflowing nested field length");
    }

    private static void UnicodeRoundTrip()
    {
        // Lengths are UTF-16 code units: a surrogate pair
        // counts as 2 and must survive intact.
        var playlists = new List<Playlist>
        {
            new("Caf\u00E9 \U0001F600",
                new[] { "caf\u00E9-\U0001F600.fls" }),
        };
        CheckPlaylists(playlists,
            PlaylistCodec.Decode(PlaylistCodec.Encode(playlists)),
            "unicode round-trip");
    }

    private static void SnapshotPathsSkipsPathless()
    {
        // Broker-granted files can carry no path; a playlist
        // snapshot stores paths only, so those entries are
        // skipped and counted for the status line, never
        // silently dropped. All-pathless yields no paths,
        // which the caller turns into "no playlist created"
        // instead of persisting an empty playlist.
        (List<string> paths, int skipped) =
            PlaylistCodec.SnapshotPaths(new string?[]
            {
                @"C:\Music\a.fls", "", null, @"C:\Music\b.fls",
            });
        Check.Equal(2, paths.Count, "snapshot path count");
        Check.Equal(@"C:\Music\a.fls", paths[0], "snapshot path[0]");
        Check.Equal(@"C:\Music\b.fls", paths[1], "snapshot path[1]");
        Check.Equal(2, skipped, "snapshot skipped count");

        (List<string> none, int allSkipped) =
            PlaylistCodec.SnapshotPaths(new string?[] { "", null });
        Check.Equal(0, none.Count, "all-pathless snapshot empty");
        Check.Equal(2, allSkipped, "all-pathless skipped count");

        (List<string> all, int noneSkipped) =
            PlaylistCodec.SnapshotPaths(new string?[] { "x.fls" });
        Check.Equal(1, all.Count, "all-pathed snapshot count");
        Check.Equal(0, noneSkipped, "all-pathed skipped count");
    }

    private static void StoredSourceResolution()
    {
        // The LocalFolder file wins once present, including a
        // stored empty set: deleting the last playlist must
        // not resurrect the stale legacy LocalSettings value.
        string legacy = PlaylistCodec.Encode(new List<Playlist>
        {
            new("Old", new[] { "old.fls" }),
        });
        string file = PlaylistCodec.Encode(new List<Playlist>
        {
            new("New", new[] { "new.fls" }),
        });
        CheckPlaylists(
            new List<Playlist> { new("New", new[] { "new.fls" }) },
            PlaylistCodec.ResolveStored(file, legacy),
            "file wins over legacy");
        CheckPlaylists(new List<Playlist>(),
            PlaylistCodec.ResolveStored("1:0", legacy),
            "stored empty file wins over legacy");
        // Absent/empty/malformed file falls back to the legacy
        // value so older builds' playlists migrate; both
        // absent or malformed is an empty set, never null.
        CheckPlaylists(
            new List<Playlist> { new("Old", new[] { "old.fls" }) },
            PlaylistCodec.ResolveStored(null, legacy),
            "absent file uses legacy");
        CheckPlaylists(
            new List<Playlist> { new("Old", new[] { "old.fls" }) },
            PlaylistCodec.ResolveStored("", legacy),
            "empty file uses legacy");
        CheckPlaylists(
            new List<Playlist> { new("Old", new[] { "old.fls" }) },
            PlaylistCodec.ResolveStored("garbage", legacy),
            "malformed file uses legacy");
        CheckPlaylists(new List<Playlist>(),
            PlaylistCodec.ResolveStored(null, null),
            "both absent is empty");
        CheckPlaylists(new List<Playlist>(),
            PlaylistCodec.ResolveStored("garbage", "also-bad"),
            "both malformed is empty");
    }

    private static void LargePlaylistRoundTrip()
    {
        // One library snapshot easily exceeds the 8192-byte
        // LocalSettings value cap that silently lost
        // playlists before the LocalFolder file store: 200
        // typical paths encode to well over 8192 chars, and
        // the codec itself must round-trip them intact.
        var paths = new List<string>();
        for (int i = 0; i < 200; i++)
            paths.Add(
                $@"C:\Users\Greg\Music\Artist Name\Album Name\{i:00} Track Title.flac");
        var playlists = new List<Playlist>
        {
            new("Playlist 1", paths),
        };
        string encoded = PlaylistCodec.Encode(playlists);
        Check.True(encoded.Length > 8192,
                   "large snapshot exceeds settings cap");
        CheckPlaylists(playlists,
            PlaylistCodec.Decode(encoded),
            "large playlist round-trip");
        CheckPlaylists(playlists,
            PlaylistCodec.ResolveStored(encoded, null),
            "large playlist resolves from file");
    }

    private static void QueueRoundTrip()
    {
        var paths = new List<string?>
        {
            @"C:\Music\Song #1.flac",
            @"C:\Music\a:b;c.fls",
            @"D:\Other\Track.flac",
        };
        string? encoded = PlaylistCodec.EncodeQueue(paths, 1);
        Check.True(encoded != null, "queue encodes");
        QueueSnapshot? decoded =
            PlaylistCodec.DecodeQueue(encoded);
        Check.True(decoded != null, "queue decodes");
        Check.Equal(1, decoded!.Index, "queue index");
        Check.Equal(3, decoded.Paths.Count, "queue count");
        Check.Equal(paths[1], decoded.Paths[1],
            "separator path survives");
    }

    private static void QueueUnsavableAndMalformed()
    {
        // Pathless entries must not be silently dropped: that
        // would shift later indices and restore a different
        // queue. Null tells the caller to clear the saved one.
        Check.Equal<string?>(null, PlaylistCodec.EncodeQueue(
            new List<string?> { @"C:\a.flac", "" }, 0),
            "pathless entry unsavable");
        Check.Equal<string?>(null, PlaylistCodec.EncodeQueue(
            new List<string?>(), 0), "empty queue unsavable");
        Check.Equal<string?>(null, PlaylistCodec.EncodeQueue(
            new List<string?> { @"C:\a.flac" }, 1),
            "index out of range unsavable");
        Check.Equal<QueueSnapshot?>(null,
            PlaylistCodec.DecodeQueue(null), "absent is null");
        Check.Equal<QueueSnapshot?>(null,
            PlaylistCodec.DecodeQueue("garbage"),
            "malformed is null");
        Check.Equal<QueueSnapshot?>(null,
            PlaylistCodec.DecodeQueue("1:1" + "1:2" + "7:a.flacx"),
            "truncated is null, never partial");
    }

    private static void QueueRestoredIndex()
    {
        // Saved current survived: its shifted index.
        Check.Equal(1, PlaylistCodec.RestoredQueueIndex(
            2, new List<bool> { true, false, true, true }),
            "survived current remaps");
        // Saved current missing: next survivor after it.
        Check.Equal(1, PlaylistCodec.RestoredQueueIndex(
            1, new List<bool> { true, false, true }),
            "missing current takes next survivor");
        // Nothing after: last survivor before it.
        Check.Equal(0, PlaylistCodec.RestoredQueueIndex(
            2, new List<bool> { true, false, false }),
            "missing tail takes last survivor");
        Check.Equal(-1, PlaylistCodec.RestoredQueueIndex(
            0, new List<bool> { false, false }),
            "nothing survived restores nothing");
        Check.Equal(-1, PlaylistCodec.RestoredQueueIndex(
            5, new List<bool> { true }),
            "saved index out of range restores nothing");
    }

    private static void QueuePositionRoundTrip()
    {
        var paths = new List<string?> { @"C:\a.flac" };
        string? encoded =
            PlaylistCodec.EncodeQueue(paths, 0, 83_000);
        Check.True(encoded != null, "queue with position encodes");
        QueueSnapshot? decoded =
            PlaylistCodec.DecodeQueue(encoded);
        Check.True(decoded != null, "queue with position decodes");
        Check.Equal(83_000L, decoded!.PositionMs,
            "position survives round-trip");
        // A version-1 queue (no position field) still
        // decodes, at the track start.
        QueueSnapshot? v1 = PlaylistCodec.DecodeQueue(
            "1:1" + "1:1" + "6:a.flac" + "1:0");
        Check.True(v1 != null, "v1 queue decodes");
        Check.Equal(0L, v1!.PositionMs, "v1 position is 0");
        Check.Equal<string?>(null,
            PlaylistCodec.EncodeQueue(paths, 0, -1),
            "negative position unsavable");
        Check.Equal<QueueSnapshot?>(null,
            PlaylistCodec.DecodeQueue(
                "1:2" + "1:1" + "6:a.flac" + "1:0" + "2:-5"),
            "negative stored position is malformed");
        Check.Equal<QueueSnapshot?>(null,
            PlaylistCodec.DecodeQueue(
                "1:3" + "1:1" + "6:a.flac" + "1:0" + "1:0"),
            "unknown version is malformed");
    }

    private static void QueueRestoredPosition()
    {
        // Saved current survived: its position applies.
        Check.Equal(83_000L,
            PlaylistCodec.RestoredQueuePositionMs(
                1, new List<bool> { true, true }, 83_000),
            "survived current keeps position");
        // Saved current missing: the neighbouring survivor
        // starts at its own beginning.
        Check.Equal(0L,
            PlaylistCodec.RestoredQueuePositionMs(
                1, new List<bool> { true, false }, 83_000),
            "missing current drops position");
        // At/past the end (finished, or a shorter file now
        // sits at the path): start over, never seek to the
        // exact end.
        Check.Equal(83_000L,
            PlaylistCodec.RestoredPositionMs(83_000, 200_000),
            "mid-track position kept");
        Check.Equal(0L,
            PlaylistCodec.RestoredPositionMs(200_000, 200_000),
            "end position restarts");
        Check.Equal(0L,
            PlaylistCodec.RestoredPositionMs(83_000, 60_000),
            "past-end position restarts");
        Check.Equal(0L,
            PlaylistCodec.RestoredPositionMs(0, 200_000),
            "zero stays zero");
    }
}
