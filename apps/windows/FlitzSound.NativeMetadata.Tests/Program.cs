// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2027 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
// Windows managed P/Invoke qualification only; no WinUI, audio or device.
using System;
using System.Buffers.Binary;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using FlitzSound.App;

internal static class Program
{
    private sealed class Gate : Exception
    {
        internal readonly string Id;
        internal Gate(string id) { Id = id; }
    }

    private static void Require(bool ok, string id)
    {
        if (!ok) throw new Gate(id);
    }

    private static byte[] Header(params byte[][] tags)
    {
        const int prefix = 86;
        int length = prefix;
        if (tags.Length != 0)
        {
            length = checked(length + 12);
            foreach (byte[] tag in tags)
                length = checked(length + 4 + tag.Length);
        }
        Require(length <= 65536 && tags.Length <= 2048, "fixture-bounds");
        byte[] b = new byte[length];
        byte[] magic = {(byte)'F',(byte)'L',(byte)'S',(byte)'N',(byte)'D',0,0,1};
        magic.CopyTo(b, 0);
        b[10] = 1;
        Put(b, 20, (uint)length);
        Put(b, 24, 0x80000001u);
        Put(b, 28, 54u);
        Put(b, 32, 44100u);
        b[36] = 1;
        b[37] = 16;
        Put(b, 50, 1u);
        int at = prefix;
        if (tags.Length != 0)
        {
            Put(b, at, 2u);
            Put(b, at + 4, (uint)(length - prefix - 8));
            Put(b, at + 8, (uint)tags.Length);
            at += 12;
            foreach (byte[] tag in tags)
            {
                Put(b, at, (uint)tag.Length);
                at += 4;
                tag.CopyTo(b, at);
                at += tag.Length;
            }
        }
        Require(at == length, "header-extent");
        return b;
    }

    private static void Put(byte[] bytes, int at, uint value)
        => BinaryPrimitives.WriteUInt32LittleEndian(bytes.AsSpan(at, 4), value);

    private static void Exact(string[] actual, string[] expected, string id)
        => Require(actual is not null && actual.SequenceEqual(expected, StringComparer.Ordinal), id);

    private static int Main(string[] args)
    {
        try { return Run(args); }
        catch (Gate failure)
        {
            Console.Error.WriteLine("SOUND_WINDOWS_PINVOKE_METADATA_HOLD case=" + failure.Id);
            return 1;
        }
        catch (Exception)
        {
            Console.Error.WriteLine("SOUND_WINDOWS_PINVOKE_METADATA_HOLD case=runtime");
            return 1;
        }
    }

    private static int Run(string[] args)
    {
        Require(args.Length == 2 && (args[1] == "selected" || args[1] == "legacy-nul"), "args");
        Require(OperatingSystem.IsWindows() && RuntimeInformation.ProcessArchitecture == Architecture.X64,
            "host-platform");
        Require(Environment.Version.Major == 8, "runtime-major");
        Require(Path.IsPathFullyQualified(args[0]) &&
            String.Equals(Path.GetFullPath(args[0]), args[0], StringComparison.Ordinal), "library-path");
        // The launcher supplies the sole absolute DLL from its fresh owned
        // x64 build. Keep its process-lifetime handle while P/Invoke stubs live.
        IntPtr library = NativeLibrary.Load(args[0]);
        NativeLibrary.SetDllImportResolver(typeof(FlitzSoundNative).Assembly,
            (name, _, _) => name == "flitzsound_core" ? library :
                throw new DllNotFoundException("unexpected-native-library"));
        Require(FlitzSoundNative.AbiVersion() == 1, "abi1");
        byte[] title = Convert.FromHexString("5449544c453d70726500706f7374");
        if (args[1] == "legacy-nul")
        {
            Exact(FlitzSoundNative.ReadAllTags(Header(title)), new[]{"TITLE=pre"}, "legacy-nul-prefix");
            Console.WriteLine("SOUND_WINDOWS_PINVOKE_LEGACY_NUL_TRUNCATION_REPRODUCED");
            return 0;
        }

        byte[] artist = Convert.FromHexString("4152544953543dc2a2e282acf0908080f09f9880f48fbfbf");
        byte[] empty = Convert.FromHexString("434f4d4d454e543d");
        byte[] nameNul = Convert.FromHexString("4e00414d453d76616c75653d776974683d657175616c73");
        byte[] positive = Header(title, artist, empty, nameNul);
        Require(positive.Length == 183 && Convert.ToHexString(SHA256.HashData(positive)).ToLowerInvariant() ==
            "4bf6a2a5b189c38d562cde928fcd3c170853403eca2663af16efeb332bd17a14", "fixture-sha");
        string[] want = {
            "TITLE=pre\0post",
            "ARTIST=\u00a2\u20ac\U00010000\U0001f600\U0010ffff",
            "COMMENT=",
            "N\0AME=value=with=equals"
        };
        Exact(FlitzSoundNative.ReadAllTags(positive), want, "four-exact-tags");
        byte[] trailing = new byte[positive.Length + 1];
        positive.CopyTo(trailing, 0);
        trailing[^1] = 0xff;
        Exact(FlitzSoundNative.ReadAllTags(trailing), want, "header-only");
        Exact(FlitzSoundNative.ReadAllTags(Header()), Array.Empty<string>(), "no-tags");
        Exact(FlitzSoundNative.ReadAllTags(Array.Empty<byte>()), Array.Empty<string>(), "empty-input");
        Exact(FlitzSoundNative.ReadAllTags(positive[..23]), Array.Empty<string>(), "truncated-prefix");
        byte[] badExtent = (byte[])positive.Clone();
        Put(badExtent, 20, 0x04000001u);
        Exact(FlitzSoundNative.ReadAllTags(badExtent), Array.Empty<string>(), "bad-extent");
        foreach (string invalid in new[]{"583d80","583dc080","583deda080","583df4908080","583df09080"})
            Exact(FlitzSoundNative.ReadAllTags(Header(Convert.FromHexString(invalid))),
                Array.Empty<string>(), "invalid-utf8");
        byte[][] many = new byte[1024][];
        string[] manyExpected = new string[many.Length];
        for (int i = 0; i < many.Length; i++)
        {
            manyExpected[i] = "X=" + i.ToString(System.Globalization.CultureInfo.InvariantCulture);
            many[i] = Encoding.ASCII.GetBytes(manyExpected[i]);
        }
        Exact(FlitzSoundNative.ReadAllTags(Header(many)), manyExpected, "sized-array-stride");
        Console.WriteLine("SOUND_WINDOWS_PINVOKE_SIZED_UTF8_METADATA 4 tags 5 invalid 1024 ordered PASS");
        return 0;
    }
}
