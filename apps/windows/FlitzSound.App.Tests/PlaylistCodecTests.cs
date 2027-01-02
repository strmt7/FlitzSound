using System;
using System.Collections.Generic;
using System.IO;
using System.Threading;
using System.Threading.Tasks;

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
        tests.Add(("playlists/track-reorder-occurrences",
                   PlaylistTrackReorderOccurrences));
        tests.Add(("playlists/track-reorder-stale-identity",
                   PlaylistTrackReorderStaleIdentity));
        tests.Add(("playlists/track-reorder-complete-bounds",
                   PlaylistTrackReorderCompleteBounds));
        tests.Add(("playlists/track-reorder-owner-terminal",
                   PlaylistTrackReorderOwnerTerminal));
        tests.Add(("playlists/duplicate-copy-ordinal-and-wire",
                   PlaylistDuplicateOrdinalAndWire));
        tests.Add(("playlists/duplicate-stale-identity",
                   PlaylistDuplicateStaleIdentity));
        tests.Add(("playlists/duplicate-complete-wire-bounds",
                   PlaylistDuplicateCompleteBounds));
        tests.Add(("playlists/duplicate-owner-retained-terminal",
                   PlaylistDuplicateOwnerTerminal));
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
        tests.Add(("playlists/primary-recovery-marker-wire",
                   PlaylistRecoveryMarkerWire));
        tests.Add(("playlists/primary-recovery-restart",
                   PlaylistRecoveryAcrossRestart));
        tests.Add(("playlists/primary-retained-recovery-sticky",
                   PlaylistRetainedRecoveryIsSticky));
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
        tests.Add(("playlists/process-owner-worker-recreate",
                   PlaylistOwnerOrderedWorkerAndRecreate));
        tests.Add(("playlists/process-owner-retain-cancel",
                   PlaylistOwnerRetainedAndCancellation));
        tests.Add(("playlists/process-owner-postworker-drift",
                   PlaylistOwnerPostWorkerDriftAndFault));
        tests.Add(("playlists/bounded-library-candidate",
                   PlaylistBoundedLibraryCandidate));
        tests.Add(("playlists/open-reference-rejoin",
                   PlaylistOpenReferenceRejoin));
        tests.Add(("playlists/close-pending-owner-terminal",
                   PlaylistGracefulClosePendingAndTerminal));
        tests.Add(("playlists/close-retained-or-failed-terminal",
                   PlaylistGracefulCloseRetainedOrFailure));
        tests.Add(("playlists/process-owner-recovery-readonly-recreate",
                   PlaylistOwnerRecoveryReadOnlyAcrossRecreate));
        tests.Add(("playlists/process-owner-retained-recovery-terminal",
                   PlaylistOwnerRetainedRecoveryTerminal));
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

    private static void PlaylistTrackReorderOccurrences()
    {
        var row = new Playlist("Mix", new[] { @"C:\A\same", @"C:\B\same", @"C:\A\same", "" });
        var other = new Playlist("Mix", new[] { "other" });
        var rows = new[] { row, other };
        var menu = PlaylistTrackReorderChooser.Prepare(rows);
        Check.True(menu != null && menu.PlaylistChoices.Count == 2 &&
            menu.PlaylistChoices[0] == "1. Mix (4 tracks)" &&
            menu.PlaylistChoices[1] == "2. Mix (1 tracks)", "complete same-name ordinal roster");
        Check.True(menu!.Move(rows, 0, 1) == null &&
            menu.ChoosePlaylist(rows, 1) == null &&
            menu.ChoosePlaylist(rows, -1) == null, "must positively choose a movable row");
        var selected = menu.ChoosePlaylist(rows, 0)!;
        Check.True(selected.TrackChoices?.Count == 4 &&
            selected.TrackChoices[0] == @"1. C:\A\same" &&
            selected.TrackChoices[1] == @"2. C:\B\same" &&
            selected.TrackChoices[2] == @"3. C:\A\same" &&
            selected.TrackChoices[3] == "4. (no path)", "exact full paths and occurrence ordinals");
        Check.True(selected.ChoosePlaylist(rows, 0) == null, "second stage cannot be rebound");
        var up = selected.Move(rows, 2, -1)!;
        Check.True(up.Moved && ReferenceEquals(up.Old, row) &&
            ReferenceEquals(up.Rows[0], up.Replacement) && ReferenceEquals(up.Rows[1], other) &&
            up.Replacement.Name == row.Name && up.Replacement.Paths.Count == 4,
            "only one exact row replacement");
        Check.Equal(@"C:\A\same,C:\A\same,C:\B\same,", string.Join(",", up.Replacement.Paths), "move selected duplicate up");
        var down = selected.Move(rows, 0, 1)!;
        Check.Equal(@"C:\B\same,C:\A\same,C:\A\same,", string.Join(",", down.Replacement.Paths), "move selected duplicate down");
        Check.Equal(@"C:\A\same,C:\B\same,C:\A\same,", string.Join(",", row.Paths), "original untouched");
        foreach (var request in new[] { (0, -1), (3, 1), (2, 0), (1, int.MaxValue), (1, int.MinValue) })
            Check.True(selected.Move(rows, request.Item1, request.Item2) is { Moved: false }, "no wrap, clamp or overflow");
        Check.True(selected.Move(rows, 4, -1) == null, "invalid occurrence refused");

        var one = new[] { new Playlist("Solo", new[] { "a", "a", "b" }) };
        var solo = PlaylistTrackReorderChooser.Prepare(one)!.ChoosePlaylist(one, 0)!;
        Check.True(solo.Move(one, 0, 1) is { Moved: false }, "equal adjacent occurrence order is wire no-op");
        Check.True(solo.Move(one, 0, 2) is { Moved: true }, "nonadjacent equal values retain intervening order semantics");
    }

    private static void PlaylistTrackReorderStaleIdentity()
    {
        var paths = new List<string> { "a", "b", "a" };
        var otherPaths = new List<string> { "c" };
        var row = new Playlist("Same", paths);
        var other = new Playlist("Same", otherPaths);
        var rows = new List<Playlist> { row, other };
        var menu = PlaylistTrackReorderChooser.Prepare(rows)!;
        var selected = menu.ChoosePlaylist(rows, 0)!;
        rows[1] = new Playlist(other.Name, other.Paths);
        Check.True(menu.ChoosePlaylist(rows, 0) == null && selected.Move(rows, 1, -1) == null,
            "equal replacement elsewhere invalidates both menus");
        rows[1] = other;
        otherPaths[0] = "d";
        Check.True(menu.ChoosePlaylist(rows, 0) == null && selected.Move(rows, 1, -1) == null,
            "same count changed unselected path invalidates all authority");
        otherPaths[0] = "c";
        paths[1] = "z";
        Check.True(selected.Move(rows, 1, -1) == null, "same count changed selected path refused");
        paths[1] = "b";
        rows.Reverse();
        Check.True(selected.Move(rows, 1, -1) == null, "stale row order refused");
        rows.Reverse();
        var ambiguous = new[] { row, row };
        Check.True(PlaylistTrackReorderChooser.Prepare(ambiguous)!.ChoosePlaylist(ambiguous, 0) == null,
            "same selected reference appearing twice is ambiguous");
        Check.True(ReferenceEquals(rows[0], row) && paths[1] == "b", "no stale mutation");
    }

    private sealed class NeverReadTrackChooserPaths : IReadOnlyList<string>
    {
        internal int Contacts;
        public int Count => BoundedPlaylistSnapshot.MaxRowTracks + 1;
        public string this[int i] { get { Contacts++; throw new InvalidOperationException("oversize accessed"); } }
        public IEnumerator<string> GetEnumerator() { Contacts++; throw new InvalidOperationException("oversize enumerated"); }
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
    }

    private static void PlaylistTrackReorderCompleteBounds()
    {
        var overRows = new NeverReadPlaylistRows();
        Check.True(PlaylistTrackReorderChooser.Prepare(overRows) == null &&
            overRows.Contacts == 0, "row cap before row contact");
        var overTracks = new NeverReadTrackChooserPaths();
        Check.True(PlaylistTrackReorderChooser.Prepare(new[] { new Playlist("x", overTracks) }) == null &&
            overTracks.Contacts == 0, "occurrence cap before track contact");

        // All 10,000 occurrences remain in the original bounded v1 wire.
        // 38,894 ordinal digits + 20,000 prefix chars + 4,135,410 path chars.
        string normal = new string('p', 413), longer = new string('p', 414);
        var paths = new string[10_000];
        Array.Fill(paths, normal);
        for (int i = 0; i < 5_410; i++) paths[i] = longer;
        var rows = new[] { new Playlist("Bounded", paths) };
        var exact = PlaylistTrackReorderChooser.Prepare(rows)!.ChoosePlaylist(rows, 0);
        Check.True(exact != null && exact.TrackChoices?.Count == paths.Length, "complete exact track label boundary");
        long count = 0;
        foreach (string value in exact!.TrackChoices!) count += value.Length;
        Check.Equal((long)PlaylistTrackReorderChooser.MaxLabelChars, count, "exact accepted display extent");
        paths[^1] = longer;
        var newMenu = PlaylistTrackReorderChooser.Prepare(rows);
        Check.True(newMenu != null && newMenu.ChoosePlaylist(rows, 0) == null &&
            exact.Move(rows, 0, 1) == null && paths.Length == 10_000,
            "one extra label char refuses entire track menu and stale old choice");
    }

    private static void PlaylistTrackReorderOwnerTerminal()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture context");
        var initial = ReadFixture(new Playlist("A", new[] { "x", "y", "x" }));
        using var started = new ManualResetEventSlim();
        using var release = new ManualResetEventSlim();
        int calls = 0;
        var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (prior, raw) =>
        {
            int call = Interlocked.Increment(ref calls);
            var expected = ReadFixture(new Playlist("A", new[] { "x", "x", "y" }));
            if (PlaylistPrimaryStamp.FromBytes(raw.Span) != expected.Stamp) return PlaylistPrimaryWrite.Unknown();
            if (call == 1)
            {
                started.Set();
                if (!release.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
                return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Retained, prior);
            }
            return call == 2
                ? new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, expected.Stamp)
                : PlaylistPrimaryWrite.Unknown();
        });
        var live = owner.Rows;
        var choice = PlaylistTrackReorderChooser.Prepare(live)!.ChoosePlaylist(live, 0)!;
        var moved = choice.Move(live, 2, -1)!;
        Check.True(moved.Moved, "candidate ready without live mutation");
        var pending = owner.Submit(live, moved.Rows, 0);
        try
        {
            Check.True(started.Wait(TimeSpan.FromSeconds(5)) && owner.Busy &&
                ReferenceEquals(owner.Rows, live) && !pending.IsCompleted &&
                owner.Generation == 0 && live[0].Paths[1] == "y",
                "actual fake worker holds prior live snapshot until terminal");
            Check.True(owner.Submit(live, moved.Rows, 0).GetAwaiter().GetResult().Kind ==
                PlaylistCommitKind.Busy && calls == 1, "no competing writer");
        }
        finally { release.Set(); }
        var retained = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(retained.Kind == PlaylistCommitKind.Retained && owner.Generation == 0 &&
            ReferenceEquals(owner.Rows, live) && owner.Writable, "known retained result preserves all old occurrences");
        var committed = owner.Submit(live, moved.Rows, 0).WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(committed.Kind == PlaylistCommitKind.Committed && owner.Generation == 1 &&
            ReferenceEquals(owner.Rows, committed.Rows) && owner.Rows[0].Paths[0] == "x" &&
            owner.Rows[0].Paths[1] == "x" && owner.Rows[0].Paths[2] == "y" &&
            owner.Rows[0].Paths.Count == 3 && live[0].Paths[1] == "y", "only known commit publishes exact occurrence order");
        Check.True(choice.Move(owner.Rows, 2, -1) == null &&
            owner.Submit(live, moved.Rows, 0).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Stale &&
            calls == 2, "stale menu cannot submit successor after committed generation");
    }

    private static void PlaylistDuplicateOrdinalAndWire()
    {
        var paths = new List<string> { "known", "unresolved", "known", "" };
        var first = new Playlist("Same", paths);
        var second = new Playlist("Same", paths);
        var collision = new Playlist("Same (copy)", Array.Empty<string>());
        var lower = new Playlist("same (copy 2)", Array.Empty<string>());
        var blank = new Playlist(" ", Array.Empty<string>());
        var rows = new[] { first, second, collision, lower, blank };
        var menu = PlaylistDuplicateChooser.Prepare(rows)!;
        Check.True(menu.Choices.Count == rows.Length &&
            menu.Choices[0] == "1. Same (4 tracks)" && menu.Choices[1] == "2. Same (4 tracks)",
            "exact complete ordinal rows including equal names");
        var result = menu.Duplicate(rows, 1)!;
        Check.True(result.Rows.Count == 6 && ReferenceEquals(result.Original, second) &&
            ReferenceEquals(result.Rows[0], first) && ReferenceEquals(result.Rows[1], second) &&
            ReferenceEquals(result.Rows[2], result.Copy) && ReferenceEquals(result.Rows[3], collision) &&
            ReferenceEquals(result.Rows[4], lower) && ReferenceEquals(result.Rows[5], blank),
            "copy inserted immediately after exact chosen row");
        Check.Equal("Same (copy 2)", result.Copy.Name, "ordinal case-sensitive first unused suffix");
        Check.True(!ReferenceEquals(result.Copy.Paths, paths) && result.Copy.Paths.Count == 4 &&
            result.Copy.Paths[0] == "known" && result.Copy.Paths[1] == "unresolved" &&
            result.Copy.Paths[2] == "known" && result.Copy.Paths[3] == "",
            "independent copy preserves every occurrence and unresolved/empty path");
        string wire = BoundedPlaylistSnapshot.Capture(result.Rows)!.Encoded;
        var decoded = BoundedPlaylistSnapshot.Decode(wire)!;
        Check.Equal(wire, PlaylistCodec.Encode(decoded), "unchanged v1 wire round trip");
        var blankResult = menu.Duplicate(rows, 4)!;
        Check.Equal("Playlist (copy)", blankResult.Copy.Name, "blank name has historical readable base");
        Check.True(blankResult.Copy.Paths.Count == 0 && rows.Length == 5,
            "empty playlist copy and no original insertion");
        paths[1] = "changed";
        Check.Equal("unresolved", result.Copy.Paths[1], "the copied path collection is not aliased to the original");
    }

    private static void PlaylistDuplicateStaleIdentity()
    {
        var paths = new List<string> { "x", "y" };
        var otherPaths = new List<string> { "z" };
        var first = new Playlist("Same", paths);
        var second = new Playlist("Same", otherPaths);
        var rows = new List<Playlist> { first, second };
        var menu = PlaylistDuplicateChooser.Prepare(rows)!;
        Check.True(menu.Duplicate(rows, -1) == null && menu.Duplicate(rows, 2) == null,
            "no default or invalid explicit row choice");
        rows[1] = new Playlist(second.Name, second.Paths);
        Check.True(menu.Duplicate(rows, 0) == null, "equal replacement elsewhere invalidates chooser");
        rows[1] = second;
        otherPaths[0] = "other";
        Check.True(menu.Duplicate(rows, 0) == null, "unselected same-count value drift refused");
        otherPaths[0] = "z";
        paths[1] = "other";
        Check.True(menu.Duplicate(rows, 0) == null, "selected same-count value drift refused");
        paths[1] = "y";
        rows.Reverse();
        Check.True(menu.Duplicate(rows, 0) == null, "row reorder refused");
        rows.Reverse();
        var ambiguous = new[] { first, first };
        Check.True(PlaylistDuplicateChooser.Prepare(ambiguous)!.Duplicate(ambiguous, 0) == null,
            "same exact row object twice is ambiguous");
        Check.True(rows.Count == 2 && ReferenceEquals(rows[0], first) && paths[1] == "y",
            "no stale candidate mutation");
    }

    private static void PlaylistDuplicateCompleteBounds()
    {
        var impossible = new NeverReadPlaylistRows();
        Check.True(PlaylistDuplicateChooser.Prepare(impossible) == null && impossible.Contacts == 0,
            "row cap before original row contact");
        var fullRows = new Playlist[BoundedPlaylistSnapshot.MaxRows];
        for (int i = 0; i < fullRows.Length; i++)
            fullRows[i] = new Playlist("P", Array.Empty<string>());
        Check.True(PlaylistDuplicateChooser.Prepare(fullRows)!.Duplicate(fullRows, 0) == null,
            "new row would exceed full current roster cap");
        var hugeName = new[] { new Playlist(new string('n', BoundedPlaylistSnapshot.MaxFieldChars),
            Array.Empty<string>()) };
        Check.True(PlaylistDuplicateChooser.Prepare(hugeName)!.Duplicate(hugeName, 0) == null,
            "copy name suffix would exceed complete field cap");
        var hugePaths = new string[BoundedPlaylistSnapshot.MaxRowTracks];
        Array.Fill(hugePaths, string.Empty);
        var fullTracks = new[] { new Playlist("A", hugePaths), new Playlist("B", hugePaths) };
        Check.True(PlaylistDuplicateChooser.Prepare(fullTracks)!.Duplicate(fullTracks, 0) == null,
            "all occurrences count against total, even repeated paths and shared original path list");

        var filler = new string[128];
        Array.Fill(filler, new string('p', BoundedPlaylistSnapshot.MaxFieldChars));
        filler[^1] = new string('p', 31_964);
        var rows = new[] { new Playlist("A", new[] { "x" }), new Playlist("F", filler) };
        var first = BoundedPlaylistSnapshot.Capture(rows)!;
        // The extra "A (copy)" and its one occurrence cost exactly 16 v1 chars;
        // the one-digit row count increases without changing its field extent.
        Check.Equal(BoundedPlaylistSnapshot.MaxWireChars - 16, first.Encoded.Length,
            "exact original wire extent");
        var ready = PlaylistDuplicateChooser.Prepare(rows)!.Duplicate(rows, 0)!;
        Check.Equal(BoundedPlaylistSnapshot.MaxWireChars,
            BoundedPlaylistSnapshot.Capture(ready.Rows)!.Encoded.Length, "exact full candidate admitted");
        filler[^1] += "p";
        var over = PlaylistDuplicateChooser.Prepare(rows);
        Check.True(over != null && over.Duplicate(rows, 0) == null &&
            rows.Length == 2 && rows[0].Paths.Count == 1, "one excess wire char refuses complete copy");
    }

    private static void PlaylistDuplicateOwnerTerminal()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture context");
        var initial = ReadFixture(new Playlist("A", new[] { "x", "x", "unresolved" }));
        var intended = ReadFixture(new Playlist("A", new[] { "x", "x", "unresolved" }),
            new Playlist("A (copy)", new[] { "x", "x", "unresolved" }));
        using var started = new ManualResetEventSlim();
        using var release = new ManualResetEventSlim();
        int calls = 0;
        var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (prior, raw) =>
        {
            int call = Interlocked.Increment(ref calls);
            if (PlaylistPrimaryStamp.FromBytes(raw.Span) != intended.Stamp)
                return PlaylistPrimaryWrite.Unknown();
            if (call == 1)
            {
                started.Set();
                if (!release.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
                return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Retained, prior);
            }
            return call == 2
                ? new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, intended.Stamp)
                : PlaylistPrimaryWrite.Unknown();
        });
        var live = owner.Rows;
        var menu = PlaylistDuplicateChooser.Prepare(live)!;
        Check.True(menu.Duplicate(live, -1) == null && calls == 0 && !owner.Busy,
            "no explicit choice produces no candidate or writer");
        var candidate = menu.Duplicate(live, 0)!;
        var pending = owner.Submit(live, candidate.Rows, 0);
        try
        {
            Check.True(started.Wait(TimeSpan.FromSeconds(5)) && owner.Busy &&
                !pending.IsCompleted && owner.Generation == 0 && owner.Rows.Count == 1 &&
                ReferenceEquals(owner.Rows, live), "no live insertion while fake worker pending");
            Check.True(owner.Submit(live, candidate.Rows, 0).GetAwaiter().GetResult().Kind ==
                PlaylistCommitKind.Busy && calls == 1, "no competing write");
        }
        finally { release.Set(); }
        var retained = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(retained.Kind == PlaylistCommitKind.Retained && owner.Writable &&
            owner.Generation == 0 && ReferenceEquals(owner.Rows, live) && live.Count == 1,
            "known retained old store does not publish copy");
        var committed = owner.Submit(live, candidate.Rows, 0).WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(committed.Kind == PlaylistCommitKind.Committed && owner.Generation == 1 &&
            ReferenceEquals(owner.Rows, committed.Rows) && owner.Rows.Count == 2 &&
            ReferenceEquals(owner.Rows[0], live[0]) && owner.Rows[1].Name == "A (copy)" &&
            owner.Rows[1].Paths[1] == "x" && owner.Rows[1].Paths[2] == "unresolved",
            "only exact terminal commit publishes complete duplicate");
        Check.True(menu.Duplicate(owner.Rows, 0) == null &&
            owner.Submit(live, candidate.Rows, 0).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Stale &&
            calls == 2, "stale original menu cannot publish a successor generation");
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
        var primary = OpenCleanForFixture(empty, true, legacy);
        Check.True(primary.Writable && primary.OpenKind == PlaylistOpenKind.Primary &&
            primary.InitialRows.Count == 0, "valid empty primary wins");
        foreach (var bad in new[] { PlaylistPrimaryRead.Refused(), PlaylistPrimaryRead.Unknown() })
        {
            var recovery = OpenCleanForFixture(bad, true, legacy);
            Check.True(!recovery.Writable && recovery.OpenKind == PlaylistOpenKind.ReadOnlyPrimary &&
                recovery.InitialRows.Count == 1, "legacy is read-only recovery, primary untouched");
        }
        var migrate = OpenCleanForFixture(PlaylistPrimaryRead.Absent(), true, legacy);
        Check.True(migrate.Writable && migrate.OpenKind == PlaylistOpenKind.LegacyMigration, "positive absence can migrate");
        Check.True(OpenCleanForFixture(PlaylistPrimaryRead.Absent(), true, null).Writable,
            "positive primary/legacy absence can create");
        Check.True(!OpenCleanForFixture(PlaylistPrimaryRead.Absent(), false, null).Writable,
            "unknown legacy cannot be overwritten");
        Check.True(!OpenCleanForFixture(PlaylistPrimaryRead.Absent(), true, "").Writable,
            "malformed legacy retained read-only");
    }

    private static void PlaylistCommitOrdered()
    {
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        var store = OpenCleanForFixture(initial, true, null);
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
        var store = OpenCleanForFixture(initial, true, null);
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
        var other = OpenCleanForFixture(initial, true, null);
        var otherLive = new List<Playlist>(other.InitialRows);
        var otherCandidate = new List<Playlist>(otherLive) { candidate[1] };
        Check.True(other.Commit(otherLive, otherCandidate, 0, (_, _) => throw new IOException("invented")).Kind ==
            PlaylistCommitKind.Unknown && !other.Writable, "ordinary ambiguous failure sticky");
        var post = OpenCleanForFixture(initial, true, null);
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
        var readonlyStore = OpenCleanForFixture(PlaylistPrimaryRead.Refused(), true,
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
        var store = OpenCleanForFixture(initial, true, null);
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

    private const string RecoveryTemp = ".PlaylistsV1.0123456789abcdef0123456789abcdef.tmp";

    private static PlaylistPersistenceSession OpenCleanForFixture(PlaylistPrimaryRead primary,
        bool legacyReadKnown, string? legacy) =>
        PlaylistPersistenceSession.Open(new PlaylistStartupRead(primary, PlaylistRecoveryRead.Absent(), true),
            legacyReadKnown, legacy);

    private static void PlaylistRecoveryMarkerWire()
    {
        byte[] canonical = BoundedPlaylistSnapshot.Capture(new[] { new Playlist("Old", new[] { "p" }) })!.Utf8Bytes();
        byte[] legacyRaw = new byte[canonical.Length + 3];
        legacyRaw[0] = 0xef; legacyRaw[1] = 0xbb; legacyRaw[2] = 0xbf;
        canonical.CopyTo(legacyRaw, 3);
        byte[] exact = (byte[])legacyRaw.Clone();
        var prior = PlaylistPrimaryRead.FromBytes(legacyRaw);
        legacyRaw[0] = 0; // the admitted raw prior is privately owned
        Check.True(prior.CopyExactRaw()!.AsSpan().SequenceEqual(exact), "exact legacy BOM raw bytes own copy");
        var wire = PlaylistRecoveryRead.Create(prior, RecoveryTemp)!;
        var marker = PlaylistRecoveryRead.FromBytes(wire);
        Check.True(marker.Kind == PlaylistRecoveryKind.Valid && marker.Prior is PlaylistPrimaryRead markerPrior &&
            markerPrior.Stamp == prior.Stamp && marker.CandidateName == RecoveryTemp &&
            markerPrior.CopyExactRaw()!.AsSpan().SequenceEqual(exact),
            "marker preserves exact prior raw bytes and candidate role");
        var empty = PlaylistRecoveryRead.Create(PlaylistPrimaryRead.Absent(), RecoveryTemp)!;
        var absent = PlaylistRecoveryRead.FromBytes(empty);
        Check.True(absent.Kind == PlaylistRecoveryKind.Valid && absent.Prior is PlaylistPrimaryRead absentPrior &&
            absentPrior.Kind == PlaylistPrimaryReadKind.Absent &&
            absentPrior.Stamp == PlaylistPrimaryStamp.Absent, "explicit prior-absence marker is not an empty playlist");
        Check.True(!marker.SameMarker(absent), "different exact recovery evidence");
        byte[] mutable = (byte[])wire.Clone();
        var stable = PlaylistRecoveryRead.FromBytes(mutable);
        mutable[^1] ^= 0x80;
        Check.True(stable.SameMarker(marker) && stable.Prior is PlaylistPrimaryRead stablePrior &&
            stablePrior.CopyExactRaw()!.AsSpan().SequenceEqual(exact) &&
            PlaylistRecoveryRead.FromBytes(mutable).Kind == PlaylistRecoveryKind.Refused,
            "marker admission privately preserves one exact prior/hash snapshot");
        Check.True(PlaylistRecoveryRead.Create(prior, "../outside.tmp") is null &&
            PlaylistRecoveryRead.Create(PlaylistPrimaryRead.Unknown(), RecoveryTemp) is null,
            "refuse ambiguous prior and arbitrary candidate path");
        foreach (int i in new[] { 0, 8, 40, 41, 45, wire.Length - 1 })
        {
            var changed = (byte[])wire.Clone();
            changed[i] ^= 0x80;
            Check.True(PlaylistRecoveryRead.FromBytes(changed).Kind == PlaylistRecoveryKind.Refused,
                "changed magic, token, presence, extent, digest or prior bytes refused");
        }
        Check.True(PlaylistRecoveryRead.FromBytes(wire.AsSpan(0, wire.Length - 1)).Kind == PlaylistRecoveryKind.Refused &&
            PlaylistRecoveryRead.FromBytes(new byte[PlaylistRecoveryRead.MaxBytes + 1]).Kind == PlaylistRecoveryKind.Refused &&
            PlaylistRecoveryRead.FromBytes(Array.Empty<byte>()).Kind == PlaylistRecoveryKind.Refused,
            "partial, oversized and empty marker refused");
        var falseAbsence = (byte[])empty.Clone();
        falseAbsence[45] = 1;
        Check.True(PlaylistRecoveryRead.FromBytes(falseAbsence).Kind == PlaylistRecoveryKind.Refused,
            "absence marker cannot carry data digest");
        foreach (string name in new[] { "PlaylistsV1.txt.tmp", "PLAYLISTSV1.TXT.TMP", RecoveryTemp,
            ".playlistsv1.unrecognized.tmp" })
            Check.True(PlaylistPrimaryFile.IsUnresolvedTempName(name), "old and new uncertain temp names preserved");
        foreach (string name in new[] { "QueueV1.txt.tmp", "PlaylistsV1.txt", "notes.tmp", ".PlaylistsV1.recovery" })
            Check.True(!PlaylistPrimaryFile.IsUnresolvedTempName(name), "unrelated name not a playlist candidate");
        Check.True(PlaylistPrimaryFile.TempNamespaceAdmission(new[] { "QueueV1.txt.tmp", RecoveryTemp }, RecoveryTemp),
            "exact one current candidate admitted alongside unrelated names");
        foreach (var names in new[] { Array.Empty<string>(), new[] { RecoveryTemp, RecoveryTemp },
            new[] { RecoveryTemp.ToUpperInvariant() }, new[] { RecoveryTemp, ".PlaylistsV1.foreign.tmp" },
            new[] { RecoveryTemp, "PlaylistsV1.txt.tmp" }, new[] { RecoveryTemp, "bad/name" } })
            Check.True(!PlaylistPrimaryFile.TempNamespaceAdmission(names, RecoveryTemp),
                "missing, duplicate, alias, foreign, legacy or non-leaf candidate namespace refuses");
        Check.True(PlaylistPrimaryFile.TempNamespaceAdmission(new[] { "QueueV1.txt.tmp" }, null) &&
            !PlaylistPrimaryFile.TempNamespaceAdmission(new[] { RecoveryTemp }, null),
            "before/after commit require no unresolved candidate name");
        int seen = 0;
        IEnumerable<string> Excess()
        {
            for (int i = 0; i < 4098; i++) { seen++; yield return "unrelated" + i; }
        }
        IEnumerable<string> UnknownNames()
        {
            yield return RecoveryTemp;
            throw new IOException("invented enumeration uncertainty");
        }
        Check.True(!PlaylistPrimaryFile.TempNamespaceAdmission(Excess(), null) && seen == 4097 &&
            !PlaylistPrimaryFile.TempNamespaceAdmission(UnknownNames(), RecoveryTemp),
            "bounded cap-plus-one and incomplete enumeration refuse");
    }

    private static void PlaylistRecoveryAcrossRestart()
    {
        var old = ReadFixture(new Playlist("Old", new[] { "p" }));
        var current = ReadFixture(new Playlist("New", new[] { "q" }));
        string legacy = PlaylistCodec.Encode(new[] { new Playlist("Stale legacy", new[] { "r" }) });
        var marker = PlaylistRecoveryRead.FromBytes(PlaylistRecoveryRead.Create(old, RecoveryTemp)!);
        var absentMarker = PlaylistRecoveryRead.FromBytes(PlaylistRecoveryRead.Create(PlaylistPrimaryRead.Absent(), RecoveryTemp)!);
        var missing = PlaylistPrimaryRead.Absent();
        var lost = PlaylistPersistenceSession.Open(new(missing, marker, false), true, legacy);
        Check.True(!lost.Writable && lost.OpenKind == PlaylistOpenKind.ReadOnlyRecovery &&
            lost.InitialRows.Count == 1 && lost.InitialRows[0].Name == "Old", "missing primary shows exact prior recovery, not stale legacy");
        var present = PlaylistPersistenceSession.Open(new(current, marker, true), true, legacy);
        Check.True(!present.Writable && present.OpenKind == PlaylistOpenKind.ReadOnlyRecovery &&
            present.InitialRows[0].Name == "New", "valid current primary displayed read-only without automatic restore");
        foreach (var recovery in new[] { absentMarker, PlaylistRecoveryRead.Refused(), PlaylistRecoveryRead.Unknown() })
        {
            var blocked = PlaylistPersistenceSession.Open(new(missing, recovery, true), true, legacy);
            Check.True(!blocked.Writable && blocked.OpenKind == PlaylistOpenKind.ReadOnlyRecovery &&
                blocked.InitialRows[0].Name == "Stale legacy", "legacy is recovery display only under unresolved marker");
        }
        var orphan = PlaylistPersistenceSession.Open(new(missing, PlaylistRecoveryRead.Absent(), false), true, legacy);
        Check.True(!orphan.Writable && orphan.OpenKind == PlaylistOpenKind.ReadOnlyRecovery,
            "unknown/unresolved temp blocks positive absence migration");
        var clean = PlaylistPersistenceSession.Open(new(missing, PlaylistRecoveryRead.Absent(), true), true, legacy);
        Check.True(clean.Writable && clean.OpenKind == PlaylistOpenKind.LegacyMigration,
            "positive marker and temp absence permits original legacy migration");
        int writes = 0;
        var refused = lost.Commit(lost.InitialRows, current.Rows!, 0, (_, _) =>
        {
            writes++;
            return PlaylistPrimaryWrite.Unknown();
        });
        Check.True(refused.Kind == PlaylistCommitKind.ReadOnly && writes == 0, "restart recovery cannot write or auto restore");
    }

    private static void PlaylistRetainedRecoveryIsSticky()
    {
        var old = ReadFixture(new Playlist("Old", new[] { "p" }));
        var store = OpenCleanForFixture(old, true, null);
        var live = store.InitialRows;
        var candidate = new List<Playlist>(live) { new Playlist("New", new[] { "q" }) };
        int writes = 0;
        var first = store.Commit(live, candidate, 0, (prior, _) =>
        {
            writes++;
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.RetainedRecovery, prior);
        });
        Check.True(first.Kind == PlaylistCommitKind.RetainedRecovery && first.Rows is null &&
            !store.Writable && store.Generation == 0 && live.Count == 1, "old exact bytes retained but unresolved recovery blocks writes");
        var second = store.Commit(live, candidate, 0, (_, _) =>
        {
            writes++;
            return PlaylistPrimaryWrite.Unknown();
        });
        Check.True(second.Kind == PlaylistCommitKind.ReadOnly && writes == 1, "no successor after recovery-required retention");
    }

    private enum ReplaceFailure { None, Prior, Missing, Other, Unknown, Desired }

    private sealed class PlaylistWriteFixture
    {
        internal readonly PlaylistPrimaryRead Expected;
        internal readonly PlaylistPrimaryRead Wanted;
        internal PlaylistPrimaryRead Primary;
        internal PlaylistPrimaryRead Temp = PlaylistPrimaryRead.Absent();
        internal PlaylistRecoveryRead Recovery = PlaylistRecoveryRead.Absent();
        internal readonly List<string> Trace = new();
        internal bool MarkerBirthFault, MalformedMarker, BirthFault, WrongTemp, ChangePrimary,
            MarkerChangedBeforeReplace, TempRemains, MarkerChangedAfterReplace, DeleteFault,
            DeleteReturnsMarkerRemains, PostDeletePrimaryChanged, OrphanTemp,
            OrphanAfterCandidate, NamespaceUnknownAfterCandidate;
        internal ReplaceFailure Fault;
        private static PlaylistPrimaryRead Other() => ReadFixture(new Playlist("Other", new[] { "r" }));

        internal PlaylistWriteFixture(bool present)
        {
            Expected = present ? ReadFixture(new Playlist("Old", new[] { "p" })) : PlaylistPrimaryRead.Absent();
            Wanted = ReadFixture(new Playlist("New", new[] { "q" }));
            Primary = Expected;
        }

        internal PlaylistPrimaryWrite Apply()
        {
            return PlaylistPrimaryWriteProtocol.Apply(Expected.Stamp!, Wanted.Stamp!, RecoveryTemp,
                () => { Trace.Add("P"); return Primary; },
                () => { Trace.Add("M"); return Recovery; },
                () => { Trace.Add("C"); return !OrphanTemp && Temp.Kind == PlaylistPrimaryReadKind.Absent; },
                () =>
                {
                    Trace.Add("A");
                    if (NamespaceUnknownAfterCandidate) throw new IOException("invented candidate namespace uncertainty");
                    return !OrphanAfterCandidate && Temp.Kind == PlaylistPrimaryReadKind.Valid;
                },
                marker =>
                {
                    Trace.Add("M+");
                    if (MarkerBirthFault)
                    {
                        Recovery = PlaylistRecoveryRead.Unknown();
                        throw new IOException("invented partial recovery birth");
                    }
                    Recovery = MalformedMarker ? PlaylistRecoveryRead.Refused() : PlaylistRecoveryRead.FromBytes(marker);
                    if (!MalformedMarker)
                        Check.True(Recovery.Prior?.Stamp == Expected.Stamp && Recovery.CandidateName == RecoveryTemp,
                            "marker exact old raw or positive absence before candidate birth");
                },
                () =>
                {
                    Trace.Add("B");
                    if (BirthFault)
                    {
                        Temp = PlaylistPrimaryRead.Unknown();
                        throw new IOException("invented partial candidate birth");
                    }
                    Temp = WrongTemp ? PlaylistPrimaryRead.Unknown() : Wanted;
                    if (ChangePrimary) Primary = Other();
                    if (MarkerChangedBeforeReplace) Recovery = PlaylistRecoveryRead.Unknown();
                },
                () => { Trace.Add("T"); return Temp; },
                present =>
                {
                    Trace.Add(present ? "R1" : "R0");
                    if (Fault != ReplaceFailure.None)
                    {
                        Primary = Fault switch
                        {
                            ReplaceFailure.Prior => Expected,
                            ReplaceFailure.Missing => PlaylistPrimaryRead.Absent(),
                            ReplaceFailure.Other => Other(),
                            ReplaceFailure.Unknown => PlaylistPrimaryRead.Unknown(),
                            ReplaceFailure.Desired => Wanted,
                            _ => throw new InvalidOperationException(),
                        };
                        Temp = PlaylistPrimaryRead.Unknown();
                        throw new IOException("invented ambiguous replacement return");
                    }
                    Primary = Wanted;
                    if (!TempRemains) Temp = PlaylistPrimaryRead.Absent();
                    if (MarkerChangedAfterReplace) Recovery = PlaylistRecoveryRead.Unknown();
                },
                stamp =>
                {
                    Trace.Add("D");
                    Check.True(Recovery.Marker == stamp && Primary.Stamp == Wanted.Stamp &&
                        Temp.Kind == PlaylistPrimaryReadKind.Absent, "only exact known commit cleanup");
                    if (DeleteFault)
                    {
                        Recovery = PlaylistRecoveryRead.Unknown();
                        throw new IOException("invented ambiguous recovery cleanup");
                    }
                    if (!DeleteReturnsMarkerRemains) Recovery = PlaylistRecoveryRead.Absent();
                    if (PostDeletePrimaryChanged) Primary = Other();
                });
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
            string replace = present ? "R1" : "R0";
            Check.Equal("P,M,C,T,M+,M,P,C,T,B,T,P,M,A,T," + replace + ",P,T,M,C,D,M,P,T,C",
                string.Join(",", f.Trace), "exact recovery-first ordered write and known marker retirement");
        }
        var stale = new PlaylistWriteFixture(true);
        stale.Primary = stale.Wanted;
        Check.True(stale.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "stale initial primary refuses");
        Check.Equal("P", string.Join(",", stale.Trace), "stale primary no birth");
        var existing = new PlaylistWriteFixture(true) { Recovery = PlaylistRecoveryRead.Refused() };
        Check.True(existing.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "existing malformed marker refuses before birth");
        Check.Equal("P,M", string.Join(",", existing.Trace), "marker cannot be overwritten");
        var orphan = new PlaylistWriteFixture(true) { OrphanTemp = true };
        Check.True(orphan.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "unresolved temp refuses before marker");
        Check.Equal("P,M,C", string.Join(",", orphan.Trace), "orphan no body, marker or replacement");
    }

    private static void PlaylistPrimaryProtocolFailure()
    {
        const string pre = "P,M,C,T,M+,M,P,C,T,";
        var partialMarker = new PlaylistWriteFixture(true) { MarkerBirthFault = true };
        Check.True(partialMarker.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery &&
            partialMarker.Recovery.Kind == PlaylistRecoveryKind.Unknown, "known old bytes, interrupted marker stays unresolved");
        Check.Equal("P,M,C,T,M+,P", string.Join(",", partialMarker.Trace), "no candidate or cleanup after partial marker");
        var malformed = new PlaylistWriteFixture(true) { MalformedMarker = true };
        Check.True(malformed.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery, "malformed marker never permits birth");
        Check.Equal("P,M,C,T,M+,M,P", string.Join(",", malformed.Trace), "no candidate or cleanup after marker refusal");
        var birth = new PlaylistWriteFixture(true) { BirthFault = true };
        Check.True(birth.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery, "known old primary after partial candidate birth");
        Check.Equal(pre + "B,P", string.Join(",", birth.Trace), "no replace/delete after uncertain birth");
        var temp = new PlaylistWriteFixture(true) { WrongTemp = true };
        Check.True(temp.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery, "unknown temp cannot replace");
        Check.Equal(pre + "B,T,P", string.Join(",", temp.Trace), "unknown temp no delete");
        var changed = new PlaylistWriteFixture(true) { ChangePrimary = true };
        Check.True(changed.Apply().Kind == PlaylistPrimaryWriteKind.Unknown, "changed primary no replace");
        Check.Equal(pre + "B,T,P,P", string.Join(",", changed.Trace), "changed primary preserves both marker and temp");
        var markerDrift = new PlaylistWriteFixture(true) { MarkerChangedBeforeReplace = true };
        Check.True(markerDrift.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery, "marker not rejoined");
        Check.Equal(pre + "B,T,P,M,P", string.Join(",", markerDrift.Trace), "marker drift no replacement");
        foreach (var namespaceFault in new[] {
            new PlaylistWriteFixture(true) { OrphanAfterCandidate = true },
            new PlaylistWriteFixture(true) { NamespaceUnknownAfterCandidate = true } })
        {
            Check.True(namespaceFault.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery &&
                namespaceFault.Recovery.Kind == PlaylistRecoveryKind.Valid,
                "new orphan or unknown namespace after candidate birth blocks replacement");
            Check.Equal(pre + "B,T,P,M,A,P", string.Join(",", namespaceFault.Trace),
                "before destructive replace exact candidate-only namespace required, no cleanup");
        }
        foreach (var fault in new[] { ReplaceFailure.Prior, ReplaceFailure.Missing, ReplaceFailure.Other,
            ReplaceFailure.Unknown, ReplaceFailure.Desired })
        {
            var f = new PlaylistWriteFixture(true) { Fault = fault };
            var result = f.Apply();
            Check.True(result.Kind == (fault == ReplaceFailure.Prior ? PlaylistPrimaryWriteKind.RetainedRecovery :
                PlaylistPrimaryWriteKind.Unknown), "fresh exact old primary only; missing, changed, unknown or desired after error not success");
            Check.Equal(pre + "B,T,P,M,A,T,R1,P", string.Join(",", f.Trace),
                "one fresh primary observation after ambiguous replacement, no temp/marker contact, rollback or deletion");
            Check.True(f.Recovery.Kind == PlaylistRecoveryKind.Valid && f.Temp.Kind == PlaylistPrimaryReadKind.Unknown,
                "uncertain replacement retains marker and candidate");
        }
        var first = new PlaylistWriteFixture(false) { Fault = ReplaceFailure.Missing };
        Check.True(first.Apply().Kind == PlaylistPrimaryWriteKind.RetainedRecovery,
            "first-create failure exact original absence, not rollback or success");
        Check.Equal(pre + "B,T,P,M,A,T,R0,P", string.Join(",", first.Trace), "first-create marker retained");
        var remaining = new PlaylistWriteFixture(true) { TempRemains = true };
        Check.True(remaining.Apply().Kind == PlaylistPrimaryWriteKind.Unknown && !remaining.Trace.Contains("D"),
            "known replacement still requires positive temp absence");
        var postMarker = new PlaylistWriteFixture(true) { MarkerChangedAfterReplace = true };
        Check.True(postMarker.Apply().Kind == PlaylistPrimaryWriteKind.Unknown && !postMarker.Trace.Contains("D"),
            "known replacement with marker drift has no cleanup");
        var delete = new PlaylistWriteFixture(true) { DeleteFault = true };
        Check.True(delete.Apply().Kind == PlaylistPrimaryWriteKind.Unknown &&
            delete.Trace[^2] == "D" && delete.Trace[^1] == "P", "cleanup error is not commit success");
        var retained = new PlaylistWriteFixture(true) { DeleteReturnsMarkerRemains = true };
        Check.True(retained.Apply().Kind == PlaylistPrimaryWriteKind.Unknown && retained.Trace[^1] == "M",
            "known cleanup return still requires positive marker absence");
        var post = new PlaylistWriteFixture(true) { PostDeletePrimaryChanged = true };
        Check.True(post.Apply().Kind == PlaylistPrimaryWriteKind.Unknown && post.Trace[^1] == "P",
            "postcleanup changed primary not success");
    }

    private static void PlaylistPrimaryAdapterRejectsUnqualifiedPath()
    {
        // Relative role rejected by lexical/local platform gate before any named metadata or file body.
        Check.True(PlaylistPrimaryFile.Read("relative").Kind == PlaylistPrimaryReadKind.Unknown,
            "no relative primary");
        var startup = PlaylistPrimaryFile.ReadStartup("relative");
        Check.True(startup.Primary.Kind == PlaylistPrimaryReadKind.Unknown &&
            startup.Recovery.Kind == PlaylistRecoveryKind.Unknown && !startup.NoUnresolvedTemp,
            "no relative recovery or temp enumeration");
        byte[] raw = BoundedPlaylistSnapshot.Capture(Array.Empty<Playlist>())!.Utf8Bytes();
        Check.True(PlaylistPrimaryFile.Write("relative", PlaylistPrimaryStamp.Absent, raw).Kind == PlaylistPrimaryWriteKind.Unknown,
            "no relative marker/candidate birth");
    }

    private static void PlaylistOwnerOrderedWorkerAndRecreate()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture has no UI synchronization context");
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        var session = OpenCleanForFixture(initial, true, null);
        using var started = new ManualResetEventSlim();
        using var complete = new ManualResetEventSlim();
        int calls = 0;
        var owner = new PlaylistPersistenceOwner(session, (prior, raw) =>
        {
            Interlocked.Increment(ref calls);
            started.Set();
            if (!complete.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
            Check.True(prior == initial.Stamp, "worker receives exact prior only");
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
        });
        var oldView = owner.Rows;
        var candidate = new List<Playlist>(oldView) { new Playlist("B", new[] { "q" }) };
        Task<PlaylistCommit> pending = owner.Submit(oldView, candidate, 0);
        try
        {
            Check.True(started.Wait(TimeSpan.FromSeconds(5)), "owned worker started");
            Check.True(owner.Busy && ReferenceEquals(owner.Rows, oldView) && owner.Generation == 0,
                "no canonical/live change while worker pending");
            Check.True(ReferenceEquals(owner.WhenIdle, pending), "recreated view joins same owner completion");
            Check.True(owner.Submit(oldView, candidate, 0).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Busy,
                "no successor worker while original pending");
            Check.Equal(1, calls, "one physical fake writer");
        }
        finally { complete.Set(); }
        var result = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(result.Kind == PlaylistCommitKind.Committed && ReferenceEquals(result.Rows, owner.Rows) &&
            owner.Generation == 1 && !owner.Busy && owner.WhenIdle.IsCompleted && owner.Rows.Count == 2,
            "known worker and owner completion publish canonical rows");
        Check.True(owner.Submit(oldView, candidate, 0).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Stale,
            "old detached view cannot overwrite recreated current rows");
        Check.Equal(1, calls, "no stale successor writer");
    }

    private static void PlaylistGracefulClosePendingAndTerminal()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture context");
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        using var started = new ManualResetEventSlim();
        using var finish = new ManualResetEventSlim();
        int calls = 0;
        var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (prior, raw) =>
        {
            Interlocked.Increment(ref calls);
            started.Set();
            if (!finish.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
        });
        Check.True(owner.RequestGracefulClose().Kind == PlaylistCloseKind.Immediate &&
            !owner.GracefulClosePending, "idle closing needs no deferred write gate");
        var live = owner.Rows;
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
        Task<PlaylistCommit> pending = owner.Submit(live, candidate, 0);
        try
        {
            Check.True(started.Wait(TimeSpan.FromSeconds(5)), "owned worker started");
            var close = owner.RequestGracefulClose();
            Check.True(close.Kind == PlaylistCloseKind.WaitForOwner &&
                ReferenceEquals(close.Completion, pending) && ReferenceEquals(close.Completion, owner.WhenIdle) &&
                owner.GracefulClosePending, "first close holds exact owner terminal");
            Check.True(owner.RequestGracefulClose().Kind == PlaylistCloseKind.AlreadyPending,
                "duplicate close produces no second waiter");
            Check.True(!owner.CompleteGracefulClose(pending) &&
                !owner.CompleteGracefulClose(Task.CompletedTask),
                "neither active nor unrelated task may authorize close");
            Check.True(owner.Submit(live, candidate, 0).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Closing &&
                calls == 1, "process close prevents another view or callsite from writing");
        }
        finally { finish.Set(); }
        var result = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(result.Kind == PlaylistCommitKind.Committed && owner.Rows.Count == 2 &&
            owner.CompleteGracefulClose(pending), "exact known terminal permits one deferred close");
        Check.True(!owner.CompleteGracefulClose(pending) &&
            owner.RequestGracefulClose().Kind == PlaylistCloseKind.Immediate &&
            owner.GracefulClosePending, "no duplicate automatic close; explicit close is now allowed");
        var after = owner.Rows;
        Check.True(owner.Submit(after, new List<Playlist>(after),
            owner.Generation).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Closing &&
            calls == 1, "recreated view stays closed to writes after terminal");
    }

    private static void PlaylistGracefulCloseRetainedOrFailure()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture context");
        foreach (bool cancel in new[] { false, true })
        {
            var initial = ReadFixture(new Playlist("A", new[] { "p" }));
            using var started = new ManualResetEventSlim();
            using var finish = new ManualResetEventSlim();
            int calls = 0;
            var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (prior, raw) =>
            {
                Interlocked.Increment(ref calls);
                started.Set();
                if (!finish.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
                if (cancel) throw new OperationCanceledException("invented terminal cancellation");
                return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Retained, prior);
            });
            var live = owner.Rows;
            var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
            Task<PlaylistCommit> pending = owner.Submit(live, candidate, 0);
            try
            {
                Check.True(started.Wait(TimeSpan.FromSeconds(5)), "owned worker started");
                var close = owner.RequestGracefulClose();
                Check.True(close.Kind == PlaylistCloseKind.WaitForOwner &&
                    ReferenceEquals(close.Completion, pending), "exact failed or retained worker still must close");
            }
            finally { finish.Set(); }
            var result = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
            Check.True(result.Kind == (cancel ? PlaylistCommitKind.Unknown : PlaylistCommitKind.Retained) &&
                ReferenceEquals(owner.Rows, live) && owner.Generation == 0,
                "known terminal failure is not a successful save");
            Check.True(owner.CompleteGracefulClose(pending) &&
                !owner.CompleteGracefulClose(pending) &&
                owner.RequestGracefulClose().Kind == PlaylistCloseKind.Immediate,
                "known failure permits one close authorization, not a save retry");
            Check.True(owner.Submit(live, candidate, 0).GetAwaiter().GetResult().Kind == PlaylistCommitKind.Closing &&
                calls == 1, "even retained writable storage cannot accept a successor during close");
        }
    }

    private static void PlaylistOwnerRetainedAndCancellation()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture context");
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        int calls = 0;
        var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (prior, raw) =>
        {
            if (Interlocked.Increment(ref calls) == 1)
                return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Retained, prior);
            throw new OperationCanceledException("invented terminal cancellation");
        });
        var live = owner.Rows;
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
        PlaylistCommit Finish(Task<PlaylistCommit> task) => task.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        var retained = Finish(owner.Submit(live, candidate, 0));
        Check.True(retained.Kind == PlaylistCommitKind.Retained && owner.Writable && !owner.RecoveryReviewRequired && !owner.Busy &&
            ReferenceEquals(owner.Rows, live) && owner.Generation == 0, "known retained old state permits explicit retry");
        var cancelled = Finish(owner.Submit(live, candidate, 0));
        Check.True(cancelled.Kind == PlaylistCommitKind.Unknown && !owner.Writable && owner.RecoveryReviewRequired && !owner.Busy &&
            ReferenceEquals(owner.Rows, live), "canceled worker terminal unknown retains old image read-only");
        Check.True(Finish(owner.Submit(live, candidate, 0)).Kind == PlaylistCommitKind.ReadOnly &&
            calls == 2, "no successor after uncertain cancellation");
    }

    private static void PlaylistOwnerPostWorkerDriftAndFault()
    {
        Check.True(SynchronizationContext.Current is null, "console fixture context");
        var initial = ReadFixture(new Playlist("A", new[] { "p" }));
        using var started = new ManualResetEventSlim();
        using var complete = new ManualResetEventSlim();
        var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (_, raw) =>
        {
            started.Set();
            if (!complete.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
        });
        var live = owner.Rows;
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
        var pending = owner.Submit(live, candidate, 0);
        try
        {
            Check.True(started.Wait(TimeSpan.FromSeconds(5)), "worker started with immutable bytes");
            candidate[1] = new Playlist("B", new[] { "q" }); // equal value, changed original reference
            Check.True(owner.Busy && ReferenceEquals(owner.Rows, live), "no premature canonical update");
        }
        finally { complete.Set(); }
        var result = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
        Check.True(result.Kind == PlaylistCommitKind.Unknown && !owner.Writable && owner.RecoveryReviewRequired && ReferenceEquals(owner.Rows, live),
            "candidate replacement while worker ran cannot publish");

        var session = OpenCleanForFixture(initial, true, null);
        var post = new PostWriterThrowRows(new List<Playlist>(session.InitialRows) { new Playlist("C", new[] { "r" }) });
        int attempted = 0;
        var faultOwner = new PlaylistPersistenceOwner(session, (_, raw) =>
        {
            Interlocked.Increment(ref attempted);
            post.ThrowNow = true;
            return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.Committed, PlaylistPrimaryStamp.FromBytes(raw.Span));
        });
        bool threw = false;
        try { _ = faultOwner.Submit(faultOwner.Rows, post, 0).WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult(); }
        catch (NotSupportedException) { threw = true; }
        Check.True(threw && attempted == 1 && !faultOwner.Writable && faultOwner.RecoveryReviewRequired && !faultOwner.Busy &&
            faultOwner.Rows.Count == 1, "unexpected postworker fault sticky, no new live rows");
        Check.True(faultOwner.Submit(faultOwner.Rows, post, 0).GetAwaiter().GetResult().Kind ==
            PlaylistCommitKind.ReadOnly, "faulted worker no retry");
    }

    private sealed record InventedLibraryRow(string? Path);
    private sealed class NeverReadLibraryRows : IReadOnlyList<InventedLibraryRow>
    {
        internal int Contacts;
        public int Count => BoundedPlaylistSnapshot.MaxRowTracks + 1;
        public InventedLibraryRow this[int i] { get { Contacts++; throw new InvalidOperationException("oversize accessed"); } }
        public IEnumerator<InventedLibraryRow> GetEnumerator() { Contacts++; throw new InvalidOperationException("oversize enumerated"); }
        System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
    }

    private static void PlaylistBoundedLibraryCandidate()
    {
        var old = new[] { new Playlist("Playlist 1", new[] { "a" }), new Playlist("Playlist 3", new[] { "b" }) };
        var library = new[] { new InventedLibraryRow("same"), new InventedLibraryRow(null), new InventedLibraryRow("same") };
        var ready = BoundedPlaylistSnapshot.CreateFromLibrary(old, library, x => x.Path);
        Check.True(ready.Kind == PlaylistLibraryCandidateKind.Ready && ready.Stored == 2 &&
            ready.Skipped == 1 && ready.Name == "Playlist 2" && ready.Rows?.Count == 3,
            "complete library candidate preserves gap naming and pathless report");
        Check.True(ReferenceEquals(old[0], ready.Rows![0]) && ready.Rows[2].Paths[0] == "same" &&
            ready.Rows[2].Paths[1] == "same", "row identity and duplicate occurrence retained");
        var empty = BoundedPlaylistSnapshot.CreateFromLibrary(old, new[] { new InventedLibraryRow("") }, x => x.Path);
        Check.True(empty.Kind == PlaylistLibraryCandidateKind.Empty && empty.Rows is null, "all pathless no creation");
        var huge = new NeverReadLibraryRows();
        Check.True(BoundedPlaylistSnapshot.CreateFromLibrary(old, huge, x => x.Path).Kind ==
            PlaylistLibraryCandidateKind.Refused && huge.Contacts == 0, "oversize before metadata contact");
        int selectors = 0;
        Check.True(BoundedPlaylistSnapshot.CreateFromLibrary(old, new[] { new InventedLibraryRow("a") },
            _ => (++selectors % 2 == 0) ? "b" : "a").Kind == PlaylistLibraryCandidateKind.Refused,
            "same-count path metadata drift refuses");
        var many = new string[100_000];
        Array.Fill(many, "");
        var full = new[] { new Playlist("one", many), new Playlist("two", many) };
        Check.True(BoundedPlaylistSnapshot.CreateFromLibrary(full, new[] { new InventedLibraryRow("one-more") }, x => x.Path).Kind ==
            PlaylistLibraryCandidateKind.Refused, "remaining complete occurrence budget before new playlist");
    }

    private static void PlaylistOpenReferenceRejoin()
    {
        var a = new Playlist("Same", new[] { "p" });
        var b = new Playlist("Same", new[] { "p" }); // equal value, distinct object
        var c = new Playlist("Other", new[] { "q" });
        var old = new[] { a, b, c };
        Check.Equal(0, PlaylistCodec.RejoinOpenPlaylist(old, 1, new[] { b, a, c }), "move follows exact open row");
        Check.Equal(-1, PlaylistCodec.RejoinOpenPlaylist(old, 1, new[] { a, c }), "delete closes exact open row");
        var replaced = new Playlist("Renamed", b.Paths);
        Check.Equal(1, PlaylistCodec.RejoinOpenPlaylist(old, 1, new[] { a, replaced, c }, b, replaced),
            "explicit replacement follows exact row");
        Check.Equal(-1, PlaylistCodec.RejoinOpenPlaylist(old, 1, new[] { a, new Playlist(b.Name, b.Paths), c }),
            "value-equal unknown replacement cannot reopen");
        Check.Equal(-1, PlaylistCodec.RejoinOpenPlaylist(old, 1, new[] { b, b, a }), "ambiguous ref refuses");
        Check.Equal(-1, PlaylistCodec.RejoinOpenPlaylist(old, 1, new[] { b, replaced, c }, b, replaced),
            "inconsistent retained old replacement refuses");
    }

    private static void PlaylistOwnerRecoveryReadOnlyAcrossRecreate()
    {
        var old = ReadFixture(new Playlist("A", new[] { "p" }));
        var marker = PlaylistRecoveryRead.FromBytes(PlaylistRecoveryRead.Create(old, RecoveryTemp)!);
        var session = PlaylistPersistenceSession.Open(
            new(PlaylistPrimaryRead.Unknown(), marker, false), true, null);
        int contacts = 0;
        var owner = new PlaylistPersistenceOwner(session, (_, _) =>
        {
            contacts++;
            throw new InvalidOperationException("read-only recovery contacted writer");
        });
        var live = owner.Rows;
        Check.True(owner.OpenKind == PlaylistOpenKind.ReadOnlyRecovery && owner.RecoveryReviewRequired &&
            !owner.Writable && live.Count == 1 && live[0].Name == "A", "known prior recovery display only");
        var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
        Check.True(owner.Submit(live, candidate, owner.Generation).GetAwaiter().GetResult().Kind ==
            PlaylistCommitKind.ReadOnly && contacts == 0 && ReferenceEquals(owner.Rows, live),
            "recreated view cannot write from unresolved recovery");
        Check.True(owner.WhenIdle.IsCompleted && owner.RequestGracefulClose().Kind == PlaylistCloseKind.Immediate,
            "read-only recovery requires no fabricated writer or close");
    }

    private static void PlaylistOwnerRetainedRecoveryTerminal()
    {
        foreach (bool closing in new[] { false, true })
        {
            var initial = ReadFixture(new Playlist("A", new[] { "p" }));
            using var started = new ManualResetEventSlim();
            using var finish = new ManualResetEventSlim();
            int calls = 0;
            var owner = new PlaylistPersistenceOwner(OpenCleanForFixture(initial, true, null), (prior, _) =>
            {
                Interlocked.Increment(ref calls);
                started.Set();
                if (!finish.Wait(TimeSpan.FromSeconds(8))) return PlaylistPrimaryWrite.Unknown();
                return new PlaylistPrimaryWrite(PlaylistPrimaryWriteKind.RetainedRecovery, prior);
            });
            var live = owner.Rows;
            var candidate = new List<Playlist>(live) { new Playlist("B", new[] { "q" }) };
            Task<PlaylistCommit> pending = owner.Submit(live, candidate, 0);
            try
            {
                Check.True(started.Wait(TimeSpan.FromSeconds(5)), "owned recovery worker started");
                Check.True(owner.Busy && ReferenceEquals(owner.Rows, live), "no premature rows");
                if (closing)
                {
                    var request = owner.RequestGracefulClose();
                    Check.True(request.Kind == PlaylistCloseKind.WaitForOwner &&
                        ReferenceEquals(request.Completion, pending), "close waits exact recovery worker");
                }
            }
            finally { finish.Set(); }
            var result = pending.WaitAsync(TimeSpan.FromSeconds(10)).GetAwaiter().GetResult();
            Check.True(result.Kind == PlaylistCommitKind.RetainedRecovery && !owner.Writable &&
                owner.RecoveryReviewRequired && !owner.Busy && owner.Generation == 0 &&
                ReferenceEquals(owner.Rows, live), "known old retained, unresolved recovery, never publish");
            Check.True(owner.Submit(live, candidate, 0).GetAwaiter().GetResult().Kind ==
                (closing ? PlaylistCommitKind.Closing : PlaylistCommitKind.ReadOnly) && calls == 1,
                "no successor after retained recovery across views");
            if (closing)
                Check.True(owner.CompleteGracefulClose(pending) && !owner.CompleteGracefulClose(pending),
                    "one known terminal close, not save success");
        }
    }

}
