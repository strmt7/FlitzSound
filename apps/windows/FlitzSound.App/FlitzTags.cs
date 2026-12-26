using System;
using System.Collections.Generic;

namespace FlitzSound.App;

/// <summary>
/// The display metadata parsed from a .fls file's
/// "NAME=value" tags (FlitzSoundNative.ReadAllTags). Pure data,
/// so it lives in this dependency-light file instead of
/// LibraryModel.cs / MainWindow.xaml.cs: the test project
/// link-compiles this file exactly as it does PlaylistCodec.cs
/// and WasapiFormatCandidates.cs, which those files cannot be
/// (StorageFile / WinUI dependencies).
///
/// Before this extraction the tag loop existed twice in
/// MainWindow (library scan and track preparation) and the two
/// copies had already drifted: preparation parsed ALBUM and
/// TRACKNUMBER into locals it never assigned to the prepared
/// track, so SMTC album title / track number were always
/// blank/zero for .fls playback. Both call sites now share
/// this parser, and preparation assigns every field.
/// </summary>
internal sealed record FlitzTags(
    string Title,
    string Artist,
    string Album,
    string AlbumArtist,
    int TrackNumber,
    int DiscNumber)
{
    /// <summary>
    /// Parses tags over a filename-derived fallback title.
    /// Names match case-insensitively; values may contain '='.
    /// A tag with no name or no '=' is skipped, as is any
    /// unrecognised name. Name and value are trimmed: taggers
    /// that write "TITLE = Song" otherwise had the tag dropped
    /// entirely (padded name never matched) or displayed and
    /// grouped with its padding. TITLE replaces the current
    /// title only when non-empty after trimming (an empty or
    /// whitespace-only TITLE never blanks the fallback); every
    /// other field is last-wins, including an empty value
    /// clearing an earlier one. That asymmetry is the
    /// pre-extraction behaviour of both call sites, preserved
    /// deliberately.
    /// </summary>
    internal static FlitzTags Parse(
        IEnumerable<string> tags, string fallbackTitle)
    {
        string title = fallbackTitle;
        string artist = "", album = "", albumArtist = "";
        int trackNumber = 0, discNumber = 0;
        foreach (string tag in tags)
        {
            int eq = tag.IndexOf('=');
            if (eq <= 0) continue;
            string name = tag[..eq].Trim();
            string value = tag[(eq + 1)..].Trim();
            if (name.Equals("TITLE", StringComparison.OrdinalIgnoreCase) &&
                value.Length > 0)
                title = value;
            else if (name.Equals("ARTIST", StringComparison.OrdinalIgnoreCase))
                artist = value;
            else if (name.Equals("ALBUM", StringComparison.OrdinalIgnoreCase))
                album = value;
            else if (name.Equals("ALBUMARTIST", StringComparison.OrdinalIgnoreCase))
                albumArtist = value;
            else if (name.Equals("TRACKNUMBER", StringComparison.OrdinalIgnoreCase))
                trackNumber = ParseNumberTag(value);
            else if (name.Equals("DISCNUMBER", StringComparison.OrdinalIgnoreCase))
                discNumber = ParseNumberTag(value);
        }
        return new FlitzTags(
            title, artist, album, albumArtist, trackNumber, discNumber);
    }

    /// <summary>Parses "3", "3/12", " 03 " tag values; 0 if absent.</summary>
    internal static int ParseNumberTag(string? value)
    {
        if (string.IsNullOrWhiteSpace(value)) return 0;
        string head = value.Split('/')[0].Trim();
        return int.TryParse(head, out int parsed) && parsed > 0 ? parsed : 0;
    }
}
