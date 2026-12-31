using System;
using System.Collections.Generic;

namespace FlitzSound.App.Tests;

/// <summary>
/// LibraryLogic pure-logic tests: the display fallbacks and
/// Albums/Artists grouping extracted from LibraryModel.cs
/// (whose LibraryEntry carries a StorageFile), mirroring the
/// Android LibraryLogic tests. Pins the pre-extraction
/// semantics: blanks display and group as "Unknown …", album
/// keys are (album artist, album) matched case-insensitively
/// after trimming (padded values once split one album/artist
/// into two groups), tracks sort disc/track/title with
/// unnumbered last. StorageFile binding in LibraryModel.cs
/// and the WinUI views are not exercised here.
/// </summary>
internal static class LibraryLogicTests
{
    public static void Register(
        List<(string Name, Action Run)> tests)
    {
        tests.Add(("library/display-fallbacks", DisplayFallbacks));
        tests.Add(("library/albums-disc-track-order",
                   AlbumsDiscTrackOrder));
        tests.Add(("library/albums-title-tiebreak-unnumbered-last",
                   AlbumsTitleTiebreakUnnumberedLast));
        tests.Add(("library/albums-compilation-stays-one",
                   AlbumsCompilationStaysOne));
        tests.Add(("library/albums-same-name-different-artists",
                   AlbumsSameNameDifferentArtists));
        tests.Add(("library/albums-group-order", AlbumsGroupOrder));
        tests.Add(("library/albums-case-insensitive-key",
                   AlbumsCaseInsensitiveKey));
        tests.Add(("library/albums-unknown-and-artist-fallback",
                   AlbumsUnknownAndArtistFallback));
        tests.Add(("library/artists-order-and-subtitle",
                   ArtistsOrderAndSubtitle));
        tests.Add(("library/artists-case-and-fallback-merge",
                   ArtistsCaseAndFallbackMerge));
        tests.Add(("library/artists-unknown", ArtistsUnknown));
        tests.Add(("library/albums-padded-values-merge",
                   AlbumsPaddedValuesMerge));
        tests.Add(("library/artists-padded-values-merge",
                   ArtistsPaddedValuesMerge));
        tests.Add(("library/search-multi-term", SearchMultiTerm));
        tests.Add(("library/search-blank-and-unknown",
                   SearchBlankAndUnknown));
        tests.Add(("library/sorted-track-orders",
                   SortedTrackOrders));
        tests.Add(("library/empty-input", EmptyInput));
        tests.Add(("library/playback-metadata-shell-values",
                   PlaybackMetadataShellValues));
        tests.Add(("library/playback-metadata-fallbacks",
                   PlaybackMetadataFallbacks));
        tests.Add(("library/playback-metadata-blank-and-track",
                   PlaybackMetadataBlankAndTrack));
        tests.Add(("library/playlist-delete-index",
                   PlaylistDeleteIndex));
    }

    private static LibraryTrackMetadata Track(
        string title, string artist = "", string album = "",
        string albumArtist = "", int track = 0, int disc = 0) =>
        new(title, artist, album, albumArtist, track, disc);

    private static string Indices(LibraryGroupInfo group) =>
        string.Join(",", group.TrackIndices);

    private static void DisplayFallbacks()
    {
        LibraryTrackMetadata blank = Track("  ", album: "\t");
        Check.Equal("Unknown title", blank.DisplayTitle, "blank title");
        Check.Equal("Unknown album", blank.DisplayAlbum, "blank album");
        Check.Equal(
            "Unknown artist", blank.DisplayArtist, "blank artist");
        Check.Equal(
            "Unknown artist", blank.DisplayAlbumArtist,
            "blank album artist");

        // Artist and album artist fall back to each other.
        LibraryTrackMetadata bandOnly = Track("Song", albumArtist: "Band");
        Check.Equal("Band", bandOnly.DisplayArtist, "artist from band");
        Check.Equal(
            "Band", bandOnly.DisplayAlbumArtist, "album artist band");
        LibraryTrackMetadata singerOnly = Track("Song", artist: "Singer");
        Check.Equal("Singer", singerOnly.DisplayArtist, "artist singer");
        Check.Equal(
            "Singer", singerOnly.DisplayAlbumArtist,
            "album artist from singer");

        // Non-blank values display verbatim, spaces included.
        Check.Equal(
            " Song ", Track(" Song ").DisplayTitle, "title verbatim");
    }

