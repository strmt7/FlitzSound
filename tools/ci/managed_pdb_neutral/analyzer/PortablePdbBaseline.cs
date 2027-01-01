// Private package-free portable-PDB study. No target assembly load or execution.
// This is an IL/sequence-point line baseline, not a Coverlet collector report.
using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.Collections.Immutable;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Reflection.Emit;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Security.Cryptography;
using System.Text;

internal static class PortablePdbBaseline
{
    private const int FileCap = 16 * 1024 * 1024;
    private const int SourceCap = 1 * 1024 * 1024;
    private const int IlCap = 4 * 1024 * 1024;
    private const int MethodCap = 65536;
    private const int DocumentCap = 64;
    private const int PointsCap = 1 << 20;
    private const int AggregateIlCap = 32 * 1024 * 1024;
    private const int AggregateSourceCap = 16 * 1024 * 1024;
    private const int LineVisitCap = 1 << 20;
    private static readonly UTF8Encoding Utf8 = new(false, true);
    private static readonly Guid Sha256Document = new("8829d00f-11b8-4213-878b-770e8597ac16");
    private static readonly Dictionary<ushort, OpCode> OpCodesByValue =
        typeof(OpCodes).GetFields(BindingFlags.Public | BindingFlags.Static)
            .Where(f => f.FieldType == typeof(OpCode))
            .Select(f => (OpCode)f.GetValue(null)!)
            .GroupBy(o => unchecked((ushort)o.Value))
            .ToDictionary(g => g.Key, g => g.First());

    internal sealed record Row(string Name, string Sha256, int PhysicalLines,
                               int[] MappedLines, int VisiblePoints, int HiddenPoints);
    internal sealed record Evidence(string PeSha256, string PdbSha256, string PdbId,
        int MethodDefs, int MethodsWithPoints, int MethodsWithoutPoints,
        int HiddenWithoutDocument, int TotalPoints, Row[] Documents);

    private sealed class DocumentState
    {
        internal readonly string Name;
        internal readonly string Sha;
        internal readonly string[] Lines;
        internal readonly HashSet<int> Mapped = new();
        internal int Visible;
        internal int Hidden;
        internal DocumentState(string name, byte[] body)
        {
            Need(body.Length > 0 && body.Length <= SourceCap, "source-extent");
            Name = name;
            Sha = Hex(SHA256.HashData(body));
            string text = Utf8.GetString(body);
            Need(!text.StartsWith('\uFEFF') && !text.Contains('\0'), "source-encoding");
            text = text.Replace("\r\n", "\n", StringComparison.Ordinal);
            Need(!text.Contains('\r') && text.EndsWith('\n'), "source-framing");
            Lines = text[..^1].Split('\n');
            Need(Lines.Length > 0 && Lines.Length <= 65536, "source-line-cap");
        }
    }

    private static void Need(bool condition, string code)
    {
        if (!condition) throw new InvalidDataException(code);
    }
    private static string Hex(byte[] value) => Convert.ToHexString(value).ToLowerInvariant();

    // Decode operand extents from BCL opcode metadata only. An instruction
    // offset is accepted only when it names the actual start in this IL body.
    // This does not claim branch-target or IL semantic verification.
    internal static HashSet<int> InstructionStarts(byte[] il)
    {
        Need(il.Length > 0 && il.Length <= IlCap, "il-extent");
        var starts = new HashSet<int>();
        int i = 0;
        while (i < il.Length)
        {
            Need(starts.Add(i), "il-duplicate");
            int op = il[i++];
            if (op == 0xfe)
            {
                Need(i < il.Length, "il-opcode-tail");
                op = (op << 8) | il[i++];
            }
            Need(OpCodesByValue.TryGetValue((ushort)op, out OpCode instruction) &&
                 instruction.OpCodeType != OpCodeType.Nternal, "il-opcode");
            int count;
            switch (instruction.OperandType)
            {
                case OperandType.InlineNone: count = 0; break;
                case OperandType.ShortInlineBrTarget:
                case OperandType.ShortInlineI:
                case OperandType.ShortInlineVar: count = 1; break;
                case OperandType.InlineVar: count = 2; break;
                case OperandType.InlineBrTarget:
                case OperandType.InlineField:
                case OperandType.InlineI:
                case OperandType.InlineMethod:
                case OperandType.InlineSig:
                case OperandType.InlineString:
                case OperandType.InlineTok:
                case OperandType.InlineType:
                case OperandType.ShortInlineR: count = 4; break;
                case OperandType.InlineI8:
                case OperandType.InlineR: count = 8; break;
                case OperandType.InlineSwitch:
                    Need(il.Length - i >= 4, "il-switch-head");
                    int targets = BinaryPrimitives.ReadInt32LittleEndian(il.AsSpan(i, 4));
                    Need(targets >= 0 && targets <= (il.Length - i - 4) / 4, "il-switch-tail");
                    count = checked(4 + 4 * targets);
                    break;
                default: throw new InvalidDataException("il-operand");
            }
            Need(count >= 0 && count <= il.Length - i, "il-operand-tail");
            i += count;
        }
        Need(i == il.Length, "il-final-extent");
        return starts;
    }

