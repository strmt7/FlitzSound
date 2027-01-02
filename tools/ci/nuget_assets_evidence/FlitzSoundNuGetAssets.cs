// Artifact-only, same-hosted-job NuGet assets evidence. First-party source.
// No restore, package body access, package load, resolver, credentials or upload.
// The fixed trusted hosted job owns the build, inputs and fresh scratch directory;
// these original handle/name checks are not a hostile NT namespace guarantee.
namespace FlitzSoundNuGetCapture
{
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;
using Microsoft.Win32.SafeHandles;

public sealed class FlitzSoundNuGetAssets : IDisposable
{
    internal const int AssetsCap = 16 * 1024 * 1024;
    internal const int ReceiptCap = 2 * 1024 * 1024;
    internal const string Workspace = @"D:\a\FlitzSound\FlitzSound";
    private const string Temp = @"D:\a\_temp";
    internal const string App = Workspace + @"\apps\windows\FlitzSound.App";
    internal const string Project = App + @"\FlitzSound.App.csproj";
    internal const string Obj = App + @"\obj";
    internal const string Assets = Obj + @"\project.assets.json";
    internal const string Tfm = "net8.0-windows10.0.19041.0";
    private const string TfmShort = "net8.0-windows10.0.19041";
    private const string Rid = "win-x64";
    private const string WitnessName = "resolve-package-assets.txt";
    private const string ReceiptName = "receipt.json";
    private const uint ShareRead = 0x1, ShareWrite = 0x2;
    private const uint ReadAttributes = 0x80, ReadData = 0x80000000, WriteData = 0x40000000;
    private const uint CreateNew = 1, OpenExisting = 3, OpenReparse = 0x00200000, BackupSemantics = 0x02000000;
    private const uint Reparse = 0x400, DirectoryBit = 0x10;
    private static readonly UTF8Encoding StrictUtf8 = new UTF8Encoding(false, true);
    private static readonly StringComparer Ord = StringComparer.Ordinal;
    private static readonly StringComparer Fold = StringComparer.OrdinalIgnoreCase;

    [StructLayout(LayoutKind.Sequential)]
    private struct IdInfo { public ulong Volume; public Guid Id; }
    [StructLayout(LayoutKind.Sequential)]
    private struct BasicInfo
    {
        public long Creation, Access, Write, Change;
        public uint Attributes;
    }
    [StructLayout(LayoutKind.Sequential)]
    private struct StandardInfo
    {
        public long Allocation, End;
        public uint Links;
        public byte DeletePending, Directory;
    }