    private static void AlbumsDiscTrackOrder()
    {
        var tracks = new[]
        {
            Track("D1T2", "Band", "Record", track: 2, disc: 1),
            Track("D2T1", "Band", "Record", track: 1, disc: 2),
            Track("Unnumbered", "Band", "Record"),
            Track("D1T1", "Band", "Record", track: 1, disc: 1),
            Track("D1T10", "Band", "Record", track: 10, disc: 1),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(1, groups.Count, "one album");
        Check.Equal("Record", groups[0].Title, "album title");
        Check.Equal("Band", groups[0].Subtitle, "album artist subtitle");
        Check.Equal("3,0,4,1,2", Indices(groups[0]), "disc/track order");
    }

    private static void AlbumsTitleTiebreakUnnumberedLast()
    {
        var tracks = new[]
        {
            Track("beta", "Band", "Record", track: 1, disc: 1),
            Track("Alpha", "Band", "Record", track: 1, disc: 1),
            // Non-positive numbers count as unnumbered.
            Track("Aardvark", "Band", "Record", track: -1, disc: 0),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(
            "1,0,2", Indices(groups[0]),
            "case-insensitive title tiebreak, unnumbered last");
    }

    private static void AlbumsCompilationStaysOne()
    {
        var tracks = new[]
        {
            Track("One", "Singer A", "Hits", "Various", track: 1),
            Track("Two", "Singer B", "Hits", "Various", track: 2),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(1, groups.Count, "compilation is one album");
        Check.Equal("Various", groups[0].Subtitle, "compilation artist");
        Check.Equal("0,1", Indices(groups[0]), "both tracks");
    }

    private static void AlbumsSameNameDifferentArtists()
    {
        var tracks = new[]
        {
            Track("One", album: "Greatest", albumArtist: "Queen P"),
            Track("Two", album: "Greatest", albumArtist: "Queen Q"),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(2, groups.Count, "same name stays separate");
        Check.Equal("Queen P", groups[0].Subtitle, "first artist");
        Check.Equal("Queen Q", groups[1].Subtitle, "second artist");
    }

    private static void AlbumsGroupOrder()
    {
        var tracks = new[]
        {
            Track("One", album: "Zoo", albumArtist: "Band"),
            Track("Two", album: "Apple", albumArtist: "Band"),
            Track("Three", album: "Middle", albumArtist: "Alpha"),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(3, groups.Count, "three albums");
        // Sorted by album artist, then album title.
        Check.Equal("Middle", groups[0].Title, "Alpha first");
        Check.Equal("Apple", groups[1].Title, "Band Apple second");
        Check.Equal("Zoo", groups[2].Title, "Band Zoo third");
    }

    private static void AlbumsCaseInsensitiveKey()
    {
        var tracks = new[]
        {
            Track("One", album: "HITS", albumArtist: "VARIOUS", track: 1),
            Track("Two", album: "hits", albumArtist: "various", track: 2),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(1, groups.Count, "case variants merge");
        // Group labels come from the first track in album order.
        Check.Equal("HITS", groups[0].Title, "label casing title");
        Check.Equal("VARIOUS", groups[0].Subtitle, "label casing artist");
    }

    private static void AlbumsUnknownAndArtistFallback()
    {
        var unknown = new[] { Track("One"), Track("Two") };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(unknown);
        Check.Equal(1, groups.Count, "unknowns group together");
        Check.Equal("Unknown album", groups[0].Title, "unknown album");
        Check.Equal(
            "Unknown artist", groups[0].Subtitle, "unknown artist");

        // Blank album artist keys by the track artist, so it
        // merges with an explicit album artist of the same name.
        var fallback = new[]
        {
            Track("One", "Singer", "Record", track: 1),
            Track("Two", "Other", "Record", "Singer", track: 2),
        };
        groups = LibraryLogic.Albums(fallback);
        Check.Equal(1, groups.Count, "artist fallback merges");
        Check.Equal("Singer", groups[0].Subtitle, "fallback subtitle");
    }

    private static void ArtistsOrderAndSubtitle()
    {
        var tracks = new[]
        {
            Track("Zoo Two", "Singer", "Zoo", track: 2),
            Track("Apple One", "Singer", "Apple", track: 1),
            Track("Zoo One", "Singer", "Zoo", track: 1),
            Track("Solo", "Alpha", "Record", track: 1),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Artists(tracks);
        Check.Equal(2, groups.Count, "two artists");
        Check.Equal("Alpha", groups[0].Title, "Alpha first");
        Check.Equal("1 track", groups[0].Subtitle, "singular subtitle");
        Check.Equal("Singer", groups[1].Title, "Singer second");
        Check.Equal("3 tracks", groups[1].Subtitle, "plural subtitle");
        // Within an artist: album, then disc/track order.
        Check.Equal("1,2,0", Indices(groups[1]), "album then track");
    }

    private static void ArtistsCaseAndFallbackMerge()
    {
        var tracks = new[]
        {
            Track("One", "singer", "Apple", track: 1),
            Track("Two", "SINGER", "Zoo", track: 1),
            // Blank artist groups under the album artist.
            Track("Three", "", "Record", "Band", track: 1),
            Track("Four", "Band", "Record", track: 2),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Artists(tracks);
        Check.Equal(2, groups.Count, "case and fallback merge");
        Check.Equal("Band", groups[0].Title, "Band first");
        Check.Equal("2,3", Indices(groups[0]), "fallback merged tracks");
        // Label from the first track in within-group order
        // (Apple before Zoo), so the lowercase spelling wins.
        Check.Equal("singer", groups[1].Title, "case label");
        Check.Equal("0,1", Indices(groups[1]), "case merged tracks");
    }

    private static void ArtistsUnknown()
    {
        var tracks = new[] { Track("One"), Track("Two", album: "Record") };
        List<LibraryGroupInfo> groups = LibraryLogic.Artists(tracks);
        Check.Equal(1, groups.Count, "unknowns group together");
        Check.Equal("Unknown artist", groups[0].Title, "unknown artist");
        Check.Equal("2 tracks", groups[0].Subtitle, "unknown count");
    }

    private static void AlbumsPaddedValuesMerge()
    {
        // Regression: keys were matched untrimmed, so a track
        // whose tag/shell values are padded (" Band ",
        // "Record ") formed a second album beside the clean
        // spelling. Android's keyOf trims; now Windows does too.
        var tracks = new[]
        {
            Track("One", " Band ", "Record ", track: 1),
            Track("Two", "Band", "Record", track: 2),
            // Internal spacing is not padding: still separate.
            Track("Three", "The  Band", "Record", track: 1),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Albums(tracks);
        Check.Equal(2, groups.Count, "padded spelling merges");
        Check.Equal("Record", groups[0].Title, "label trimmed");
        Check.Equal("Band", groups[0].Subtitle, "subtitle trimmed");
        Check.Equal("0,1", Indices(groups[0]), "both tracks together");
    }

    private static void ArtistsPaddedValuesMerge()
    {
        var tracks = new[]
        {
            Track("One", " Singer", "Apple", track: 1),
            Track("Two", "Singer ", "Zoo", track: 1),
        };
        List<LibraryGroupInfo> groups = LibraryLogic.Artists(tracks);
        Check.Equal(1, groups.Count, "padded artist merges");
        Check.Equal("Singer", groups[0].Title, "label trimmed");
        Check.Equal("0,1", Indices(groups[0]), "both tracks together");
    }

    private static void SearchMultiTerm()
    {
        var tracks = new[]
        {
            Track("So What", "Miles Davis", "Kind of Blue"),
            Track("Blue in Green", "Miles Davis", "Kind of Blue"),
            Track("Take Five", "Dave Brubeck", "Time Out"),
        };
        // Every term must match, across fields, any case.
        Check.Equal("0,1", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "MILES kind")),
            "multi-term across fields");
        Check.Equal("0", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "miles so")),
            "second term narrows");
        Check.Equal("", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "miles five")),
            "no track matches both");
    }

    private static void SearchBlankAndUnknown()
    {
        var tracks = new[]
        {
            Track("One"),
            Track("Two", "Singer", "Record", "Band"),
        };
        Check.Equal("0,1", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "")),
            "blank query matches all");
        Check.Equal("0,1", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "  ")),
            "whitespace query matches all");
        // Display fields are searched: the untagged track shows
        // as Unknown artist/album, so "unknown" finds it.
        Check.Equal("0", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "unknown")),
            "unknown matches display fields");
        Check.Equal("1", string.Join(",",
            LibraryLogic.SearchIndices(tracks, "band")),
            "album artist is searched");
    }

    private static void SortedTrackOrders()
    {
        var tracks = new[]
        {
            Track("beta", "Zed", "Second", track: 1),
            Track("Alpha", "amy", "First", track: 2),
            Track("alpha", "Amy", "First", track: 1),
        };
        string Order(TrackSortOrder order) => string.Join(
            ",", LibraryLogic.SortedTrackIndices(tracks, order));
        // Case-insensitive title; the two alphas tie-break on
        // artist, then album, then original index.
        Check.Equal("1,2,0", Order(TrackSortOrder.Title),
            "title order");
        // Artist, then album, then disc/track: opener first.
        Check.Equal("2,1,0", Order(TrackSortOrder.Artist),
            "artist order");
        // Album artist/album, then track number.
        Check.Equal("2,1,0", Order(TrackSortOrder.Album),
            "album order");
        // Input list is not mutated.
        Check.Equal("beta", tracks[0].Title, "input unmutated");
    }

    private static void EmptyInput()
    {
        var none = Array.Empty<LibraryTrackMetadata>();
        Check.Equal(0, LibraryLogic.Albums(none).Count, "no albums");
        Check.Equal(0, LibraryLogic.Artists(none).Count, "no artists");
    }

    private static void PlaybackMetadataShellValues()
    {
        // Regression: common-format preparation never read the
        // shell properties, so SMTC got the filename title and
        // blank artist/album/track for every tagged MP3/FLAC.
        PlaybackMetadata metadata = PlaybackMetadata.Resolve(
            "01 - Song", "Song", "Singer", "Record", "Band", 1);
        Check.Equal("Song", metadata.Title, "shell title wins");
        Check.Equal("Singer", metadata.Artist, "shell artist");
        Check.Equal("Record", metadata.Album, "shell album");
        Check.Equal(1, metadata.TrackNumber, "shell track number");

        // Non-blank values stay verbatim, as DisplayTitle keeps
        // them; only grouping keys/labels trim.
        PlaybackMetadata padded = PlaybackMetadata.Resolve(
            "file", " Song ", " Singer ", " Record ", "", 2);
        Check.Equal(" Song ", padded.Title, "title verbatim");
        Check.Equal(" Singer ", padded.Artist, "artist verbatim");
        Check.Equal(" Record ", padded.Album, "album verbatim");
    }

    private static void PlaybackMetadataFallbacks()
    {
        // No shell title: the filename title remains.
        Check.Equal(
            "01 - Song",
            PlaybackMetadata.Resolve(
                "01 - Song", null, "Singer", "Record", "", 1).Title,
            "filename title fallback");
        Check.Equal(
            "01 - Song",
            PlaybackMetadata.Resolve(
                "01 - Song", "  ", "Singer", "Record", "", 1).Title,
            "whitespace title fallback");

        // Artist falls back to album artist, as DisplayArtist
        // does; a real artist is never replaced by it.
        Check.Equal(
            "Band",
            PlaybackMetadata.Resolve(
                "file", "Song", "", "Record", "Band", 1).Artist,
            "artist from album artist");
        Check.Equal(
            "Band",
            PlaybackMetadata.Resolve(
                "file", "Song", null, "Record", "Band", 1).Artist,
            "null artist from album artist");
    }

    private static void PlaybackMetadataBlankAndTrack()
    {
        // Unknown artist/album stay blank for the flyout, not
        // "Unknown …" (that wording is library grouping only).
        PlaybackMetadata blank = PlaybackMetadata.Resolve(
            "file", null, " ", "\t", null, 0);
        Check.Equal("file", blank.Title, "blank keeps filename");
        Check.Equal("", blank.Artist, "blank artist stays blank");
        Check.Equal("", blank.Album, "blank album stays blank");
        Check.Equal(0, blank.TrackNumber, "no track number");

        // Non-positive track numbers (absent, or a shell uint
        // too large for int wrapping negative) are unnumbered.
        Check.Equal(
            0,
            PlaybackMetadata.Resolve(
                "file", "Song", "Singer", "Record", "", -3)
                .TrackNumber,
            "negative track number unnumbered");
    }

    private static void PlaylistDeleteIndex()
    {
        // A visible selection naming an existing playlist deletes
        // exactly that playlist.
        Check.Equal(
            0, LibraryLogic.PlaylistDeleteIndex(0, 3), "first selected");
        Check.Equal(
            2, LibraryLogic.PlaylistDeleteIndex(2, 3), "last selected");

        // No selection (the list was refreshed, clearing it)
        // deletes nothing, however many playlists exist.
        Check.Equal(
            -1, LibraryLogic.PlaylistDeleteIndex(-1, 3), "none selected");

        // A selection past the end, or any selection with no
        // playlists, refuses rather than guessing.
        Check.Equal(
            -1, LibraryLogic.PlaylistDeleteIndex(3, 3), "past the end");
        Check.Equal(
            -1, LibraryLogic.PlaylistDeleteIndex(0, 0), "no playlists");
    }
}
