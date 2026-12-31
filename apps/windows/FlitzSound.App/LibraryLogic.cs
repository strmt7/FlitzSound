using System;
using System.Collections.Generic;

namespace FlitzSound.App;

/// <summary>
/// The display metadata one library track is grouped and shown
/// by: only what the source reported (.fls tags, or the shell
/// music properties for common formats). Pure data, so it lives
/// in this dependency-light file instead of LibraryModel.cs,
/// whose LibraryEntry also carries a Windows.Storage.StorageFile
/// and so cannot be link-compiled by the test project (exactly
/// as with PlaylistCodec.cs and FlitzTags.cs). Mirrors the
/// Android LibraryTrack/LibraryLogic split in Library.kt, which
/// is unit-tested there; the Windows grouping was not, only
/// because of the StorageFile.
///
/// Blanks display as "Unknown …" and group together. Nothing is
/// guessed from folder names or file paths beyond the filename
/// title fallback the caller already applied.
/// </summary>
internal sealed record LibraryTrackMetadata(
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

/// <summary>
/// One Albums/Artists group as indices into the caller's track
/// list, in display order. Indices rather than tracks so the
/// caller (LibraryModel.cs) maps them back to its StorageFile
/// entries without this file depending on them.
/// </summary>
internal sealed record LibraryGroupInfo(
    string Title,
    string Subtitle,
    IReadOnlyList<int> TrackIndices);

/// <summary>
/// Sort orders for the flat Library list (see
/// LibraryLogic.SortedTrackIndices). No Length order: unlike
/// Android's LibraryTrack, the Windows metadata model carries
/// no duration, so there is nothing honest to sort by.
/// </summary>
internal enum TrackSortOrder { Title, Artist, Album }

internal static class LibraryLogic
{
    private static int CompareAlbumOrder(
        LibraryTrackMetadata a, LibraryTrackMetadata b)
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

    private static int CompareField(string a, string b) =>
        string.Compare(a.Trim(), b.Trim(),
            StringComparison.OrdinalIgnoreCase);

    /// <summary>
    /// The flat Library list in the chosen order, as indices
    /// into the caller's list (like the grouping methods, so
    /// LibraryModel.cs maps them back to StorageFile entries).
    /// Pure and total: every order tie-breaks down to the
    /// original index, so equal keys never shuffle (List.Sort
    /// is not stable) and the input order survives as the last
    /// resort. Sorting the loaded library itself, instead of a
    /// display copy, means clicking a track queues the queue
    /// in the order on screen and search results (which filter
    /// the library in order) inherit the same order; Albums /
    /// Artists regroup regardless. Mirrors Android's P70
    /// sortedTracks, minus Length (no duration in this model).
    /// </summary>
    internal static List<int> SortedTrackIndices(
        IReadOnlyList<LibraryTrackMetadata> tracks,
        TrackSortOrder order)
    {
        var indices = new List<int>(tracks.Count);
        for (int i = 0; i < tracks.Count; i++) indices.Add(i);
        indices.Sort((x, y) =>
        {
            LibraryTrackMetadata a = tracks[x], b = tracks[y];
            int c = order switch
            {
                TrackSortOrder.Artist =>
                    CompareField(a.DisplayArtist, b.DisplayArtist),
                TrackSortOrder.Album => CompareField(
                    a.DisplayAlbumArtist, b.DisplayAlbumArtist),
                _ => CompareField(a.DisplayTitle, b.DisplayTitle),
            };
            if (c == 0 && order != TrackSortOrder.Title)
                c = CompareField(a.DisplayAlbum, b.DisplayAlbum);
            if (c == 0)
                c = order == TrackSortOrder.Title
                    ? CompareField(a.DisplayArtist, b.DisplayArtist)
                    : CompareAlbumOrder(a, b);
            if (c == 0 && order == TrackSortOrder.Title)
                c = CompareField(a.DisplayAlbum, b.DisplayAlbum);
            return c != 0 ? c : x.CompareTo(y);
        });
        return indices;
    }

    // Grouping key for one or more display fields: trimmed and
    // matched case-insensitively, exactly as Android's keyOf.
    // Without the trim, one track whose tag/shell value is padded
    // (" Band ", "Record ") split its album and artist into two
    // groups next to the unpadded spelling. Only the ends are
    // trimmed: internal spacing still distinguishes names.
    private static string KeyOf(params string[] parts)
    {
        for (int i = 0; i < parts.Length; i++)
            parts[i] = parts[i].Trim();
        return string.Join("\0", parts);
    }

    /// <summary>
    /// Albums keyed by (album artist, album): compilations with one
    /// album artist stay one album; same-named albums by different
    /// artists stay separate. Tracks in disc/track order. Keys
    /// match case-insensitively after trimming (see KeyOf), and
    /// group labels are trimmed so a padded first track neither
    /// shows padding nor sorts by it.
    /// </summary>
    internal static List<LibraryGroupInfo> Albums(
        IReadOnlyList<LibraryTrackMetadata> tracks)
    {
        var byKey = new Dictionary<string, List<int>>(
            StringComparer.OrdinalIgnoreCase);
        for (int i = 0; i < tracks.Count; i++)
        {
            string key = KeyOf(
                tracks[i].DisplayAlbumArtist, tracks[i].DisplayAlbum);
            if (!byKey.TryGetValue(key, out List<int>? group))
                byKey[key] = group = new List<int>();
            group.Add(i);
        }
        var groups = new List<LibraryGroupInfo>();
        foreach (List<int> group in byKey.Values)
        {
            group.Sort((x, y) =>
                CompareAlbumOrder(tracks[x], tracks[y]));
            groups.Add(new LibraryGroupInfo(
                tracks[group[0]].DisplayAlbum.Trim(),
                tracks[group[0]].DisplayAlbumArtist.Trim(), group));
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

    /// <summary>
    /// Indices of tracks matching a library search, in library
    /// order (mirrors Android LibraryLogic.search). Every
    /// whitespace-separated term must appear case-insensitively
    /// in the display title, artist, album or album artist, so
    /// "miles kind" matches across fields. A blank query matches
    /// everything. Display fields are searched, so untagged
    /// tracks match "unknown" exactly as shown and grouped.
    /// </summary>
    internal static List<int> SearchIndices(
        IReadOnlyList<LibraryTrackMetadata> tracks, string query)
    {
        string[] terms = query.Split(
            (char[]?)null, StringSplitOptions.RemoveEmptyEntries);
        var matches = new List<int>();
        for (int i = 0; i < tracks.Count; i++)
        {
            LibraryTrackMetadata track = tracks[i];
            bool all = true;
            foreach (string term in terms)
            {
                if (!track.DisplayTitle.Contains(
                        term, StringComparison.OrdinalIgnoreCase) &&
                    !track.DisplayArtist.Contains(
                        term, StringComparison.OrdinalIgnoreCase) &&
                    !track.DisplayAlbum.Contains(
                        term, StringComparison.OrdinalIgnoreCase) &&
                    !track.DisplayAlbumArtist.Contains(
                        term, StringComparison.OrdinalIgnoreCase))
                {
                    all = false;
                    break;
                }
            }
            if (all) matches.Add(i);
        }
        return matches;
    }

    internal static List<LibraryGroupInfo> Artists(
        IReadOnlyList<LibraryTrackMetadata> tracks)
    {
        var byKey = new Dictionary<string, List<int>>(
            StringComparer.OrdinalIgnoreCase);
        for (int i = 0; i < tracks.Count; i++)
        {
            string key = KeyOf(tracks[i].DisplayArtist);
            if (!byKey.TryGetValue(key, out List<int>? group))
                byKey[key] = group = new List<int>();
            group.Add(i);
        }
        var groups = new List<LibraryGroupInfo>();
        foreach (List<int> group in byKey.Values)
        {
            group.Sort((x, y) =>
            {
                int album = string.Compare(
                    tracks[x].DisplayAlbum, tracks[y].DisplayAlbum,
                    StringComparison.OrdinalIgnoreCase);
                return album != 0 ? album
                    : CompareAlbumOrder(tracks[x], tracks[y]);
            });
            groups.Add(new LibraryGroupInfo(
                tracks[group[0]].DisplayArtist.Trim(),
                $"{group.Count} track{(group.Count == 1 ? "" : "s")}",
                group));
        }
        groups.Sort((a, b) => string.Compare(
            a.Title, b.Title, StringComparison.OrdinalIgnoreCase));
        return groups;
    }

    /// <summary>
    /// The playlist index a Delete click may remove: the list's
    /// current selection when it names an existing playlist,
    /// else -1 (delete nothing). No selection (-1), a selection
    /// past the end, and an empty playlist set all refuse, so a
    /// stale remembered index can never delete an unselected
    /// playlist.
    /// </summary>
    internal static int PlaylistDeleteIndex(
        int listSelectedIndex, int playlistCount) =>
        listSelectedIndex >= 0 && listSelectedIndex < playlistCount
            ? listSelectedIndex
            : -1;
}

/// <summary>
/// The title/artist/album/track number a prepared common-format
/// track carries into now-playing and SMTC, resolved from the
/// shell music properties. Pure data + resolution, so it lives
/// in this dependency-light file and is unit-tested with the
/// grouping logic above.
///
/// Before this, preparation of a common-format track never read
/// the shell properties at all: SMTC showed the filename as the
/// title and blank artist/album/track number for every MP3/FLAC/
/// etc., even though the library scan of the same file had read
/// those properties and grouped/displayed by them. Only .fls
/// playback carried real metadata to the system flyout.
///
/// Resolution mirrors the library scan and display fallbacks:
/// a non-blank shell title wins over the filename fallback;
/// artist falls back to album artist (as DisplayArtist does);
/// whitespace-only values count as absent; non-blank values are
/// kept verbatim, padding included, exactly as DisplayTitle
/// keeps them. Unknown artist/album stay blank here rather
/// than "Unknown …": that wording is for library grouping,
/// while the flyout simply omits what the file did not report
/// (the same as .fls playback with missing tags). A
/// non-positive track number (absent, or a shell value too
/// large for int) resolves to 0 = unnumbered, which the SMTC
/// update already omits.
/// </summary>
internal sealed record PlaybackMetadata(
    string Title,
    string Artist,
    string Album,
    int TrackNumber)
{
    internal static PlaybackMetadata Resolve(
        string fallbackTitle,
        string? title,
        string? artist,
        string? album,
        string? albumArtist,
        int trackNumber) =>
        new(
            Title: !string.IsNullOrWhiteSpace(title)
                ? title
                : fallbackTitle,
            Artist: !string.IsNullOrWhiteSpace(artist)
                ? artist
                : !string.IsNullOrWhiteSpace(albumArtist)
                    ? albumArtist
                    : "",
            Album: !string.IsNullOrWhiteSpace(album)
                ? album
                : "",
            TrackNumber: trackNumber > 0 ? trackNumber : 0);
}
