using System;
using System.Collections.Generic;
using Windows.Storage;

namespace FlitzSound.App;

/// <summary>
/// Library model for the Albums / Artists / Playlists views.
/// Metadata is only what the source reported (.fls tags, or the
/// shell music properties for common formats); blanks display as
/// "Unknown …" and group together. Nothing is guessed from folder
/// names or file paths beyond the filename title fallback.
/// </summary>
internal sealed record LibraryEntry(
    StorageFile File,
    string Title,
    string Artist,
    string Album,
    string AlbumArtist,
    int TrackNumber,
    int DiscNumber)
{
    internal string DisplayTitle =>
        string.IsNullOrWhiteSpace(Title) ? "Unknown title" : Title;

    internal string DisplayArtist =>
        !string.IsNullOrWhiteSpace(Artist) ? Artist
        : !string.IsNullOrWhiteSpace(AlbumArtist) ? AlbumArtist
        : "Unknown artist";

    internal string DisplayAlbum =>
        string.IsNullOrWhiteSpace(Album) ? "Unknown album" : Album;

    internal string DisplayAlbumArtist =>
        !string.IsNullOrWhiteSpace(AlbumArtist) ? AlbumArtist
        : !string.IsNullOrWhiteSpace(Artist) ? Artist
        : "Unknown artist";
}

internal sealed record LibraryGroup(
    string Title,
    string Subtitle,
    IReadOnlyList<LibraryEntry> Tracks);

internal static class LibraryGrouping
{
    private static int CompareAlbumOrder(LibraryEntry a, LibraryEntry b)
    {
        int disc = (a.DiscNumber > 0 ? a.DiscNumber : int.MaxValue)
            .CompareTo(b.DiscNumber > 0 ? b.DiscNumber : int.MaxValue);
        if (disc != 0) return disc;
        int track = (a.TrackNumber > 0 ? a.TrackNumber : int.MaxValue)
            .CompareTo(b.TrackNumber > 0 ? b.TrackNumber : int.MaxValue);
        if (track != 0) return track;
        return string.Compare(
            a.DisplayTitle, b.DisplayTitle, StringComparison.OrdinalIgnoreCase);
    }

    /// <summary>
    /// Albums keyed by (album artist, album): compilations with one
    /// album artist stay one album; same-named albums by different
    /// artists stay separate. Tracks in disc/track order.
    /// </summary>
    internal static List<LibraryGroup> Albums(IReadOnlyList<LibraryEntry> entries)
    {
        var byKey = new Dictionary<string, List<LibraryEntry>>(
            StringComparer.OrdinalIgnoreCase);
        foreach (LibraryEntry entry in entries)
        {
            string key = entry.DisplayAlbumArtist + "\0" + entry.DisplayAlbum;
            if (!byKey.TryGetValue(key, out List<LibraryEntry>? group))
                byKey[key] = group = new List<LibraryEntry>();
            group.Add(entry);
        }
        var groups = new List<LibraryGroup>();
        foreach (List<LibraryEntry> group in byKey.Values)
        {
            group.Sort(CompareAlbumOrder);
            groups.Add(new LibraryGroup(
                group[0].DisplayAlbum, group[0].DisplayAlbumArtist, group));
        }
        groups.Sort((a, b) =>
        {
            int artist = string.Compare(
                a.Subtitle, b.Subtitle, StringComparison.OrdinalIgnoreCase);
            return artist != 0 ? artist : string.Compare(
                a.Title, b.Title, StringComparison.OrdinalIgnoreCase);
        });
        return groups;
    }

    internal static List<LibraryGroup> Artists(IReadOnlyList<LibraryEntry> entries)
    {
        var byKey = new Dictionary<string, List<LibraryEntry>>(
            StringComparer.OrdinalIgnoreCase);
        foreach (LibraryEntry entry in entries)
        {
            if (!byKey.TryGetValue(entry.DisplayArtist, out List<LibraryEntry>? group))
                byKey[entry.DisplayArtist] = group = new List<LibraryEntry>();
            group.Add(entry);
        }
        var groups = new List<LibraryGroup>();
        foreach (List<LibraryEntry> group in byKey.Values)
        {
            group.Sort((a, b) =>
            {
                int album = string.Compare(
                    a.DisplayAlbum, b.DisplayAlbum,
                    StringComparison.OrdinalIgnoreCase);
                return album != 0 ? album : CompareAlbumOrder(a, b);
            });
            groups.Add(new LibraryGroup(
                group[0].DisplayArtist,
                $"{group.Count} track{(group.Count == 1 ? "" : "s")}",
                group));
        }
        groups.Sort((a, b) => string.Compare(
            a.Title, b.Title, StringComparison.OrdinalIgnoreCase));
        return groups;
    }

    /// <summary>Parses "3", "3/12", " 03 " tag values; 0 if absent.</summary>
    internal static int ParseNumberTag(string? value)
    {
        if (string.IsNullOrWhiteSpace(value)) return 0;
        string head = value.Split('/')[0].Trim();
        return int.TryParse(head, out int parsed) && parsed > 0 ? parsed : 0;
    }
}
