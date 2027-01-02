// First-party invented data controls. No file, restore, package or network I/O.
namespace FlitzSoundNuGetCapture
{
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.Json;

public static class FlitzSoundNuGetAssetsControls
{
    private const string AppSdk = "Microsoft.WindowsAppSDK";
    private const string AppSdkVersion = "1.6.250108002";
    private const string BuildTools = "Microsoft.Windows.SDK.BuildTools";
    private const string ToolsVersion = "10.0.22621.756";
    private const string Helper = "Example.Helper";
    private const string HelperVersion = "2.0.0";
    private static readonly UTF8Encoding Utf8 = new UTF8Encoding(false, true);

    private static Dictionary<string, object> D(params object[] entries)
    {
        Dictionary<string, object> d = new Dictionary<string, object>(StringComparer.Ordinal);
        for (int i = 0; i < entries.Length; i += 2) d.Add((string)entries[i], entries[i + 1]);
        return d;
    }
    private static Dictionary<string, object> M(object x) { return (Dictionary<string, object>)x; }
    private static string Digest(byte b)
    {
        return Convert.ToBase64String(Enumerable.Repeat(b, 64).ToArray());
    }
    private static Dictionary<string, object> Target(string resolvedApp)
    {
        return D(AppSdk + "/" + resolvedApp, D("type", "package", "dependencies", D("example.helper", "[2.0.0, )")),
            BuildTools + "/" + ToolsVersion, D("type", "package"),
            Helper + "/" + HelperVersion, D()); // the upstream target type field may be absent
    }
    private static string Base(int version)
    {
        return version == 4 ? FlitzSoundNuGetAssets.Tfm : "net8.0-windows10.0.19041";
    }
    private static Dictionary<string, object> Fixture(int version, string resolvedApp = AppSdkVersion)
    {
        string tfm = Base(version);
        return D("version", version,
            "project", D("restore", D("projectPath", FlitzSoundNuGetAssets.Project,
                "projectUniqueName", FlitzSoundNuGetAssets.Project, "outputPath", FlitzSoundNuGetAssets.Obj + "\\",
                "projectStyle", "PackageReference", "originalTargetFrameworks", new[] {FlitzSoundNuGetAssets.Tfm},
                "frameworks", D(tfm, D("targetAlias", FlitzSoundNuGetAssets.Tfm,
                    "framework", "net8.0-windows10.0.19041", "projectReferences", D())),
                "sources", D("https://private-not-for-output.invalid/api", D())),
                "frameworks", D(tfm, D("targetAlias", FlitzSoundNuGetAssets.Tfm,
                    "framework", "net8.0-windows10.0.19041",
                    "dependencies", D(AppSdk, D("target", "Package", "version", "[" + AppSdkVersion + ", )"),
                        BuildTools, D("target", "Package", "version", "[" + ToolsVersion + ", )"))))),
            "libraries", D(AppSdk + "/" + resolvedApp, D("type", "package", "sha512", Digest(1)),
                BuildTools + "/" + ToolsVersion, D("type", "package", "sha512", Digest(2)),
                Helper + "/" + HelperVersion, D("type", "package", "sha512", Digest(3), "path", "private/local/path")),
            "targets", D(tfm, Target(resolvedApp), tfm + "/win-x64", Target(resolvedApp),
                tfm + "/win-arm64", Target(resolvedApp)),
            "packageFolders", D(@"C:\private-not-for-output\cache\", D()), "logs", new[]
            {
                D("code", "NU1903", "level", "Warning", "message", "private-source-message-not-for-output")
            });
    }
    private static byte[] Raw(Dictionary<string, object> x) { return Utf8.GetBytes(JsonSerializer.Serialize(x)); }
    private static void Good(bool ok) { FlitzSoundNuGetAssets.Need(ok, "CONTROL"); }
    private static void Refuses(Action f, string label)
    {
        try { f(); }
        catch (InvalidDataException ex)
        {
            Good(ex.Message == "FLITZ_NUGET_" + label);
            return;
        }
        throw new InvalidDataException("FLITZ_NUGET_CONTROL_FALSE_ACCEPT");
    }
    private static Dictionary<string, object> Restore(Dictionary<string, object> root)
    {
        return M(M(root["project"])["restore"]);
    }
    private static Dictionary<string, object> Declarations(Dictionary<string, object> root, int v)
    {
        return M(M(M(M(root["project"])["frameworks"])[Base(v)])["dependencies"]);
    }
    private static Dictionary<string, object> X64(Dictionary<string, object> root, int v)
    {
        return M(M(root["targets"])[Base(v) + "/win-x64"]);
    }
    private static SortedDictionary<string, object> X64Row(SortedDictionary<string, object> result, int v)
    {
        return ((List<SortedDictionary<string, object>>)result["targets"]).Single(x =>
            (string)x["target"] == Base(v) + "/win-x64");
    }

    private static void CompleteBothFormats()
    {
        foreach (int v in new[] {3, 4})
        {
            SortedDictionary<string, object> x = FlitzSoundNuGetAssets.Parse(Raw(Fixture(v)));
            Good((int)x["assetsFormat"] == v && (int)x["packageLibraryCount"] == 3 &&
                 (string)x["selectedTarget"] == Base(v) + "/win-x64");
            List<SortedDictionary<string, object>> rows = (List<SortedDictionary<string, object>>)x["targets"];
            Good(rows.Count == 3 && rows.Count(r => (string)r["scope"] == "WITNESSED_X64_BUILD_TARGET") == 1 &&
                 rows.Count(r => (string)r["scope"] == "RESTORED_NOT_WITNESSED_BUILT") == 2);
            SortedDictionary<string, object> r64 = X64Row(x, v);
            Good((int)r64["edges"] == 1);
            SortedDictionary<string, object> app = ((List<object>)r64["packages"])
                .Cast<SortedDictionary<string, object>>().Single(k => (string)k["id"] == AppSdk);
            Good((string)app["reportedSha512"] == Digest(1) &&
                 (string)((List<object>)app["dependencies"]).Cast<SortedDictionary<string, object>>().Single()["to"]
                    == Helper + "/" + HelperVersion);
            Good(((List<object>)r64["directDeclarations"]).Cast<SortedDictionary<string, object>>()
                .All(d => (bool)d["resolvedExactSourceRequest"]));
            string rendered = JsonSerializer.Serialize(x);
            Good(!rendered.Contains("private-not-for-output") && !rendered.Contains("private-source-message") &&
                 !rendered.Contains("private/local/path") && !rendered.Contains(FlitzSoundNuGetAssets.Workspace) &&
                 rendered.Contains("NU1903") && rendered.Contains("Warning"));
            Good((bool)x["packageDigestsAreRestoreReportedNotVerified"] &&
                 !(bool)x["packageBodiesRead"] && !(bool)x["vulnerabilityScan"]);
        }
    }

    private static void ActualVersionDriftReportedNotHidden()
    {
        const string changed = "1.6.250108003";
        SortedDictionary<string, object> x = X64Row(FlitzSoundNuGetAssets.Parse(Raw(Fixture(4, changed))), 4);
        SortedDictionary<string, object> d = ((List<object>)x["directDeclarations"])
            .Cast<SortedDictionary<string, object>>().Single(z => (string)z["id"] == AppSdk);
        Good((string)d["sourceRequestedVersion"] == AppSdkVersion &&
             (string)d["resolvedKey"] == AppSdk + "/" + changed && !(bool)d["resolvedExactSourceRequest"]);
    }

    private static void WitnessExact()
    {
        string good = string.Join("\r\n", new[] {"FLITZ-NUGET-EVIDENCE-V1", FlitzSoundNuGetAssets.Project,
            FlitzSoundNuGetAssets.Assets, FlitzSoundNuGetAssets.Obj + "\\", FlitzSoundNuGetAssets.Tfm, "win-x64"}) + "\r\n";
        FlitzSoundNuGetAssets.Witness(Utf8.GetBytes(good));
        FlitzSoundNuGetAssets.Witness(new byte[] {0xef, 0xbb, 0xbf}.Concat(Utf8.GetBytes(good)).ToArray());
        Refuses(() => FlitzSoundNuGetAssets.Witness(Utf8.GetBytes(good + good)), "WITNESS_ROLE");
        Refuses(() => FlitzSoundNuGetAssets.Witness(Utf8.GetBytes(good.Replace("win-x64", "win-arm64"))), "WITNESS_ROLE");
        Refuses(() => FlitzSoundNuGetAssets.Witness(Utf8.GetBytes(good.Replace(FlitzSoundNuGetAssets.Assets, "obj\\project.assets.json"))), "WITNESS_ROLE");
        Refuses(() => FlitzSoundNuGetAssets.Witness(Utf8.GetBytes(good.Replace("\r\n", "\n"))), "WITNESS_EOL");
    }

    private static void DuplicateJson()
    {
        string raw = Utf8.GetString(Raw(Fixture(4)));
        Refuses(() => FlitzSoundNuGetAssets.Parse(Utf8.GetBytes("{\"version\":4," + raw.Substring(1))), "JSON_DUPLICATE");
        Refuses(() => FlitzSoundNuGetAssets.Parse(Utf8.GetBytes(raw.Replace("\"sha512\":", "\"type\":\"package\",\"sha512\":"))), "JSON_DUPLICATE");
    }
    private static void UnsupportedAssetsVersion()
    {
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(Fixture(5))), "ASSETS_VERSION");
    }
    private static void WrongRestoreRole()
    {
        var x = Fixture(4); Restore(x)["projectPath"] = @"D:\different\FlitzSound.App.csproj";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "RESTORE_ROLE");
        x = Fixture(4); Restore(x)["outputPath"] = @"D:\different\obj\";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "RESTORE_ROLE");
    }
    private static void WrongFrameworkAlias()
    {
        var x = Fixture(4);
        M(M(M(x["project"])["frameworks"])[Base(4)])["targetAlias"] = "net9.0";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TFM_ALIAS");
    }
    private static void MissingOrForeignTarget()
    {
        var x = Fixture(4); M(x["targets"]).Remove(Base(4) + "/win-x64");
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_COMPLETE");
        x = Fixture(4); M(x["targets"]).Remove(Base(4) + "/win-arm64");
        M(x["targets"]).Add(Base(4) + "/win-x86", Target(AppSdkVersion));
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_ROSTER");
    }
    private static void MissingSourceDeclaration()
    {
        var x = Fixture(4); Declarations(x, 4).Remove(AppSdk);
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "DECLARED_MISSING");
    }
    private static void UnknownOrDuplicateEdge()
    {
        var x = Fixture(4);
        M(M(X64(x, 4)[AppSdk + "/" + AppSdkVersion])["dependencies"]).Add("Example.Absent", "1.0.0");
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_EDGE");
        x = Fixture(4);
        M(M(X64(x, 4)[AppSdk + "/" + AppSdkVersion])["dependencies"]).Add("Example.Helper", "2.0.0");
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_EDGE");
    }
    private static void DuplicateLibraryIdentity()
    {
        var x = Fixture(4); M(x["libraries"]).Add("example.helper/" + HelperVersion, D("type", "package", "sha512", Digest(4)));
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "LIBRARY_ROSTER");
    }
    private static void UnmappedLibrary()
    {
        var x = Fixture(4); M(x["libraries"]).Add("Example.Unmapped/1.0.0", D("type", "package", "sha512", Digest(4)));
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_COMPLETE");
    }
    private static void MissingOrWrongDigest()
    {
        var x = Fixture(4); M(M(x["libraries"])[Helper + "/" + HelperVersion]).Remove("sha512");
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "JSON_FIELD");
        x = Fixture(4); M(M(x["libraries"])[Helper + "/" + HelperVersion])["sha512"] = "not-a-digest";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "PACKAGE_DIGEST");
        x = Fixture(4); M(M(x["libraries"])[Helper + "/" + HelperVersion])["sha512"] = new string('!', 88);
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "PACKAGE_DIGEST");
    }
    private static void UnexpectedProject()
    {
        var x = Fixture(4);
        M(M(M(Restore(x)["frameworks"])[Base(4)])["projectReferences"]).Add("foreign", D());
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "UNEXPECTED_PROJECT_REFERENCE");
        x = Fixture(4); M(M(x["libraries"])[Helper + "/" + HelperVersion])["type"] = "project";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "UNEXPECTED_LIBRARY_KIND");
    }
    private static void TargetTypeDrift()
    {
        var x = Fixture(4); M(X64(x, 4)[Helper + "/" + HelperVersion])["type"] = "project";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_TYPE");
    }
    private static void InvalidConstraintNoPathLeak()
    {
        var x = Fixture(4);
        M(M(X64(x, 4)[AppSdk + "/" + AppSdkVersion])["dependencies"])["example.helper"] = "https://private.invalid";
        Refuses(() => FlitzSoundNuGetAssets.Parse(Raw(x)), "TARGET_CONSTRAINT");
    }
    private static void AssetsByteCap()
    {
        Refuses(() => FlitzSoundNuGetAssets.Parse(Array.Empty<byte>()), "ASSETS_EXTENT");
        Refuses(() => FlitzSoundNuGetAssets.Parse(new byte[FlitzSoundNuGetAssets.AssetsCap + 1]), "ASSETS_EXTENT");
    }
    public static int Run()
    {
        Action[] tests = {CompleteBothFormats, ActualVersionDriftReportedNotHidden, WitnessExact,
            DuplicateJson, UnsupportedAssetsVersion, WrongRestoreRole, WrongFrameworkAlias,
            MissingOrForeignTarget, MissingSourceDeclaration, UnknownOrDuplicateEdge, DuplicateLibraryIdentity,
            UnmappedLibrary, MissingOrWrongDigest, UnexpectedProject, TargetTypeDrift,
            InvalidConstraintNoPathLeak, AssetsByteCap};
        foreach (Action test in tests) test();
        Good(tests.Length == 17);
        return tests.Length;
    }
}
}
