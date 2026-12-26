using System;
using System.Collections.Generic;

namespace FlitzSound.App.Tests;

/// <summary>
/// FlitzTags pure-logic tests: the .fls "NAME=value" tag
/// parsing shared by the library scan and track preparation
/// in MainWindow. Pins the pre-extraction semantics of both
/// call sites (case-insensitive names, empty TITLE never
/// blanks the filename fallback, other fields last-wins
/// including empty, malformed tags skipped) and the
/// ALBUM/TRACKNUMBER fields whose parsed values preparation
/// used to discard, leaving SMTC album/track always blank.
/// Native tag reading (fs_read_tags) and SMTC itself are not
/// exercised here.
/// </summary>
internal static class FlitzTagsTests
{
    public static void Register(
        List<(string Name, Action Run)> tests)
    {
        tests.Add(("tags/full-set", FullSet));
        tests.Add(("tags/no-tags-keeps-fallback",
                   NoTagsKeepsFallback));
        tests.Add(("tags/empty-title-keeps-fallback",
                   EmptyTitleKeepsFallback));
        tests.Add(("tags/case-insensitive-names",
                   CaseInsensitiveNames));
        tests.Add(("tags/value-may-contain-equals",
                   ValueMayContainEquals));
        tests.Add(("tags/malformed-and-unknown-skipped",
                   MalformedAndUnknownSkipped));
        tests.Add(("tags/last-wins-including-empty",
                   LastWinsIncludingEmpty));
        tests.Add(("tags/number-tag-forms", NumberTagForms));
        tests.Add(("tags/number-tag-invalid-is-zero",
                   NumberTagInvalidIsZero));
        tests.Add(("tags/padded-name-and-value", PaddedNameAndValue));
        tests.Add(("tags/whitespace-title-keeps-fallback",
                   WhitespaceTitleKeepsFallback));
    }

    private static void FullSet()
    {
        FlitzTags tags = FlitzTags.Parse(new[]
        {
            "TITLE=Song", "ARTIST=Singer", "ALBUM=Record",
            "ALBUMARTIST=Band", "TRACKNUMBER=3/12",
            "DISCNUMBER=2",
        }, "filename");
        Check.Equal("Song", tags.Title, "title");
        Check.Equal("Singer", tags.Artist, "artist");
        Check.Equal("Record", tags.Album, "album");
        Check.Equal("Band", tags.AlbumArtist, "album artist");
        Check.Equal(3, tags.TrackNumber, "track number");
        Check.Equal(2, tags.DiscNumber, "disc number");
    }

    private static void NoTagsKeepsFallback()
    {
        FlitzTags tags = FlitzTags.Parse(
            Array.Empty<string>(), "filename");
        Check.Equal("filename", tags.Title, "title fallback");
        Check.Equal("", tags.Artist, "artist blank");
        Check.Equal("", tags.Album, "album blank");
        Check.Equal("", tags.AlbumArtist, "album artist blank");
        Check.Equal(0, tags.TrackNumber, "track number zero");
        Check.Equal(0, tags.DiscNumber, "disc number zero");
    }

    private static void EmptyTitleKeepsFallback()
    {
        // Asymmetry preserved from both pre-extraction loops:
        // TITLE= does not blank the filename title, and a
        // later empty TITLE does not blank an earlier one.
        Check.Equal("filename", FlitzTags.Parse(
            new[] { "TITLE=" }, "filename").Title, "empty title");
        Check.Equal("Song", FlitzTags.Parse(
            new[] { "TITLE=Song", "TITLE=" }, "filename").Title,
            "empty title after real title");
    }

    private static void CaseInsensitiveNames()
    {
        FlitzTags tags = FlitzTags.Parse(new[]
        {
            "title=Song", "Artist=Singer", "aLbUm=Record",
            "albumartist=Band", "TrackNumber=4", "discnumber=1",
        }, "filename");
        Check.Equal("Song", tags.Title, "title");
        Check.Equal("Singer", tags.Artist, "artist");
        Check.Equal("Record", tags.Album, "album");
        Check.Equal("Band", tags.AlbumArtist, "album artist");
        Check.Equal(4, tags.TrackNumber, "track number");
        Check.Equal(1, tags.DiscNumber, "disc number");
    }