    // The source-name dictionary is caller authority, not a file locator.
    // Raw source and compiler objects are supplied from a separate held owner.
    // No SourceLink lookup, no opening a document path, no assembly execution.
    internal static Evidence Analyze(byte[] peBytes, byte[] pdbBytes,
                                      IReadOnlyDictionary<string, byte[]> sourceBodies)
    {
        Need(peBytes.Length > 0 && peBytes.Length <= FileCap &&
             pdbBytes.Length > 0 && pdbBytes.Length <= FileCap, "artifact-extent");
        Need(sourceBodies.Count > 0 && sourceBodies.Count <= DocumentCap, "source-roster");
        var expected = new Dictionary<string, DocumentState>(StringComparer.Ordinal);
        long sourceBytes = 0;
        foreach (var item in sourceBodies)
        {
            sourceBytes += item.Value.Length;
            Need(sourceBytes <= AggregateSourceCap, "source-aggregate-cap");
            Need(item.Key.Length is > 0 and <= 4096 &&
                 !item.Key.Any(char.IsControl), "source-name");
            Need(expected.TryAdd(item.Key, new DocumentState(item.Key, item.Value)), "source-duplicate");
        }
        using var peStream = new MemoryStream(peBytes, false);
        using var pe = new PEReader(peStream, PEStreamOptions.LeaveOpen);
        Need(pe.HasMetadata && pe.PEHeaders.CorHeader is not null, "managed-pe");
        var entries = pe.ReadDebugDirectory();
        var cvRows = entries.Where(x => x.Type == DebugDirectoryEntryType.CodeView).ToArray();
        var sums = entries.Where(x => x.Type == DebugDirectoryEntryType.PdbChecksum).ToArray();
        var reproducible = entries.Where(x => x.Type == DebugDirectoryEntryType.Reproducible).ToArray();
        Need(entries.Length == 3 && cvRows.Length == 1 && sums.Length == 1 &&
             reproducible.Length == 1 && reproducible[0].DataSize == 0, "debug-roster");
        Need(cvRows[0].IsPortableCodeView, "portable-codeview");
        var cv = pe.ReadCodeViewDebugDirectoryData(cvRows[0]);
        var sum = pe.ReadPdbChecksumDebugDirectoryData(sums[0]);
        Need(cv.Age == 1 && sum.AlgorithmName == "SHA256" && sum.Checksum.Length == 32, "checksum-kind");
        using var pdbStream = new MemoryStream(pdbBytes, false);
        using var provider = MetadataReaderProvider.FromPortablePdbStream(
            pdbStream, MetadataStreamOptions.LeaveOpen);
        var pdb = provider.GetMetadataReader();
        var header = pdb.DebugMetadataHeader;
        Need(header is not null, "pdb-header");
        var h = header!;
        Need(h.Id.Length == 20 && h.IdStartOffset >= 0 &&
             h.IdStartOffset <= pdbBytes.Length - 20 &&
             pdbBytes.AsSpan(h.IdStartOffset, 20).SequenceEqual(h.Id.AsSpan()), "pdb-id-extent");
        var id = new BlobContentId(h.Id);
        Need(!id.IsDefault && cv.Guid == id.Guid && cvRows[0].Stamp == id.Stamp, "pdb-codeview-id");
        byte[] zeroed = (byte[])pdbBytes.Clone();
        zeroed.AsSpan(h.IdStartOffset, 20).Clear();
        byte[] digest = SHA256.HashData(zeroed);
        Need(digest.AsSpan().SequenceEqual(sum.Checksum.AsSpan()) &&
             BlobContentId.FromHash(digest) == id, "pdb-checksum");
        // Document checksums are independent of PE/PDB identity.
        var docs = new Dictionary<DocumentHandle, DocumentState>();
        var seen = new HashSet<string>(StringComparer.Ordinal);
        Need(pdb.Documents.Count == expected.Count && pdb.Documents.Count <= DocumentCap, "pdb-document-count");
        foreach (var dh in pdb.Documents)
        {
            var d = pdb.GetDocument(dh);
            string name = pdb.GetString(d.Name);
            Need(expected.TryGetValue(name, out DocumentState? source) && seen.Add(name), "pdb-document-name");
            Need(!d.HashAlgorithm.IsNil && pdb.GetGuid(d.HashAlgorithm) == Sha256Document &&
                 !d.Hash.IsNil && Hex(pdb.GetBlobBytes(d.Hash)) == source!.Sha, "pdb-document-sha");
            Need(docs.TryAdd(dh, source!), "pdb-document-duplicate");
        }
        Need(seen.SetEquals(expected.Keys), "pdb-document-roster");

        var md = pe.GetMetadataReader();
        int methods = md.GetTableRowCount(TableIndex.MethodDef);
        Need(methods > 0 && methods <= MethodCap &&
             pdb.GetTableRowCount(TableIndex.MethodDebugInformation) == methods, "method-roster");
        int withPoints = 0, without = 0, hiddenAnonymous = 0, points = 0;
        long ilBytes = 0, lineVisits = 0;
        foreach (var mh in md.MethodDefinitions)
        {
            int row = MetadataTokens.GetRowNumber(mh);
            Need(row > 0 && row <= methods, "method-row");
            var mi = md.GetMethodDefinition(mh);
            var di = pdb.GetMethodDebugInformation(MetadataTokens.MethodDebugInformationHandle(row));
            if (di.SequencePointsBlob.IsNil)
            {
                without++;
                continue;
            }
            Need(mi.RelativeVirtualAddress != 0, "method-il-missing");
            byte[]? il = pe.GetMethodBody(mi.RelativeVirtualAddress).GetILBytes();
            Need(il is not null, "method-il-null");
            ilBytes += il!.Length;
            Need(ilBytes <= AggregateIlCap, "il-aggregate-cap");
            var starts = InstructionStarts(il!);
            int last = -1;
            int local = 0;
            foreach (var sp in di.GetSequencePoints())
            {
                Need(++points <= PointsCap && sp.Offset > last && starts.Contains(sp.Offset), "sequence-offset");
                last = sp.Offset;
                local++;
                var dh = sp.Document.IsNil ? di.Document : sp.Document;
                if (sp.IsHidden && dh.IsNil)
                {
                    hiddenAnonymous++;
                    continue;
                }
                Need(!dh.IsNil, "sequence-document-nil");
                Need(docs.TryGetValue(dh, out DocumentState? document), "sequence-document");
                var d = document!;
                if (sp.IsHidden)
                {
                    d.Hidden++;
                    continue;
                }
                Need(sp.StartLine >= 1 && sp.EndLine >= sp.StartLine &&
                     sp.EndLine <= d.Lines.Length && sp.StartColumn >= 1 && sp.EndColumn >= 1 &&
                     sp.StartColumn <= d.Lines[sp.StartLine - 1].Length + 1 &&
                     sp.EndColumn <= d.Lines[sp.EndLine - 1].Length + 1 &&
                     (sp.EndLine != sp.StartLine || sp.EndColumn > sp.StartColumn), "sequence-source-range");
                lineVisits += (long)sp.EndLine - sp.StartLine + 1;
                Need(lineVisits <= LineVisitCap, "sequence-line-aggregate-cap");
                d.Visible++;
                for (int line = sp.StartLine; line <= sp.EndLine; line++)
                    d.Mapped.Add(line);
            }
            if (local == 0) without++;
            else withPoints++;
        }
        Need(withPoints + without == methods && points > 0 &&
             expected.Values.Sum(d => d.Visible + d.Hidden) + hiddenAnonymous == points &&
             expected.Values.Any(d => d.Mapped.Count > 0), "method-final-join");
        var rows = expected.Values.OrderBy(d => d.Name, StringComparer.Ordinal)
            .Select(d => new Row(d.Name, d.Sha, d.Lines.Length,
                                 d.Mapped.OrderBy(x => x).ToArray(), d.Visible, d.Hidden)).ToArray();
        return new Evidence(Hex(SHA256.HashData(peBytes)), Hex(SHA256.HashData(pdbBytes)),
            Hex(h.Id.ToArray()), methods, withPoints, without, hiddenAnonymous, points, rows);
    }
}
