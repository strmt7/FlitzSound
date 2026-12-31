using System.Collections.Generic;
using Windows.Storage;

namespace FlitzSound.App;

/// <summary>
/// Library model for the Albums / Artists / Playlists views.
/// The display/grouping logic itself is pure metadata work and
/// lives in LibraryLogic.cs (unit-tested there, mirroring the
/// Android LibraryLogic); this file only binds it to the
/// StorageFile each entry plays from.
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
    internal LibraryTrackMetadata Metadata => new(
        Title, Artist, Album, AlbumArtist, TrackNumber, DiscNumber);

    internal string DisplayTitle => Metadata.DisplayTitle;

    internal string DisplayArtist => Metadata.DisplayArtist;

    internal string DisplayAlbum => Metadata.DisplayAlbum;

    internal string DisplayAlbumArtist => Metadata.DisplayAlbumArtist;
}

internal sealed record LibraryGroup(
    string Title,
    string Subtitle,
    IReadOnlyList<LibraryEntry> Tracks);

internal static class LibraryGrouping
{
    internal static List<LibraryEntry> Sorted(
        IReadOnlyList<LibraryEntry> entries, TrackSortOrder order)
    {
        var sorted = new List<LibraryEntry>(entries.Count);
        foreach (int index in LibraryLogic.SortedTrackIndices(
                     MetadataOf(entries), order))
            sorted.Add(entries[index]);
        return sorted;
    }

    internal static List<LibraryGroup> Albums(
        IReadOnlyList<LibraryEntry> entries) =>
        Map(entries, LibraryLogic.Albums(MetadataOf(entries)));

    internal static List<LibraryGroup> Artists(
        IReadOnlyList<LibraryEntry> entries) =>
        Map(entries, LibraryLogic.Artists(MetadataOf(entries)));

    internal static List<LibraryEntry> Search(
        IReadOnlyList<LibraryEntry> entries, string query)
    {
        var found = new List<LibraryEntry>();
        foreach (int index in LibraryLogic.SearchIndices(
                     MetadataOf(entries), query))
            found.Add(entries[index]);
        return found;
    }

    private static List<LibraryTrackMetadata> MetadataOf(
        IReadOnlyList<LibraryEntry> entries)
    {
        var metadata = new List<LibraryTrackMetadata>(entries.Count);
        foreach (LibraryEntry entry in entries)
            metadata.Add(entry.Metadata);
        return metadata;
    }

    private static List<LibraryGroup> Map(
        IReadOnlyList<LibraryEntry> entries,
        List<LibraryGroupInfo> groups)
    {
        var mapped = new List<LibraryGroup>(groups.Count);
        foreach (LibraryGroupInfo group in groups)
        {
            var tracks = new List<LibraryEntry>(group.TrackIndices.Count);
            foreach (int index in group.TrackIndices)
                tracks.Add(entries[index]);
            mapped.Add(new LibraryGroup(group.Title, group.Subtitle, tracks));
        }
        return mapped;
    }
}