    private static void ValueMayContainEquals()
    {
        FlitzTags tags = FlitzTags.Parse(
            new[] { "TITLE=A=B", "ARTIST=x=y=z" }, "filename");
        Check.Equal("A=B", tags.Title, "title keeps equals");
        Check.Equal("x=y=z", tags.Artist, "artist keeps equals");
    }

    private static void MalformedAndUnknownSkipped()
    {
        FlitzTags tags = FlitzTags.Parse(new[]
        {
            "", "NOEQUALS", "=orphan-value", "GENRE=Rock",
            "TITLE=Song",
        }, "filename");
        Check.Equal("Song", tags.Title, "title after junk");
        Check.Equal("", tags.Artist, "artist untouched");
    }

    private static void LastWinsIncludingEmpty()
    {
        // Non-title fields: a repeated tag overwrites, and an
        // empty repeat clears (pre-extraction behaviour).
        FlitzTags tags = FlitzTags.Parse(new[]
        {
            "ARTIST=First", "ARTIST=Second",
            "ALBUM=Record", "ALBUM=",
            "TRACKNUMBER=5", "TRACKNUMBER=bogus",
        }, "filename");
        Check.Equal("Second", tags.Artist, "artist last wins");
        Check.Equal("", tags.Album, "album cleared by empty");
        Check.Equal(0, tags.TrackNumber, "track cleared by bogus");
    }

    private static void PaddedNameAndValue()
    {
        // Regression: "TITLE = Song" was dropped entirely (the
        // padded name never matched) and "ARTIST= Band " kept
        // its padding for display/grouping.
        FlitzTags tags = FlitzTags.Parse(new[]
        {
            "TITLE = Song ", " ARTIST= Band", "ALBUM =Record",
            "TRACKNUMBER = 3 / 12",
        }, "filename");
        Check.Equal("Song", tags.Title, "padded title");
        Check.Equal("Band", tags.Artist, "padded artist");
        Check.Equal("Record", tags.Album, "padded album");
        Check.Equal(3, tags.TrackNumber, "padded track number");
    }

    private static void WhitespaceTitleKeepsFallback()
    {
        // Whitespace-only is empty after trimming: it must not
        // blank the filename fallback, and a whitespace repeat
        // clears a non-title field like an empty one.
        FlitzTags tags = FlitzTags.Parse(new[]
        {
            "TITLE=   ", "ARTIST=Band", "ARTIST=  ",
        }, "filename");
        Check.Equal("filename", tags.Title, "blank title fallback");
        Check.Equal("", tags.Artist, "blank artist clears");
    }

    private static void NumberTagForms()
    {
        Check.Equal(3, FlitzTags.ParseNumberTag("3"), "plain");
        Check.Equal(3, FlitzTags.ParseNumberTag("3/12"), "of total");
        Check.Equal(3, FlitzTags.ParseNumberTag(" 03 "), "padded");
        Check.Equal(12, FlitzTags.ParseNumberTag("12/"), "open total");
    }

    private static void NumberTagInvalidIsZero()
    {
        Check.Equal(0, FlitzTags.ParseNumberTag(null), "null");
        Check.Equal(0, FlitzTags.ParseNumberTag(""), "empty");
        Check.Equal(0, FlitzTags.ParseNumberTag("   "), "blank");
        Check.Equal(0, FlitzTags.ParseNumberTag("0"), "zero");
        Check.Equal(0, FlitzTags.ParseNumberTag("-2"), "negative");
        Check.Equal(0, FlitzTags.ParseNumberTag("A1"), "vinyl side");
        Check.Equal(0, FlitzTags.ParseNumberTag("/12"), "no head");
    }
}