    [DllImport("kernel32.dll", ExactSpelling = true, CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern SafeFileHandle CreateFileW(string path, uint access, uint share,
        IntPtr security, uint creation, uint flags, IntPtr template);
    [DllImport("kernel32.dll", ExactSpelling = true, CharSet = CharSet.Unicode, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool CreateDirectoryW(string path, IntPtr security);
    [DllImport("kernel32.dll", EntryPoint = "GetFileInformationByHandleEx", ExactSpelling = true, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool IdQuery(SafeFileHandle h, int info, out IdInfo result, uint size);
    [DllImport("kernel32.dll", EntryPoint = "GetFileInformationByHandleEx", ExactSpelling = true, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool BasicQuery(SafeFileHandle h, int info, out BasicInfo result, uint size);
    [DllImport("kernel32.dll", EntryPoint = "GetFileInformationByHandleEx", ExactSpelling = true, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool StandardQuery(SafeFileHandle h, int info, out StandardInfo result, uint size);

    private sealed class Mark
    {
        public IdInfo Id;
        public BasicInfo Basic;
        public StandardInfo Standard;
        public bool SameIdentity(Mark other)
        {
            return Id.Volume == other.Id.Volume && Id.Id == other.Id.Id &&
                Basic.Attributes == other.Basic.Attributes &&
                Standard.Directory == other.Standard.Directory &&
                Standard.DeletePending == other.Standard.DeletePending;
        }
        public bool SameFile(Mark other)
        {
            // Access time is deliberately not a source-body identity.
            return SameIdentity(other) && Basic.Creation == other.Basic.Creation &&
                Basic.Write == other.Basic.Write && Basic.Change == other.Basic.Change &&
                Standard.Links == other.Standard.Links && Standard.End == other.Standard.End;
        }
    }

    internal static void Need(bool condition, string label)
    {
        if (!condition) throw new InvalidDataException("FLITZ_NUGET_" + label);
    }

    private static Mark Snapshot(SafeFileHandle h, bool directory)
    {
        IdInfo id;
        BasicInfo basic;
        StandardInfo std = default(StandardInfo);
        Need(h != null && !h.IsInvalid && !h.IsClosed, "HANDLE");
        Need(IdQuery(h, 18, out id, (uint)Marshal.SizeOf<IdInfo>()) &&
             id.Volume != 0 && id.Id != Guid.Empty, "FILE_ID");
        Need(BasicQuery(h, 0, out basic, (uint)Marshal.SizeOf<BasicInfo>()) &&
             StandardQuery(h, 1, out std, (uint)Marshal.SizeOf<StandardInfo>()), "FILE_INFO");
        Need((basic.Attributes & Reparse) == 0 && std.DeletePending == 0 &&
             std.Directory == (directory ? 1 : 0) &&
             ((basic.Attributes & DirectoryBit) != 0) == directory, "FILE_KIND");
        Need(directory || (std.Links == 1 && std.End >= 0), "FILE_LINK");
        return new Mark { Id = id, Basic = basic, Standard = std };
    }

    private static SafeFileHandle Open(string path, bool directory)
    {
        SafeFileHandle h = CreateFileW(path, directory ? ReadAttributes : ReadData | ReadAttributes,
            directory ? ShareRead | ShareWrite : ShareRead, IntPtr.Zero, OpenExisting,
            OpenReparse | (directory ? BackupSemantics : 0), IntPtr.Zero);
        if (h == null || h.IsInvalid)
        {
            if (h != null) h.Dispose();
            throw new InvalidDataException("FLITZ_NUGET_OPEN");
        }
        return h;
    }

    private sealed class Chain : IDisposable
    {
        private readonly List<string> paths = new List<string>();
        private readonly List<SafeFileHandle> handles = new List<SafeFileHandle>();
        private readonly List<Mark> marks = new List<Mark>();
        public Chain(string full)
        {
            Need(full == Path.GetFullPath(full) && full.StartsWith(@"D:\", StringComparison.Ordinal) &&
                 full.Length <= 512, "CHAIN_PATH");
            try
            {
                Add(@"D:\");
                string current = @"D:\";
                foreach (string part in full.Substring(3).Split('\\'))
                {
                    if (part.Length == 0) continue;
                    Need(Regex.IsMatch(part, @"\A[A-Za-z0-9._-]{1,160}\z") &&
                         part != "." && part != ".." && !part.EndsWith(".", StringComparison.Ordinal),
                         "CHAIN_COMPONENT");
                    Rejoin();
                    current = Path.Combine(current, part);
                    Add(current);
                }
                Rejoin();
            }
            catch { Dispose(); throw; }
        }
        private void Add(string path)
        {
            SafeFileHandle h = Open(path, true);
            try
            {
                Mark original = Snapshot(h, true);
                paths.Add(path); handles.Add(h); marks.Add(original);
            }
            catch { h.Dispose(); throw; }
        }
        public void Rejoin()
        {
            for (int i = 0; i < paths.Count; i++)
            {
                Need(marks[i].SameIdentity(Snapshot(handles[i], true)), "DIR_HELD");
                using (SafeFileHandle named = Open(paths[i], true))
                    Need(marks[i].SameIdentity(Snapshot(named, true)), "DIR_NAMED");
            }
        }
        public void Dispose()
        {
            for (int i = handles.Count - 1; i >= 0; i--) handles[i].Dispose();
            handles.Clear(); marks.Clear(); paths.Clear();
        }
    }

    private static byte[] HeldRead(Chain parents, string path, int cap)
    {
        parents.Rejoin();
        Mark original;
        byte[] raw;
        using (SafeFileHandle h = Open(path, false))
        {
            original = Snapshot(h, false);
            Need(original.Standard.End > 0 && original.Standard.End <= cap, "READ_EXTENT");
            using (FileStream stream = new FileStream(h, FileAccess.Read, 65536, false))
            {
                Action same = () =>
                {
                    parents.Rejoin();
                    Need(original.SameFile(Snapshot(h, false)), "READ_HELD");
                    using (SafeFileHandle named = Open(path, false))
                        Need(original.SameFile(Snapshot(named, false)), "READ_NAMED");
                };
                raw = new byte[checked((int)original.Standard.End)];
                int offset = 0;
                while (offset < raw.Length)
                {
                    same();
                    int count = stream.Read(raw, offset, Math.Min(65536, raw.Length - offset));
                    Need(count > 0 && count <= raw.Length - offset, "READ_COUNT");
                    offset += count;
                }
                same();
                Need(stream.ReadByte() == -1, "READ_EOF");
                same();
            }
        }
        parents.Rejoin();
        using (SafeFileHandle named = Open(path, false))
            Need(original.SameFile(Snapshot(named, false)), "READ_POSTCLOSE");
        return raw;
    }

    private static SafeFileHandle WriterNamed(string path)
    {
        SafeFileHandle named = CreateFileW(path, ReadAttributes, ShareRead | ShareWrite,
            IntPtr.Zero, OpenExisting, OpenReparse, IntPtr.Zero);
        if (named == null || named.IsInvalid)
        {
            if (named != null) named.Dispose();
            throw new InvalidDataException("FLITZ_NUGET_WRITE_NAME");
        }
        return named;
    }

    private static void ExclusiveWrite(Chain parents, string path, byte[] raw)
    {
        parents.Rejoin();
        Mark final;
        using (SafeFileHandle h = CreateFileW(path, ReadData | WriteData | ReadAttributes, ShareRead,
            IntPtr.Zero, CreateNew, OpenReparse, IntPtr.Zero))
        {
            Mark birth = Snapshot(h, false);
            Need(birth.Standard.End == 0, "WRITE_BIRTH");
            parents.Rejoin();
            using (SafeFileHandle named = WriterNamed(path))
                Need(birth.SameFile(Snapshot(named, false)), "WRITE_BIRTH_NAME");
            using (FileStream stream = new FileStream(h, FileAccess.ReadWrite, 65536, false))
            {
                stream.Write(raw, 0, raw.Length);
                stream.Flush(true);
                final = Snapshot(h, false);
                Need(birth.SameIdentity(final) && final.Standard.End == raw.Length &&
                     birth.Basic.Creation == final.Basic.Creation, "WRITE_FINAL");
                Action same = () =>
                {
                    parents.Rejoin();
                    Need(final.SameFile(Snapshot(h, false)), "WRITE_HELD");
                    using (SafeFileHandle named = WriterNamed(path))
                        Need(final.SameFile(Snapshot(named, false)), "WRITE_NAMED");
                };
                Need(stream.Seek(0, SeekOrigin.Begin) == 0, "WRITE_SEEK");
                byte[] observed = new byte[raw.Length];
                int offset = 0;
                while (offset < observed.Length)
                {
                    same();
                    int count = stream.Read(observed, offset, Math.Min(65536, observed.Length - offset));
                    Need(count > 0 && count <= observed.Length - offset, "WRITE_READBACK_COUNT");
                    offset += count;
                }
                same();
                Need(stream.ReadByte() == -1 && observed.SequenceEqual(raw), "WRITE_READBACK");
                same();
            }
        }
        parents.Rejoin();
        using (SafeFileHandle named = Open(path, false))
            Need(final.SameFile(Snapshot(named, false)), "WRITE_POSTCLOSE");
    }

    private static string Sha256(byte[] b)
    {
        using (SHA256 h = SHA256.Create())
            return BitConverter.ToString(h.ComputeHash(b)).Replace("-", "").ToLowerInvariant();
    }
    private static string StripOneSlash(string s)
    {
        return s.EndsWith("\\", StringComparison.Ordinal) ? s.Substring(0, s.Length - 1) : s;
    }

    internal static void Witness(byte[] raw)
    {
        Need(raw != null && raw.Length > 0 && raw.Length <= 4096, "WITNESS_EXTENT");
        string text = StrictUtf8.GetString(raw);
        if (text.Length > 0 && text[0] == '\ufeff') text = text.Substring(1);
        // MSBuild WriteLinesToFile on the Windows host writes exact lines.
        Need(text.EndsWith("\r\n", StringComparison.Ordinal), "WITNESS_EOL");
        string[] lines = text.Substring(0, text.Length - 2).Split(new[] { "\r\n" }, StringSplitOptions.None);
        Need(lines.Length == 6 && lines.All(x => x.IndexOfAny(new[] {'\r','\n','\0'}) < 0) &&
             lines[0] == "FLITZ-NUGET-EVIDENCE-V1" && lines[1] == Project &&
             lines[2] == Assets && StripOneSlash(lines[3]) == Obj &&
             lines[4] == Tfm && lines[5] == Rid, "WITNESS_ROLE");
    }

    private static void CompleteJson(JsonElement x, ref int count, int depth)
    {
        Need(++count <= 400000 && depth <= 48, "JSON_BOUND");
        if (x.ValueKind == JsonValueKind.Object)
        {
            HashSet<string> names = new HashSet<string>(Ord);
            foreach (JsonProperty p in x.EnumerateObject())
            {
                Need(p.Name.Length > 0 && p.Name.Length <= 8192 && names.Add(p.Name), "JSON_DUPLICATE");
                CompleteJson(p.Value, ref count, depth + 1);
            }
        }
        else if (x.ValueKind == JsonValueKind.Array)
            foreach (JsonElement value in x.EnumerateArray()) CompleteJson(value, ref count, depth + 1);
        else if (x.ValueKind == JsonValueKind.String)
            Need(x.GetString().Length <= 65536, "JSON_STRING");
    }
    private static JsonElement ObjMember(JsonElement x, string name)
    {
        JsonElement y = default(JsonElement);
        Need(x.ValueKind == JsonValueKind.Object && x.TryGetProperty(name, out y) &&
             y.ValueKind == JsonValueKind.Object, "JSON_OBJECT");
        return y;
    }
    private static string Str(JsonElement x, string name)
    {
        JsonElement y = default(JsonElement);
        Need(x.ValueKind == JsonValueKind.Object && x.TryGetProperty(name, out y) &&
             y.ValueKind == JsonValueKind.String, "JSON_FIELD");
        return y.GetString();
    }
    private static bool IsTfm(string s) { return s == Tfm || s == TfmShort; }
    private static void Framework(JsonElement frame, string key)
    {
        Need(IsTfm(key) && Str(frame, "targetAlias") == Tfm, "TFM_ALIAS");
        JsonElement field;
        if (frame.TryGetProperty("framework", out field))
            Need(field.ValueKind == JsonValueKind.String && IsTfm(field.GetString()), "TFM_FRAMEWORK");
    }
    private static string[] KeyParts(string key)
    {
        string[] parts = key.Split('/');
        Need(parts.Length == 2 && Regex.IsMatch(parts[0], @"\A[A-Za-z0-9][A-Za-z0-9._-]{0,255}\z") &&
             parts[1].Length <= 256 && Regex.IsMatch(parts[1],
                 @"\A(?:0|[1-9][0-9]{0,9})(?:\.(?:0|[1-9][0-9]{0,9})){2,3}(?:-[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*)?(?:\+[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*)?\z"),
             "LIBRARY_KEY");
        return parts;
    }
    private static string PackageDigest(string text)
    {
        Need(text.Length == 88, "PACKAGE_DIGEST");
        byte[] bytes;
        try { bytes = Convert.FromBase64String(text); }
        catch (FormatException) { throw new InvalidDataException("FLITZ_NUGET_PACKAGE_DIGEST"); }
        Need(bytes.Length == 64 && Convert.ToBase64String(bytes) == text, "PACKAGE_DIGEST");
        return text;
    }
    private static SortedDictionary<string, object> Row(params object[] entries)
    {
        SortedDictionary<string, object> r = new SortedDictionary<string, object>(Ord);
        for (int i = 0; i < entries.Length; i += 2) r.Add((string)entries[i], entries[i + 1]);
        return r;
    }

    internal static SortedDictionary<string, object> Parse(byte[] raw)
    {
        Need(raw != null && raw.Length > 0 && raw.Length <= AssetsCap, "ASSETS_EXTENT");
        string text = StrictUtf8.GetString(raw);
        if (text.Length > 0 && text[0] == '\ufeff') text = text.Substring(1);
        using (JsonDocument doc = JsonDocument.Parse(text, new JsonDocumentOptions { MaxDepth = 48 }))
        {
            JsonElement root = doc.RootElement;
            int visited = 0, version = 0;
            CompleteJson(root, ref visited, 0);
            JsonElement v = default(JsonElement);
            Need(root.ValueKind == JsonValueKind.Object && root.TryGetProperty("version", out v) &&
                 v.ValueKind == JsonValueKind.Number && v.TryGetInt32(out version) &&
                 (version == 3 || version == 4), "ASSETS_VERSION");
            List<object> reportedDiagnostics = new List<object>();
            JsonElement logs;
            if (root.TryGetProperty("logs", out logs))
            {
                Need(logs.ValueKind == JsonValueKind.Array && logs.GetArrayLength() <= 1024, "RESTORE_DIAGNOSTICS");
                foreach (JsonElement log in logs.EnumerateArray())
                {
                    string code = Str(log, "code"), level = Str(log, "level");
                    Need(Regex.IsMatch(code, @"\ANU[0-9]{4}\z") &&
                         new[] {"Error", "Warning", "Information", "Minimal", "Verbose", "Debug"}.Contains(level),
                         "RESTORE_DIAGNOSTIC_SHAPE");
                    reportedDiagnostics.Add(Row("code", code, "level", level));
                }
            }
            JsonElement project = ObjMember(root, "project"), restore = ObjMember(project, "restore");
            Need(Str(restore, "projectPath") == Project && Str(restore, "projectUniqueName") == Project &&
                 StripOneSlash(Str(restore, "outputPath")) == Obj && Str(restore, "projectStyle") == "PackageReference",
                 "RESTORE_ROLE");
            JsonElement original = default(JsonElement);
            Need(restore.TryGetProperty("originalTargetFrameworks", out original) &&
                 original.ValueKind == JsonValueKind.Array && original.GetArrayLength() == 1 &&
                 original[0].ValueKind == JsonValueKind.String && original[0].GetString() == Tfm, "RESTORE_TFM");
            JsonProperty[] frameworks = ObjMember(project, "frameworks").EnumerateObject().ToArray();
            JsonProperty[] restoreFrameworks = ObjMember(restore, "frameworks").EnumerateObject().ToArray();
            Need(frameworks.Length == 1 && restoreFrameworks.Length == 1 &&
                 frameworks[0].Name == restoreFrameworks[0].Name, "FRAMEWORK_ROSTER");
            string baseName = frameworks[0].Name;
            Framework(frameworks[0].Value, baseName);
            Framework(restoreFrameworks[0].Value, baseName);
            Need(version != 4 || baseName == Tfm, "V4_ALIAS");
            Need(!ObjMember(restoreFrameworks[0].Value, "projectReferences").EnumerateObject().Any(),
                 "UNEXPECTED_PROJECT_REFERENCE");

            Dictionary<string, string> sourceDirect = new Dictionary<string, string>(Fold)
            {
                {"Microsoft.WindowsAppSDK", "1.6.250108002"},
                {"Microsoft.Windows.SDK.BuildTools", "10.0.22621.756"}
            };
            Dictionary<string, string> declared = new Dictionary<string, string>(Fold);
            foreach (JsonProperty d in ObjMember(frameworks[0].Value, "dependencies").EnumerateObject())
            {
                Need(Regex.IsMatch(d.Name, @"\A[A-Za-z0-9][A-Za-z0-9._-]{0,255}\z") &&
                     declared.Count < 256 && !declared.ContainsKey(d.Name), "DECLARED_ID");
                string constraint = Str(d.Value, "version");
                Need(Regex.IsMatch(constraint, @"\A[A-Za-z0-9.*+, \[\]()\-]{1,256}\z"), "DECLARED_VERSION");
                declared.Add(d.Name, constraint);
            }
            Need(sourceDirect.All(d => declared.ContainsKey(d.Key)), "DECLARED_MISSING");

            Dictionary<string, SortedDictionary<string, object>> libraries =
                new Dictionary<string, SortedDictionary<string, object>>(Ord);
            HashSet<string> foldedLibraries = new HashSet<string>(Fold);
            foreach (JsonProperty lib in ObjMember(root, "libraries").EnumerateObject())
            {
                Need(libraries.Count < 4096 && foldedLibraries.Add(lib.Name), "LIBRARY_ROSTER");
                string[] key = KeyParts(lib.Name);
                string kind = Str(lib.Value, "type");
                // The exact current App has no source project references.
                Need(kind == "package", "UNEXPECTED_LIBRARY_KIND");
                libraries.Add(lib.Name, Row("id", key[0], "version", key[1],
                    "kind", kind, "reportedSha512", PackageDigest(Str(lib.Value, "sha512"))));
            }

            List<SortedDictionary<string, object>> targetRows = new List<SortedDictionary<string, object>>();
            HashSet<string> targetNames = new HashSet<string>(Ord), used = new HashSet<string>(Ord);
            foreach (JsonProperty target in ObjMember(root, "targets").EnumerateObject().OrderBy(x => x.Name, Ord))
            {
                Need(targetNames.Count < 3 && targetNames.Add(target.Name) &&
                     (target.Name == baseName || target.Name == baseName + "/" + Rid ||
                      target.Name == baseName + "/win-arm64"), "TARGET_ROSTER");
                Need(target.Value.ValueKind == JsonValueKind.Object, "TARGET_KIND");
                Dictionary<string, string> ids = new Dictionary<string, string>(Fold);
                Dictionary<string, JsonElement> contents = new Dictionary<string, JsonElement>(Ord);
                foreach (JsonProperty node in target.Value.EnumerateObject())
                {
                    string[] key = KeyParts(node.Name);
                    Need(contents.Count < 4096 && libraries.ContainsKey(node.Name) && !ids.ContainsKey(key[0]), "TARGET_LIBRARY");
                    Need(node.Value.ValueKind == JsonValueKind.Object, "TARGET_LIBRARY_KIND");
                    JsonElement type;
                    if (node.Value.TryGetProperty("type", out type))
                        Need(type.ValueKind == JsonValueKind.String && type.GetString() == "package", "TARGET_TYPE");
                    ids.Add(key[0], node.Name); contents.Add(node.Name, node.Value); used.Add(node.Name);
                }
                bool selected = target.Name == baseName + "/" + Rid;
                Need(ids.Count > 0 && sourceDirect.All(x => ids.ContainsKey(x.Key)), "TARGET_DIRECT");
                List<object> nodes = new List<object>();
                int edges = 0;
                foreach (string key in contents.Keys.OrderBy(x => x, Ord))
                {
                    SortedDictionary<string, object> lib = libraries[key];
                    List<object> dependencies = new List<object>();
                    JsonElement deps;
                    if (contents[key].TryGetProperty("dependencies", out deps))
                    {
                        Need(deps.ValueKind == JsonValueKind.Object, "TARGET_DEPENDENCIES");
                        HashSet<string> seen = new HashSet<string>(Fold);
                        foreach (JsonProperty dep in deps.EnumerateObject().OrderBy(x => x.Name, Ord))
                        {
                            Need(++edges <= 32768 && seen.Add(dep.Name) && ids.ContainsKey(dep.Name) &&
                                 dep.Value.ValueKind == JsonValueKind.String, "TARGET_EDGE");
                            string constraint = dep.Value.GetString();
                            Need(Regex.IsMatch(constraint, @"\A[A-Za-z0-9.*+, \[\]()\-]{1,256}\z"), "TARGET_CONSTRAINT");
                            dependencies.Add(Row("to", ids[dep.Name], "declaredConstraint", constraint));
                        }
                    }
                    nodes.Add(Row("key", key, "id", lib["id"], "version", lib["version"],
                        "kind", lib["kind"], "reportedSha512", lib["reportedSha512"],
                        "dependencies", dependencies));
                }
                List<object> direct = new List<object>();
                foreach (string id in declared.Keys.OrderBy(x => x, Ord))
                {
                    // Not every restored implicit declaration necessarily has a
                    // package node in each RID. Record absence, never invent one.
                    string resolved = ids.ContainsKey(id) ? ids[id] : null;
                    string sourceRequested = sourceDirect.ContainsKey(id) ? sourceDirect[id] : null;
                    direct.Add(Row("id", id, "declaredConstraint", declared[id],
                        "sourceDeclared", sourceRequested != null, "sourceRequestedVersion", sourceRequested,
                        "resolvedKey", resolved, "resolvedExactSourceRequest",
                        sourceRequested == null || resolved == null ? (object)null :
                            KeyParts(resolved)[1] == sourceRequested));
                }
                targetRows.Add(Row("target", target.Name,
                    "scope", selected ? "WITNESSED_X64_BUILD_TARGET" : "RESTORED_NOT_WITNESSED_BUILT",
                    "packages", nodes, "directDeclarations", direct, "edges", edges));
            }
            Need(targetNames.Contains(baseName) && targetNames.Contains(baseName + "/" + Rid) &&
                 used.SetEquals(libraries.Keys), "TARGET_COMPLETE");
            return Row("assetsFormat", version, "targetFrameworkAlias", Tfm, "selectedTarget", baseName + "/" + Rid,
                "targets", targetRows, "packageLibraryCount", libraries.Count,
                "restoreDiagnosticCodesReportedOnly", reportedDiagnostics,
                "packageDigestsAreRestoreReportedNotVerified", true,
                "frameworkSdkRuntimeAndNonNuGetClosureAssessed", false,
                "completeInstalledOrPackagedFilesAssessed", false,
                "packageBodiesRead", false, "supplierRightsAssessed", false,
                "vulnerabilityScan", false, "providerCoverage", false);
        }
    }

    private readonly string stagePath;
    private readonly Chain stageParents;
    private readonly string head, run, attempt;
    public string WitnessPath { get { return Path.Combine(stagePath, WitnessName); } }
    private bool finished;

    private FlitzSoundNuGetAssets(string workspace, string temp, string sha, string runId, string runAttempt)
    {
        Need(RuntimeInformation.IsOSPlatform(OSPlatform.Windows) && RuntimeInformation.ProcessArchitecture == Architecture.X64,
             "HOST_PROFILE");
        Need(workspace == Workspace && temp == Temp && Regex.IsMatch(sha, @"\A[0-9a-f]{40}\z") &&
             sha != new string('0', 40) && Regex.IsMatch(runId, @"\A[1-9][0-9]{0,19}\z") &&
             Regex.IsMatch(runAttempt, @"\A[1-9][0-9]{0,5}\z"), "EVENT_PROFILE");
        DriveInfo drive = new DriveInfo(@"D:\");
        Need(drive.IsReady && drive.DriveType == DriveType.Fixed && drive.DriveFormat == "NTFS", "LOCAL_NTFS");
        head = sha; run = runId; attempt = runAttempt;
        stagePath = Path.Combine(Temp, "flitz-sound-nuget-evidence-" + run + "-" + attempt);
        using (Chain parent = new Chain(Temp))
        {
            parent.Rejoin();
            Need(CreateDirectoryW(stagePath, IntPtr.Zero), "STAGE_FRESH");
            parent.Rejoin();
            stageParents = new Chain(stagePath);
        }
        try { StageNames(); }
        catch { stageParents.Dispose(); throw; }
    }
    public static FlitzSoundNuGetAssets Begin(string workspace, string temp, string sha, string runId, string runAttempt)
    {
        return new FlitzSoundNuGetAssets(workspace, temp, sha, runId, runAttempt);
    }
    private void StageNames(params string[] names)
    {
        stageParents.Rejoin();
        HashSet<string> expected = new HashSet<string>(names, Ord), got = new HashSet<string>(Ord);
        foreach (string path in System.IO.Directory.EnumerateFileSystemEntries(stagePath))
        {
            string name = Path.GetFileName(path);
            Need(got.Count < expected.Count && expected.Contains(name) && got.Add(name), "STAGE_ROSTER");
        }
        Need(got.SetEquals(expected), "STAGE_ROSTER");
        stageParents.Rejoin();
    }
    public string Finish()
    {
        Need(!finished, "REPEAT");
        StageNames(WitnessName);
        byte[] witness = HeldRead(stageParents, WitnessPath, 4096);
        Witness(witness);
        byte[] assets;
        using (Chain input = new Chain(Obj)) assets = HeldRead(input, Assets, AssetsCap);
        SortedDictionary<string, object> graph = Parse(assets);
        byte[] receipt = StrictUtf8.GetBytes(JsonSerializer.Serialize(Row(
            "schema", "flitz-sound-same-job-nuget-assets-evidence-v1",
            "repository", "strmt7/FlitzSound", "repositoryId", "1496313846",
            "head", head, "run", run, "attempt", attempt, "job", "app-windows",
            "existingRestoreOnly", true, "sameBuildResolvePackageAssetsWitness", true,
            "assetReadAfterExistingBuild", true, "assetBytesAtResolveTargetProved", false,
            "assetRole", "apps/windows/FlitzSound.App/obj/project.assets.json",
            "assetsExtent", assets.Length, "assetsSHA256", Sha256(assets),
            "witnessExtent", witness.Length, "witnessSHA256", Sha256(witness),
            "graph", graph)) + "\n");
        Need(receipt.Length > 0 && receipt.Length <= ReceiptCap, "RECEIPT_CAP");
        // Fresh fixed output role. The raw witness and assets are never an artifact.
        StageNames(WitnessName);
        string output = Path.Combine(stagePath, ReceiptName);
        ExclusiveWrite(stageParents, output, receipt);
        StageNames(WitnessName, ReceiptName);
        StageNames(WitnessName, ReceiptName);
        finished = true;
        return Sha256(receipt);
    }
    public void Dispose() { if (stageParents != null) stageParents.Dispose(); }
}
}
