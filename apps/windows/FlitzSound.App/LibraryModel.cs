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

internal sealed record Playlist(string Name, IReadOnlyList<string> Paths);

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

/// <summary>
/// Playlist persistence in one LocalSettings string: length-prefixed
/// fields ("&lt;length&gt;:&lt;chars&gt;") so names and paths
/// containing any separator survive round-trip. Decode returns null
/// on malformed input, never a partial list.
/// </summary>
internal static class PlaylistCodec
{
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
            if (length < 0 || colon + 1 + length > encoded.Length)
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
}
