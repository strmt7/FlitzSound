using System;
using System.Collections.Generic;
using System.IO;

namespace FlitzSound.App.Tests;

/// <summary>
/// PlaylistCodec pure-logic tests: the PlaylistsV1
/// stored-string wire format (length-prefixed fields), its
/// round-trip through separator/unicode content, absent vs
/// malformed input (empty list vs null, never partial), and
/// the overflow-safe field-length bounds check, mirroring
/// the Android QueueStateCodec tests for the same format
/// family, and which stored source wins at startup.
/// Pure bounded primary transaction/protocol controls are included. Actual
/// LocalFolder / LocalSettings, filesystem and WinUI lifecycle are not
/// exercised; the adapter test refuses an unqualified relative role.
/// </summary>
internal static class PlaylistCodecTests
{
    public static void Register(
        List<(string Name, Action Run)> tests)
    {
        tests.Add(("playlists/add-track-to-chosen-playlist",
                   AddTrackToChosenPlaylist));
        tests.Add(("playlists/modal-snapshot-identity",
                   ModalSnapshotIdentity));
        tests.Add(("playlists/last-clicked-track-authority",
                   LastClickedTrackAuthority));
        tests.Add(("playlists/save-authority-fallback",
                   SaveAuthorityFallback));
        tests.Add(("playlists/move-swaps-and-rejects",
                   MovePlaylist));
        tests.Add(("playlists/move-snapshot-authority",
                   MovePlaylistSnapshotAuthority));
        tests.Add(("playlists/move-chooser-bounded-complete",
                   MovePlaylistChooserIsBoundedAndExact));
        tests.Add(("playlists/move-chooser-stale-counts",
                   MovePlaylistChooserRejectsStaleAndChangedCounts));
        tests.Add(("playlists/wire-format-pinned", WireFormat));
        tests.Add(("playlists/rename-trims-and-rejects",
                   RenamePlaylist));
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
        tests.Add(("playlists/bounded-v1-round-trip",
                   BoundedPlaylistCanonicalRoundTrip));
        tests.Add(("playlists/bounded-v1-complete-limits",
                   BoundedPlaylistCompleteLimits));
        tests.Add(("playlists/bounded-v1-read-refusals",
                   BoundedPlaylistReadRefusals));
        tests.Add(("playlists/primary-recovery-authority",
                   PlaylistRecoveryAuthority));
        tests.Add(("playlists/primary-commit-ordered",
                   PlaylistCommitOrdered));
        tests.Add(("playlists/primary-commit-failure-recovery",
                   PlaylistCommitFailureAndRecovery));
        tests.Add(("playlists/primary-commit-reentry-stale",
                   PlaylistCommitReentryAndStaleIdentity));
        tests.Add(("playlists/primary-write-protocol-positive",
                   PlaylistPrimaryProtocolPositive));
        tests.Add(("playlists/primary-write-protocol-failure",
                   PlaylistPrimaryProtocolFailure));
        tests.Add(("playlists/primary-adapter-no-contact",
                   PlaylistPrimaryAdapterRejectsUnqualifiedPath));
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


    private static void ModalSnapshotIdentity()
    {
        var current = new List<Playlist>
        {
            new("First", new[] { "a.fls" }),
            new("Second", new[] { "b.fls" }),
        };
        var snapshot = new List<Playlist>(current);
        Check.True(PlaylistCodec.SamePlaylistSnapshot(current, snapshot),
                   "same references in copied list");
        var sameNameReplacement = new List<Playlist>(current);
        sameNameReplacement[0] = new Playlist("First", current[0].Paths);
        Check.True(!PlaylistCodec.SamePlaylistSnapshot(sameNameReplacement, snapshot),
                   "same-name replacement is stale");
        Check.True(!PlaylistCodec.SamePlaylistSnapshot(
                       new[] { current[1], current[0] }, snapshot),
                   "reordered snapshot is stale");
        Check.True(!PlaylistCodec.SamePlaylistSnapshot(
                       new[] { current[0] }, snapshot),
                   "removed playlist is stale");
        Check.True(!PlaylistCodec.SamePlaylistSnapshot(
                       new[] { current[0], current[1], current[0] }, snapshot),
                   "appended playlist is stale");
    }

    private static void AddTrackToChosenPlaylist()
    {
        var playlists = new List<Playlist>
        {
            new("First", new[] { "a.fls" }),
            new("Last", new[] { "b.fls" }),
        };
        // A non-last playlist can be chosen; the last one
        // and the input list stay untouched.
        var outcome = PlaylistCodec.AddTrackToPlaylist(
            playlists, 0, "c.fls");
        Check.True(outcome != null, "chosen add not null");
        Check.True(outcome!.Value.Added, "chosen add added");
        Check.Equal(2,
            outcome.Value.Playlists[0].Paths.Count,
            "chosen playlist count");
        Check.Equal("c.fls",
            outcome.Value.Playlists[0].Paths[1],
            "chosen playlist appended");
        Check.Equal(1,
            outcome.Value.Playlists[1].Paths.Count,
            "last playlist untouched");
        Check.Equal(1, playlists[0].Paths.Count,
                    "input not mutated");
        // Already in the chosen playlist: honest no-op.
        var duplicate = PlaylistCodec.AddTrackToPlaylist(
            outcome.Value.Playlists, 0, "c.fls");
        Check.True(duplicate != null, "duplicate not null");
        Check.True(!duplicate!.Value.Added,
                   "duplicate not added");
        Check.Equal(2,
            duplicate.Value.Playlists[0].Paths.Count,
            "duplicate count unchanged");
        // Membership in another playlist does not block.
        var elsewhere = PlaylistCodec.AddTrackToPlaylist(
            playlists, 1, "a.fls");
        Check.True(elsewhere!.Value.Added,
                   "membership elsewhere allowed");
        // No such playlist / no path: null, never a guess.
        Check.True(PlaylistCodec.AddTrackToPlaylist(
            playlists, -1, "c.fls") == null,
            "negative index null");
        Check.True(PlaylistCodec.AddTrackToPlaylist(
            playlists, 2, "c.fls") == null,
            "past-end index null");
        Check.True(PlaylistCodec.AddTrackToPlaylist(
            playlists, 0, "") == null, "empty path null");
        // New single-track playlist fills the smallest
        // unused number instead of colliding after deletions.
        var grown = PlaylistCodec.NewPlaylistWithTrack(
            new List<Playlist>
            {
                new("Playlist 2", new[] { "a.fls" }),
            },
            "c.fls");
        Check.Equal(2, grown.Count, "new playlist count");
        Check.Equal("Playlist 1", grown[1].Name,
                    "new playlist gap-filled name");
        Check.Equal("c.fls", grown[1].Paths[0],
                    "new playlist holds the track");
        var first = PlaylistCodec.NewPlaylistWithTrack(
            new List<Playlist>(), "c.fls");
        Check.Equal("Playlist 1", first[0].Name,
                    "first playlist name");
    }

    private static void RenamePlaylist()
    {
        var playlists = new List<Playlist>
        {
            new("Playlist 1", new[] { "a.fls", "b.fls" }),
            new("Road", new[] { "c.fls" }),
        };
        var renamed = PlaylistCodec.RenamePlaylist(
            playlists, 0, "  Evening  ");
        Check.True(renamed != null, "rename not null");
        Check.True(renamed!.Value.Renamed, "rename applied");
        Check.Equal("Evening",
            renamed.Value.Playlists[0].Name, "name trimmed");
        Check.Equal(2,
            renamed.Value.Playlists[0].Paths.Count,
            "paths preserved");
        Check.Equal("Road",
            renamed.Value.Playlists[1].Name, "other untouched");
        Check.Equal("Playlist 1", playlists[0].Name,
            "input not mutated");
        var duplicate = PlaylistCodec.RenamePlaylist(
            playlists, 0, "Road");
        Check.True(duplicate != null &&
            !duplicate.Value.Renamed, "duplicate is no-op");
        Check.Equal("Playlist 1",
            duplicate!.Value.Playlists[0].Name,
            "duplicate keeps name");
        var same = PlaylistCodec.RenamePlaylist(
            playlists, 1, " Road ");
        Check.True(same != null && !same.Value.Renamed,
            "same name is no-op");
        Check.True(PlaylistCodec.RenamePlaylist(
            playlists, -1, "X") == null, "negative index");
        Check.True(PlaylistCodec.RenamePlaylist(
            playlists, 2, "X") == null, "past-end index");
        Check.True(PlaylistCodec.RenamePlaylist(
            playlists, 0, "   ") == null, "blank name");
        Check.True(PlaylistCodec.RenamePlaylist(
            playlists, 0, null) == null, "null name");
    }

    private static void MovePlaylist()
    {
        var playlists = new List<Playlist>
        {
            new("A", new[] { "a.fls" }),
            new("B", new[] { "b.fls", "c.fls" }),
            new("C", new[] { "d.fls" }),
        };
        var down = PlaylistCodec.MovePlaylist(playlists, 0, 1);
        Check.True(down != null && down.Value.Moved,
            "move down applied");
        Check.Equal("B", down!.Value.Playlists[0].Name,
            "down order first");
        Check.Equal("A", down.Value.Playlists[1].Name,
            "down order second");
        Check.Equal(1, down.Value.Playlists[1].Paths.Count,
            "paths preserved");
        Check.Equal("A", playlists[0].Name,
            "input not mutated");
        var up = PlaylistCodec.MovePlaylist(playlists, 2, -1);
        Check.True(up != null && up.Value.Moved,
            "move up applied");
        Check.Equal("C", up!.Value.Playlists[1].Name,
            "up order");
        // Edge and zero moves are no-ops, never wrap/clamp.
        var edge = PlaylistCodec.MovePlaylist(playlists, 0, -1);
        Check.True(edge != null && !edge.Value.Moved,
            "first up is no-op");
        Check.Equal("A", edge!.Value.Playlists[0].Name,
            "edge keeps order");
        var last = PlaylistCodec.MovePlaylist(playlists, 2, 1);
        Check.True(last != null && !last.Value.Moved,
            "last down is no-op");
        var zero = PlaylistCodec.MovePlaylist(playlists, 1, 0);
        Check.True(zero != null && !zero.Value.Moved,
            "zero delta is no-op");
        Check.True(PlaylistCodec.MovePlaylist(
            playlists, -1, 1) == null, "negative index");
        Check.True(PlaylistCodec.MovePlaylist(
            playlists, 3, -1) == null, "past-end index");
        var hostile = PlaylistCodec.MovePlaylist(
            playlists, 1, int.MaxValue);
        Check.True(hostile != null && !hostile.Value.Moved,
            "overflowing delta fails closed");
    }


    private static void MovePlaylistSnapshotAuthority()
    {
        var samePaths = new[] { "a.fls" };
        var first = new Playlist("Same", samePaths);
        var second = new Playlist("Same", samePaths);
        var third = new Playlist("Other", new[] { "b.fls" });
        var current = new List<Playlist> { first, second, third };
        var snapshot = new List<Playlist>(current);
        Check.True(first == second && !ReferenceEquals(first, second),
            "equal value does not imply the same playlist reference");
        var moved = PlaylistCodec.MovePlaylistFromSnapshot(
            current, snapshot, 1, -1);
        Check.True(moved != null && moved.Value.Moved,
            "explicit second equal-name row moves");
        Check.True(ReferenceEquals(moved!.Value.Playlists[0], second) &&
            ReferenceEquals(moved.Value.Playlists[1], first) &&
            ReferenceEquals(moved.Value.Playlists[2], third),
            "exact selected reference moved, other identities retained");
        Check.True(ReferenceEquals(current[0], first) &&
            ReferenceEquals(current[1], second),
            "current and snapshot input order untouched");
        var replacement = new List<Playlist>
        {
            first, new Playlist(second.Name, second.Paths), third,
        };
        Check.True(replacement[1] == second &&
            !ReferenceEquals(replacement[1], second),
            "replacement value equality adversarial control");
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            replacement, snapshot, 1, -1) == null,
            "same-name equal-value replacement cannot be moved");
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            new List<Playlist> { second, first, third },
            snapshot, 1, -1) == null,
            "stale reordered snapshot refused");
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            new List<Playlist> { first, third },
            snapshot, 1, -1) == null,
            "stale removal refused");
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            new List<Playlist> { first, second, third, first },
            snapshot, 1, -1) == null,
            "stale addition refused");
        var repeated = new List<Playlist> { first, first, third };
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            repeated, new List<Playlist>(repeated), 0, 1) == null,
            "same object in two positions is ambiguous");
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            current, snapshot, -1, 1) == null,
            "negative chooser index refused");
        Check.True(PlaylistCodec.MovePlaylistFromSnapshot(
            current, snapshot, 3, 1) == null,
            "past-end chooser index refused");
        var edge = PlaylistCodec.MovePlaylistFromSnapshot(
            current, snapshot, 0, -1);
        Check.True(edge != null && !edge.Value.Moved,
            "valid first row up is no-op");
        var hostile = PlaylistCodec.MovePlaylistFromSnapshot(
            current, snapshot, 1, int.MinValue);
        Check.True(hostile != null && !hostile.Value.Moved,
            "extreme negative delta cannot overflow");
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

    private static void MovePlaylistChooserIsBoundedAndExact()
    {
        var samePaths = new[] { "a.fls" };
        var first = new Playlist("Same", samePaths);
        var second = new Playlist("Same", samePaths);
        var current = new List<Playlist> { first, second };
        var prepared = PlaylistCodec.PrepareMovePlaylistChooser(current);
        Check.True(prepared != null, "exact chooser admitted");
        var chooser = prepared!.Value;
        Check.Equal("1. Same (1 tracks)", chooser.Choices[0],
            "first complete label");
        Check.Equal("2. Same (1 tracks)", chooser.Choices[1],
            "second equal-valued row has its own label");
        Check.True(ReferenceEquals(chooser.Snapshot[0], first) &&
            ReferenceEquals(chooser.Snapshot[1], second),
            "exact row references, not equal-valued copies");
        var edge = PlaylistCodec.MovePlaylistFromChooser(
            current, chooser.Snapshot, chooser.PathCounts, 0, -1);
        Check.True(edge != null && !edge.Value.Moved &&
            ReferenceEquals(edge.Value.Playlists[0], first), "edge remains no-op");
        var moved = PlaylistCodec.MovePlaylistFromChooser(
            current, chooser.Snapshot, chooser.PathCounts, 1, -1);
        Check.True(moved != null && moved.Value.Moved &&
            ReferenceEquals(moved.Value.Playlists[0], second),
            "exact selected equal-valued row moved");
        Check.True(ReferenceEquals(current[0], first) &&
            ReferenceEquals(current[1], second), "original unchanged");

        var noRead = new MoveChooserRows(10_001, _ =>
            throw new InvalidOperationException("oversize must not be read"));
        Check.True(PlaylistCodec.PrepareMovePlaylistChooser(noRead) == null,
            "row cap before row reads");
        Check.True(PlaylistCodec.PrepareMovePlaylistChooser(new List<Playlist> { first }) == null,
            "one row has nothing to move");
        Check.True(PlaylistCodec.PrepareMovePlaylistChooser(new List<Playlist>
        {
            first, new(new string('x', 32_769), Array.Empty<string>()),
        }) == null, "name cap before label copy");

        const int cap = 4 * 1024 * 1024;
        var rows = new List<Playlist>();
        string bigName = new string('x', 32_768);
        int prefix = 0;
        for (int i = 1; i <= 127; i++)
        {
            rows.Add(new Playlist(bigName, Array.Empty<string>()));
            prefix += $"{i}. {bigName} (0 tracks)".Length;
        }
        int finalIndex = 128;
        int zero = 0;
        int tail = cap - prefix - $"{finalIndex}.  ({zero} tracks)".Length;
        Check.True(tail > 0 && tail <= 32_768, "exact bound fixture");
        rows.Add(new Playlist(new string('x', tail), Array.Empty<string>()));
        var exact = PlaylistCodec.PrepareMovePlaylistChooser(rows);
        Check.True(exact != null, "exact complete display extent");
        int extent = 0;
        foreach (string label in exact!.Value.Choices)
            extent += label.Length;
        Check.Equal(cap, extent, "all labels at exact bound");
        rows[127] = new Playlist(new string('x', tail + 1), Array.Empty<string>());
        Check.True(PlaylistCodec.PrepareMovePlaylistChooser(rows) == null,
            "one character over refuses whole chooser");
        Check.Equal(128, rows.Count, "no truncated input or mutation");
    }

    private static void MovePlaylistChooserRejectsStaleAndChangedCounts()
    {
        var first = new Playlist("Same", new List<string> { "a" });
        var second = new Playlist("Same", first.Paths);
        int reads = 0;
        var drifting = new MoveChooserRows(2, i => i == 0
            ? (++reads == 1 ? first : new Playlist(first.Name, first.Paths)) : second);
        Check.True(PlaylistCodec.PrepareMovePlaylistChooser(drifting) == null,
            "equal replacement during snapshot preparation refused");

        var mutablePaths = new List<string> { "a" };
        var row = new Playlist("Mutable", mutablePaths);
        var current = new List<Playlist> { row, second };
        var prepared = PlaylistCodec.PrepareMovePlaylistChooser(current)!.Value;
        mutablePaths.Add("b");
        Check.True(PlaylistCodec.MovePlaylistFromChooser(current,
            prepared.Snapshot, prepared.PathCounts, 0, 1) == null,
            "same row changed displayed track count while chooser open");
        Check.True(ReferenceEquals(current[0], row) &&
            ReferenceEquals(current[1], second), "stale move leaves order unchanged");

        var replacement = new List<Playlist> { row, new Playlist(second.Name, second.Paths) };
        var fresh = PlaylistCodec.PrepareMovePlaylistChooser(current)!.Value;
        Check.True(PlaylistCodec.MovePlaylistFromChooser(replacement,
            fresh.Snapshot, fresh.PathCounts, 1, -1) == null,
            "stale equal-value row replacement refused");
        Check.True(PlaylistCodec.MovePlaylistFromChooser(current,
            fresh.Snapshot, new[] { 2 }, 0, 1) == null,
            "incomplete displayed count authority refused");
    }

    private sealed class MoveChooserRows : IReadOnlyList<Playlist>
    {
        private readonly Func<int, Playlist> _read;
        public MoveChooserRows(int count, Func<int, Playlist> read)
        {
            Count = count;
            _read = read;
        }
        public int Count { get; }
        public Playlist this[int index] => _read(index);
        public IEnumerator<Playlist> GetEnumerator()
        {
            for (int i = 0; i < Count; i++)
                yield return this[i];
        }
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() =>
            GetEnumerator();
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

    private static void LastClickedTrackAuthority()
    {
        var samePaths = new[] { "neutral-a.fls" };
        var first = new Playlist("First", samePaths);
        var equalReplacement = new Playlist("First", samePaths);
        var second = new Playlist("Second", new[] { "neutral-b.fls" });
        var displayed = new List<Playlist> { first, second, equalReplacement };
        Check.True(first == equalReplacement &&
                   !ReferenceEquals(first, equalReplacement),
                   "fixture has equal values but distinct references");

        var intent = PlaylistCodec.CaptureTrackIntent(displayed, 0, 7);
        Check.True(intent != null, "exact clicked row admitted");
        // The view clears SelectedIndex after the click; resolution never
        // consumes that index again, only the captured clicked-row authority.
        Check.True(ReferenceEquals(first,
                   PlaylistCodec.ResolveTrackIntent(displayed, 7, intent)),
                   "click intent survives replay selection clear");
        Check.True(ReferenceEquals(equalReplacement,
                   PlaylistCodec.ResolveTrackIntent(displayed, 7,
                       PlaylistCodec.CaptureTrackIntent(displayed, 2, 7))),
                   "distinct equal row can itself be clicked");
        Check.True(PlaylistCodec.ResolveTrackIntent(displayed, 8, intent) == null,
                   "new library scan invalidates old click");
        Check.True(PlaylistCodec.ResolveTrackIntent(
                       new List<Playlist>(displayed), 7, intent) == null,
                   "view rebuild rejects old intent even with same rows");
        displayed[0] = equalReplacement;
        Check.True(PlaylistCodec.ResolveTrackIntent(displayed, 7, intent) == null,
                   "equal-value replacement cannot become clicked row");
        displayed[0] = second;
        displayed[1] = first;
        Check.True(PlaylistCodec.ResolveTrackIntent(displayed, 7, intent) == null,
                   "reordered clicked row no longer occupies its index");
        displayed[0] = first;
        Check.True(PlaylistCodec.ResolveTrackIntent(displayed, 7, intent) == null,
                   "duplicate exact reference refuses stale clicked authority");
        Check.True(PlaylistCodec.CaptureTrackIntent(displayed, 0, 7) == null,
                   "duplicate exact reference cannot be clicked for add");
        Check.True(PlaylistCodec.CaptureTrackIntent(displayed, -1, 7) == null &&
                   PlaylistCodec.CaptureTrackIntent(displayed, 3, 7) == null &&
                   PlaylistCodec.ResolveTrackIntent(displayed, 7, null) == null,
                   "no row, past end or no intent refuses");
    }

    private static void SaveAuthorityFallback()
    {
        string old = PlaylistCodec.Encode(new List<Playlist>
        {
            new("Old", new[] { "neutral-old.fls" }),
        });
        string updated = PlaylistCodec.Encode(new List<Playlist>
        {
            new("New", new[] { "neutral-new.fls" }),
        });
        string? primary = old;
        string? legacy = old;
        int primaryCalls = 0, legacyCalls = 0;

        Check.True(!PlaylistCodec.SaveWithPrimaryAuthority(
            () => { primaryCalls++; throw new InvalidOperationException(); },
            () => { legacyCalls++; legacy = updated; }),
            "legacy-only write does not confirm authoritative save");
        Check.Equal(1, primaryCalls, "primary attempted once");
        Check.Equal(1, legacyCalls, "fallback attempted once");
        Check.Equal("Old", PlaylistCodec.ResolveStored(primary, legacy)[0].Name,
                    "valid stale primary still wins after fallback");

        Check.True(PlaylistCodec.SaveWithPrimaryAuthority(
            () => { primaryCalls++; primary = updated; },
            () => { legacyCalls++; throw new InvalidOperationException(); }),
            "successful primary is authoritative");
        Check.Equal(2, primaryCalls, "new primary attempted");
        Check.Equal(1, legacyCalls, "no fallback after primary success");
        Check.Equal("New", PlaylistCodec.ResolveStored(primary, legacy)[0].Name,
                    "primary update restores new playlist");

        primary = null;
        Check.True(!PlaylistCodec.SaveWithPrimaryAuthority(
            () => throw new InvalidOperationException(),
            () => { legacy = updated; }),
            "missing primary fallback is still only best effort");
        Check.Equal("New", PlaylistCodec.ResolveStored(primary, legacy)[0].Name,
                    "fallback migration remains available");
        Check.True(!PlaylistCodec.SaveWithPrimaryAuthority(
            () => throw new InvalidOperationException(),
            () => throw new InvalidOperationException()),
            "both stores failed");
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

    private static PlaylistPrimaryRead ReadFixture(params Playlist[] rows)
    {
        var encoded = BoundedPlaylistSnapshot.Capture(rows);
        Check.True(encoded != null, "invented fixture capture");
        return PlaylistPrimaryRead.FromBytes(encoded!.Utf8Bytes());
    }

    private static void BoundedPlaylistCanonicalRoundTrip()
    {
        var rows = new[] {
            new Playlist("Mix:|Δ😀", new[] { "a:b", "a:b", "", "音" }),
            new Playlist("", Array.Empty<string>()),
        };
        var snapshot = BoundedPlaylistSnapshot.Capture(rows);
        Check.True(snapshot != null, "complete bounded capture");
        Check.Equal(PlaylistCodec.Encode(rows), snapshot!.Encoded, "exact prior generated v1 wire");
        Check.True(snapshot.Matches(rows), "exact references and values rejoin");
        byte[] raw = snapshot.Utf8Bytes();
        var decoded = BoundedPlaylistSnapshot.DecodeUtf8(raw);
        Check.True(decoded != null, "bounded strict utf8 read");
        Check.Equal(snapshot.Encoded, PlaylistCodec.Encode(decoded!), "complete repeated values and order");
        var bom = new byte[raw.Length + 3];
        bom[0] = 0xef; bom[1] = 0xbb; bom[2] = 0xbf;
        raw.CopyTo(bom, 3);
        Check.Equal(snapshot.Encoded, PlaylistCodec.Encode(BoundedPlaylistSnapshot.DecodeUtf8(bom)!),
            "legacy UTF8 BOM preserved on read");
        Check.True(BoundedPlaylistSnapshot.DecodeGeneratedUtf8(raw) != null &&
            BoundedPlaylistSnapshot.DecodeGeneratedUtf8(bom) == null,
            "write gate admits generated no-BOM only before any named path contact");
        Check.True(BoundedPlaylistSnapshot.Capture(new[] {
            new Playlist("bad", new[] { new string('\ud800', 1) }) }) == null,
            "unpaired surrogate refuses rather than replacing");
    }

    private sealed class NeverReadPlaylistRows : IReadOnlyList<Playlist>
    {
        internal int Contacts;
        public int Count => BoundedPlaylistSnapshot.MaxRows + 1;
        public Playlist this[int i] { get { Contacts++; throw new InvalidOperationException("oversize accessed"); } }
        public IEnumerator<Playlist> GetEnumerator() { Contacts++; throw new InvalidOperationException("oversize enumerated"); }
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
    }

    private sealed class AlternatingPlaylistPaths : IReadOnlyList<string>
    {
        private int _calls;
        public int Count => 1;
        public string this[int i] => (++_calls % 2 == 0) ? "bb" : "aa";
        public IEnumerator<string> GetEnumerator() { yield return this[0]; }
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
    }

    private static void BoundedPlaylistCompleteLimits()
    {
        string big = new string('a', BoundedPlaylistSnapshot.MaxFieldChars);
        var paths = new string[128];
        Array.Fill(paths, big);
        paths[^1] = new string('b', 31_989);
        var row = new Playlist("x", paths);
        var exact = BoundedPlaylistSnapshot.Capture(new[] { row });
        Check.True(exact != null, "exact complete wire admitted");
        Check.Equal(4_194_304, exact!.Encoded.Length, "exact independent UTF16 boundary");
        Check.True(BoundedPlaylistSnapshot.Decode(exact.Encoded) != null, "exact boundary read");
        paths[^1] += "b";
        Check.True(BoundedPlaylistSnapshot.Capture(new[] { row }) == null, "one char beyond full wire refuses");
        Check.True(BoundedPlaylistSnapshot.Decode(exact.Encoded + ":") == null, "over-limit read refused before values");
        var oversized = new NeverReadPlaylistRows();
        Check.True(BoundedPlaylistSnapshot.Capture(oversized) == null && oversized.Contacts == 0,
            "oversize rows preflight before any row contact");
        var tracks = new string[100_000];
        Array.Fill(tracks, "");
        var two = new[] { new Playlist("a", tracks), new Playlist("b", tracks) };
        Check.True(BoundedPlaylistSnapshot.Capture(two) != null, "exact total occurrence limit");
        Check.True(BoundedPlaylistSnapshot.Capture(new[] { two[0], two[1], new Playlist("c", new[] { "" }) }) == null,
            "complete library occurrence excess");
        Check.True(BoundedPlaylistSnapshot.Capture(new[] {
            new Playlist(new string('a', 32_769), Array.Empty<string>()) }) == null, "field cap");
        Check.True(BoundedPlaylistSnapshot.Capture(new[] {
            new Playlist("x", new AlternatingPlaylistPaths()) }) == null, "count-stable value drift refuses");
    }

    private static void BoundedPlaylistReadRefusals()
    {
        foreach (string bad in new[] { "", "01:0", "1:1", "1:0x", "5:10001",
            "1:1" + "1:x" + "6:100001", "1:1" + "1:x" + "1:1" + "5:ab",
            "1:1" + "1:" + new string('\ud800', 1) + "1:0" })
            Check.True(BoundedPlaylistSnapshot.Decode(bad) == null, "malformed canonical wire refuses");
        Check.True(BoundedPlaylistSnapshot.DecodeUtf8(new byte[] { 0xc3, 0x28 }) == null, "invalid UTF8");
        Check.True(BoundedPlaylistSnapshot.DecodeUtf8(new byte[] { 0xef, 0xbb, 0xbf }) == null, "BOM-only invalid");
        Check.True(PlaylistPrimaryRead.FromBytes(Array.Empty<byte>()).Kind == PlaylistPrimaryReadKind.Refused,
            "present empty file cannot mean missing");
    }

    private static void PlaylistRecoveryAuthority()
    {
        string legacy = PlaylistCodec.Encode(new[] { new Playlist("Legacy", new[] { "p" }) });
        var empty = ReadFixture();
        var primary = PlaylistPersistenceSession.Open(empty, true, legacy);
        Check.True(primary.Writable && primary.OpenKind == PlaylistOpenKind.Primary &&
            primary.InitialRows.Count == 0, "valid empty primary wins");
        foreach (var bad in new[] { PlaylistPrimaryRead.Refused(), PlaylistPrimaryRead.Unknown() })
        {
            var recovery = PlaylistPersistenceSession.Open(bad, true, legacy);
            Check.True(!recovery.Writable && recovery.OpenKind == PlaylistOpenKind.ReadOnlyPrimary &&
                recovery.InitialRows.Count == 1, "legacy is read-only recovery, primary untouched");
        }
        var migrate = PlaylistPersistenceSession.Open(PlaylistPrimaryRead.Absent(), true, legacy);
        Check.True(migrate.Writable && migrate.OpenKind == PlaylistOpenKind.LegacyMigration, "positive absence can migrate");
        Check.True(PlaylistPersistenceSession.Open(PlaylistPrimaryRead.Absent(), true, null).Writable,
            "positive primary/legacy absence can create");
        Check.True(!PlaylistPersistenceSession.Open(PlaylistPrimaryRead.Absent(), false, null).Writable,
            "unknown legacy cannot be overwritten");
        Check.True(!PlaylistPersistenceSession.Open(PlaylistPrimaryRead.Absent(), true, "").Writable,
            "malformed legacy retained read-only");
    }

    private static void PlaylistCommitOrdered()
    {
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        var store = PlaylistPersistenceSession.Open(initial, true, null);
        var live = new List<Playlist>(store.InitialRows);
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q", "q" }) };
        int writes = 0;
        var committed = store.Commit(live, candidate, 0, (prior, raw) =>
        {
            writes++;
            Check.True(prior == initial.Stamp && live.Count == 1, "old primary/live until exact save");
            Check.Equal(PlaylistCodec.Encode(candidate),
                PlaylistCodec.Encode(BoundedPlaylistSnapshot.DecodeUtf8(raw.Span)!), "exact complete candidate sent");
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
        });
        Check.True(committed.Kind == PlaylistCommitKind.Committed && committed.Rows?.Count == 2 &&
            live.Count == 1 && store.Generation == 1 && writes == 1, "only exact saved result returned, no in-place change");
        Check.True(ReferenceEquals(committed.Rows![0], live[0]), "row identity retained");
        Check.True(store.Commit(live, candidate, 0, (_, _) => throw new Exception("stale writer")).Kind ==
            PlaylistCommitKind.Stale, "old generation no writer");
        live = new List<Playlist>(committed.Rows!);
        Check.True(store.Commit(live, candidate, 1, (_, _) => throw new Exception("noop writer")).Kind ==
            PlaylistCommitKind.NoChange, "exact v1 no-op no writer");
    }

    private sealed class PostWriterThrowRows : IReadOnlyList<Playlist>
    {
        private readonly IReadOnlyList<Playlist> _rows;
        internal bool ThrowNow { get; set; }
        internal PostWriterThrowRows(IReadOnlyList<Playlist> rows) => _rows = rows;
        public int Count => _rows.Count;
        public Playlist this[int i] => ThrowNow ? throw new NotSupportedException("invented postwriter indexer") : _rows[i];
        public IEnumerator<Playlist> GetEnumerator() => _rows.GetEnumerator();
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
    }

    private static void PlaylistCommitFailureAndRecovery()
    {
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        var store = PlaylistPersistenceSession.Open(initial, true, null);
        var live = new List<Playlist>(store.InitialRows);
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
        var retained = store.Commit(live, candidate, 0,
            (prior, _) => new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Retained, prior));
        Check.True(retained.Kind == PlaylistCommitKind.Retained && store.Writable && store.Generation == 0 &&
            retained.Rows == null && live.Count == 1, "known retained primary leaves live and permits retry");
        var unknown = store.Commit(live, candidate, 0,
            (_, _) => new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, initial.Stamp));
        Check.True(unknown.Kind == PlaylistCommitKind.Unknown && !store.Writable && unknown.Rows == null,
            "wrong proof sticky no live apply");
        Check.True(store.Commit(live, candidate, 0, (_, _) => throw new Exception("unknown writer")).Kind ==
            PlaylistCommitKind.ReadOnly, "unknown no retry");
        var other = PlaylistPersistenceSession.Open(initial, true, null);
        var otherLive = new List<Playlist>(other.InitialRows);
        var otherCandidate = new List<Playlist>(otherLive) { candidate[1] };
        Check.True(other.Commit(otherLive, otherCandidate, 0, (_, _) => throw new IOException("invented")).Kind ==
            PlaylistCommitKind.Unknown && !other.Writable, "ordinary ambiguous failure sticky");
        var post = PlaylistPersistenceSession.Open(initial, true, null);
        var postLive = new PostWriterThrowRows(post.InitialRows);
        var postCandidate = new List<Playlist>(post.InitialRows) { candidate[1] };
        int attempted = 0;
        bool threw = false;
        try
        {
            _ = post.Commit(postLive, postCandidate, 0, (_, raw) =>
            {
                attempted++;
                postLive.ThrowNow = true;
                return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
            });
        }
        catch (NotSupportedException) { threw = true; }
        Check.True(threw && attempted == 1 && !post.Writable, "unexpected postwriter validation is sticky");
        postLive.ThrowNow = false;
        Check.True(post.Commit(postLive, postCandidate, 0, (_, _) =>
            throw new Exception("postwriter successor")).Kind == PlaylistCommitKind.ReadOnly,
            "no second writer after postwriter uncertainty");
        var readonlyStore = PlaylistPersistenceSession.Open(PlaylistPrimaryRead.Refused(), true,
            PlaylistCodec.Encode(live));
        Check.True(readonlyStore.Commit(readonlyStore.InitialRows, candidate, 0,
            (_, _) => throw new Exception("read-only writer")).Kind == PlaylistCommitKind.ReadOnly,
            "malformed primary cannot write legacy fallback");
    }

    private sealed class CaptureReentrantRows : IReadOnlyList<Playlist>
    {
        private readonly IReadOnlyList<Playlist> _rows;
        private Action? _first;
        internal CaptureReentrantRows(IReadOnlyList<Playlist> rows, Action first)
        {
            _rows = rows;
            _first = first;
        }
        public int Count => _rows.Count;
        public Playlist this[int i]
        {
            get
            {
                Action? action = _first;
                _first = null;
                action?.Invoke();
                return _rows[i];
            }
        }
        public IEnumerator<Playlist> GetEnumerator() => _rows.GetEnumerator();
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
    }

    private static void PlaylistCommitReentryAndStaleIdentity()
    {
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        var store = PlaylistPersistenceSession.Open(initial, true, null);
        var live = new List<Playlist>(store.InitialRows);
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
        var duringCapture = new CaptureReentrantRows(candidate, () =>
        {
            Check.True(store.Commit(live, candidate, 0, (_, _) => throw new Exception("capture reentry writer")).Kind ==
                PlaylistCommitKind.Busy, "single writer gate already held before candidate indexer");
        });
        var result = store.Commit(live, duringCapture, 0, (_, raw) =>
        {
            Check.True(store.Commit(live, candidate, 0, (_, _) => throw new Exception("reentry writer")).Kind ==
                PlaylistCommitKind.Busy, "one ordered writer");
            live[0] = new Playlist(live[0].Name, live[0].Paths); // equal-valued replacement, different identity
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
        });
        Check.True(result.Kind == PlaylistCommitKind.Unknown && !store.Writable && result.Rows == null,
            "stale live after callback cannot publish or overwrite");
    }

    private sealed class PlaylistWriteFixture
    {
        internal readonly PlaylistPrimaryRead Expected;
        internal readonly PlaylistPrimaryRead Wanted;
        internal PlaylistPrimaryRead Primary;
        internal PlaylistPrimaryRead Temp = PlaylistPrimaryRead.Absent();
        internal readonly List<string> Trace = new();
        internal bool BirthFault, WrongTemp, ChangePrimary, ReplaceFault, ReplaceBeforeFault, TempRemains;

        internal PlaylistWriteFixture(bool present)
        {
            Expected = present ? ReadFixture(new Playlist("Old", new[] { "p" })) : PlaylistPrimaryRead.Absent();
            Wanted = ReadFixture(new Playlist("New", new[] { "q" }));
            Primary = Expected;
        }

        internal PlaylistPrimaryWrite Apply()
        {
            return PlaylistPrimaryWriteProtocol.Apply(Expected.Stamp!, Wanted.Stamp!,
                () => { Trace.Add("P"); return Primary; },
                () =>
                {
                    Trace.Add("B");
                    if (BirthFault) throw new IOException("invented partial birth");
                    Temp = WrongTemp ? PlaylistPrimaryRead.Unknown() : Wanted;
                    if (ChangePrimary) Primary = ReadFixture(new Playlist("Other", new[] { "r" }));
                },
                () => { Trace.Add("T"); return Temp; },
                present =>
                {
                    Trace.Add(present ? "R1" : "R0");
                    if (ReplaceFault && !ReplaceBeforeFault) throw new IOException("invented replacement");
                    Primary = Wanted;
                    if (!TempRemains) Temp = PlaylistPrimaryRead.Absent();
                    if (ReplaceFault) throw new IOException("invented ambiguous successful replacement");
                },
                () => { Trace.Add("D"); Temp = PlaylistPrimaryRead.Absent(); });
        }
    }

    private static void PlaylistPrimaryProtocolPositive()
    {
        foreach (bool present in new[] { false, true })
        {
            var f = new PlaylistWriteFixture(present);
            var result = f.Apply();
            Check.True(result.Kind == PlaylistPrimaryWriteKind.Committed && result.Stamp == f.Wanted.Stamp,
                "known exact primary success only");
            Check.Equal(present ? "P,B,T,P,T,R1,P,T" : "P,B,T,P,T,R0,P,T",
                string.Join(",", f.Trace), "exact order, replace only known present or no-overwrite absent move");
        }
        var stale = new PlaylistWriteFixture(true);
        stale.Primary = stale.Wanted;
        Check.True(stale.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "stale initial primary refuses");
        Check.Equal("P", string.Join(",", stale.Trace), "stale primary no birth");
    }

    private static void PlaylistPrimaryProtocolFailure()
    {
        var birth = new PlaylistWriteFixture(true) { BirthFault = true };
        Check.True(birth.Apply().Kind == PlaylistPrimaryWriteKind.Retained, "known old primary after partial birth");
        Check.Equal("P,B,P", string.Join(",", birth.Trace), "no replace/delete after uncertain birth");
        var temp = new PlaylistWriteFixture(true) { WrongTemp = true };
        Check.True(temp.Apply().Kind == PlaylistPrimaryWriteKind.Retained, "unknown temp cannot replace");
        Check.Equal("P,B,T,P", string.Join(",", temp.Trace), "unknown temp no delete");
        var changed = new PlaylistWriteFixture(true) { ChangePrimary = true };
        Check.True(changed.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "changed primary no replace");
        Check.Equal("P,B,T,P,P,T,D", string.Join(",", changed.Trace), "only exact completed own temp cleanup");
        var replace = new PlaylistWriteFixture(true) { ReplaceFault = true };
        Check.True(replace.Apply().Kind == PlaylistPrimaryWriteKind.Retained, "known old bytes retained");
        Check.Equal("P,B,T,P,T,R1,P", string.Join(",", replace.Trace), "no temp delete after replacement attempt");
        var ambiguous = new PlaylistWriteFixture(true) { ReplaceFault = true, ReplaceBeforeFault = true };
        Check.True(ambiguous.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "ambiguous return even exact new bytes");
        Check.Equal("P,B,T,P,T,R1,P", string.Join(",", ambiguous.Trace), "ambiguous no retry or cleanup");
        var remaining = new PlaylistWriteFixture(true) { TempRemains = true };
        Check.True(remaining.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "post temp absence required");
    }

    private static void PlaylistPrimaryAdapterRejectsUnqualifiedPath()
    {
        // Relative role rejected by lexical/local platform gate before any named metadata or file body.
        Check.True(PlaylistPrimaryFile.Read("relative").Kind == PlaylistPrimaryReadKind.Unknown,
            "no relative primary");
        byte[] raw = BoundedPlaylistSnapshot.Capture(Array.Empty<Playlist>())!.Utf8Bytes();
        Check.True(PlaylistPrimaryFile.Write("relative", PlaylistPrimaryStamp.Absent, raw).Kind == PlaylistPrimaryWriteKind.Unknown,
            "no relative temporary birth");
    }

}
