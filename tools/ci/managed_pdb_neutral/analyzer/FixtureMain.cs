// Separate executable reads two compiled, unexecuted invented assemblies.
// These bytes are not target code loaded into this executable.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text.Json;
using System.Text.RegularExpressions;

internal static class FixtureMain
{
    private const int ArtifactCap = 16 * 1024 * 1024;
    private static void Need(bool condition, string code)
    {
        if (!condition) throw new InvalidDataException(code);
    }
    private static void NoReparse(string path, bool file)
    {
        Need(Path.IsPathFullyQualified(path) && Path.GetFullPath(path) == path, "path-form");
        var attrs = File.GetAttributes(path);
        Need((attrs & FileAttributes.ReparsePoint) == 0 &&
             ((attrs & FileAttributes.Directory) == 0) == file, "path-type");
        string? p = Path.GetDirectoryName(path);
        while (p is not null)
        {
            attrs = File.GetAttributes(p);
            Need((attrs & (FileAttributes.Directory | FileAttributes.ReparsePoint))
                 == FileAttributes.Directory, "ancestor-type");
            string? next = Path.GetDirectoryName(p);
            Need(next != p, "ancestor-loop");
            p = next;
        }
    }
    private static (long, long, long) Mark(string path)
    {
        NoReparse(path, true);
        var f = new FileInfo(path);
        return (f.Length, f.CreationTimeUtc.Ticks, f.LastWriteTimeUtc.Ticks);
    }
    // Same-held repeat/EOF under Windows read-only share, named metadata
    // rejoin; trusted fresh fixture namespace, not general hostile NTFS proof.
    private static byte[] ReadHeld(string path, int cap)
    {
        var before = Mark(path);
        Need(before.Item1 > 0 && before.Item1 <= cap, "file-cap");
        byte[] bytes = new byte[(int)before.Item1];
        using (var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            Need(stream.Length == bytes.Length && Mark(path) == before, "file-birth");
            stream.ReadExactly(bytes);
            Need(stream.ReadByte() == -1, "file-eof");
            stream.Position = 0;
            byte[] repeat = new byte[bytes.Length];
            stream.ReadExactly(repeat);
            Need(stream.ReadByte() == -1 && bytes.AsSpan().SequenceEqual(repeat) &&
                 stream.Length == bytes.Length && Mark(path) == before, "file-repeat");
        }
        Need(Mark(path) == before, "file-post-close");
        return bytes;
    }
    private static Dictionary<string, byte[]> One(string name, byte[] source) => new(StringComparer.Ordinal)
    { [name] = source };
    private static void Refuse(Action action, string code)
    {
        try { action(); }
        catch (InvalidDataException e) when (e.Message == code) { return; }
        throw new InvalidDataException("control-not-refused:" + code);
    }
    private static string Hex(byte[] b) => Convert.ToHexString(b).ToLowerInvariant();
    private static byte[] Changed(byte[] b, int index)
    {
        var copy = (byte[])b.Clone();
        Need(index >= 0 && index < copy.Length, "mutation-index");
        copy[index] ^= 1;
        return copy;
    }
    private static int UniqueNeedle(byte[] body, byte[] needle)
    {
        int first = body.AsSpan().IndexOf(needle);
        Need(first >= 0 && body.AsSpan(first + 1).IndexOf(needle) < 0, "mutation-needle");
        return first;
    }
    private static void CheckInstructions()
    {
        Need(PortablePdbBaseline.InstructionStarts(new byte[]{0x1f,7,0x2b,0,0x2a})
             .SetEquals(new[]{0,2,4}), "il-short-positive");
        Need(PortablePdbBaseline.InstructionStarts(new byte[]{0x45,2,0,0,0,0,0,0,0,0,0,0,0,0x2a})
             .SetEquals(new[]{0,13}), "il-switch-positive");
        Need(PortablePdbBaseline.InstructionStarts(new byte[]{0xfe,0x16,1,0,0,1,0x6f,1,0,0,6,0x2a})
             .SetEquals(new[]{0,6,11}), "il-prefix-positive");
        Refuse(() => PortablePdbBaseline.InstructionStarts(new byte[]{0xfe}), "il-opcode-tail");
        Refuse(() => PortablePdbBaseline.InstructionStarts(new byte[]{0xff}), "il-opcode");
        Refuse(() => PortablePdbBaseline.InstructionStarts(new byte[]{0x20,0x01}), "il-operand-tail");
        Refuse(() => PortablePdbBaseline.InstructionStarts(new byte[]{0x45,0}), "il-switch-head");
        Refuse(() => PortablePdbBaseline.InstructionStarts(new byte[]{0x45,0xff,0xff,0xff,0xff}), "il-switch-tail");
        Refuse(() => PortablePdbBaseline.InstructionStarts(new byte[]{0x45,2,0,0,0,0,0,0,0}), "il-switch-tail");
    }
    internal static int Main(string[] args)
    {
        try
        {
            Need(args.Length == 1 && OperatingSystem.IsWindows(), "event");
            string root = args[0];
            Need(Regex.IsMatch(Path.GetFileName(root), @"^FlitzSound-PdbNeutral-[0-9a-f]{32}$") &&
                 Regex.IsMatch(root, @"^[A-Za-z]:\\") &&
                 new DriveInfo(Path.GetPathRoot(root)!).DriveType == DriveType.Fixed, "root-scope");
            NoReparse(root, false);
            CheckInstructions();
            string aSource = Path.Combine(root, "alpha", "Alpha.cs");
            string bSource = Path.Combine(root, "beta", "Beta.cs");
            string aPe = Path.Combine(root, "alpha", "bin", "Release", "net10.0", "FlitzPdbAlpha.dll");
            string aPdb = Path.ChangeExtension(aPe, ".pdb")!;
            string bPe = Path.Combine(root, "beta", "bin", "Release", "net10.0", "FlitzPdbBeta.dll");
            string bPdb = Path.ChangeExtension(bPe, ".pdb")!;
            byte[] asrc = ReadHeld(aSource, 1024 * 1024), bsrc = ReadHeld(bSource, 1024 * 1024);
            byte[] ape = ReadHeld(aPe, ArtifactCap), apdb = ReadHeld(aPdb, ArtifactCap);
            byte[] bpe = ReadHeld(bPe, ArtifactCap), bpdb = ReadHeld(bPdb, ArtifactCap);
            Need(Hex(SHA256.HashData(asrc)) == AlphaSourceSha && Hex(SHA256.HashData(bsrc)) == BetaSourceSha, "source-pin");
            var a = PortablePdbBaseline.Analyze(ape, apdb, One(aSource, asrc));
            var b = PortablePdbBaseline.Analyze(bpe, bpdb, One(bSource, bsrc));
            Need(a.Documents.Length == 1 && b.Documents.Length == 1 &&
                 a.Documents[0].MappedLines.Length > 0 && b.Documents[0].MappedLines.Length > 0 &&
                 a.PeSha256 != b.PeSha256 && a.PdbSha256 != b.PdbSha256, "two-real-maps");
            Need(!a.Documents[0].MappedLines.Contains(4) && !a.Documents[0].MappedLines.Contains(10) &&
                 !b.Documents[0].MappedLines.Contains(4), "comment-hidden-not-mapped");
            Need(a.Documents[0].HiddenPoints + a.HiddenWithoutDocument > 0, "hidden-evidence");
            // Six independently meaningful PE/PDB/source authority refusals.
            Refuse(() => PortablePdbBaseline.Analyze(ape, bpdb, One(aSource, asrc)), "pdb-codeview-id");
            Refuse(() => PortablePdbBaseline.Analyze(bpe, apdb, One(bSource, bsrc)), "pdb-codeview-id");
            Refuse(() => PortablePdbBaseline.Analyze(ape, apdb, One(aSource, Changed(asrc, 0))), "pdb-document-sha");
            Refuse(() => PortablePdbBaseline.Analyze(ape, apdb, One(aSource + ".wrong", asrc)), "pdb-document-name");
            var extra = One(aSource, asrc);
            extra.Add(aSource + ".extra", asrc);
            Refuse(() => PortablePdbBaseline.Analyze(ape, apdb, extra), "pdb-document-count");
            int at = UniqueNeedle(apdb, SHA256.HashData(asrc));
            Refuse(() => PortablePdbBaseline.Analyze(ape, Changed(apdb, at), One(aSource, asrc)), "pdb-checksum");
            // A second original read verifies both input objects and complete
            // source bytes, not any fixture runtime or test execution.
            foreach (var row in new[]{(aSource,asrc),(bSource,bsrc),(aPe,ape),(aPdb,apdb),(bPe,bpe),(bPdb,bpdb)})
                Need(ReadHeld(row.Item1, ArtifactCap).AsSpan().SequenceEqual(row.Item2), "final-input-rejoin");
            var result = new
            {
                schema = "flitz-managed-portable-pdb-baseline-invented-v1",
                compiler_mapped_assemblies = 2,
                fixture_assemblies_executed = 0,
                fixture_assemblies_loaded = 0,
                il_controls = 9,
                authority_refusals = 6,
                a = new { a.PeSha256,a.PdbSha256,a.PdbId,a.MethodDefs,a.MethodsWithPoints,a.MethodsWithoutPoints,
                    a.HiddenWithoutDocument,a.TotalPoints,source_sha256=a.Documents[0].Sha256,
                    mapped=a.Documents[0].MappedLines,visible=a.Documents[0].VisiblePoints,hidden=a.Documents[0].HiddenPoints },
                b = new { b.PeSha256,b.PdbSha256,b.PdbId,b.MethodDefs,b.MethodsWithPoints,b.MethodsWithoutPoints,
                    b.HiddenWithoutDocument,b.TotalPoints,source_sha256=b.Documents[0].Sha256,
                    mapped=b.Documents[0].MappedLines,visible=b.Documents[0].VisiblePoints,hidden=b.Documents[0].HiddenPoints },
                collector_equivalence = false, product = false, provider = false, media = false
            };
            Console.WriteLine(JsonSerializer.Serialize(result));
            return 0;
        }
        catch (Exception e) when (e is InvalidDataException or IOException or BadImageFormatException or
                                  ArgumentException or InvalidOperationException or UnauthorizedAccessException or OverflowException)
        {
            Console.Error.WriteLine("FLITZ_MANAGED_PDB_NEUTRAL_HOLD");
            return 78;
        }
    }
    private const string AlphaSourceSha = "64b296b1325438b033e944c27851a9c8469a51ca99c8802b3a8998f741068c5b";
    private const string BetaSourceSha = "c02bd5dc7227fd8e31f84b93ea3bc9a4827222a2bf76029722997d1f36a180b7";
}
