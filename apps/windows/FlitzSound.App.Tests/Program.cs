using System;
using System.Collections.Generic;

namespace FlitzSound.App.Tests;

/// <summary>
/// Minimal assert harness: every registered test runs, failures
/// are reported by name, exit code 1 if any test failed. No
/// test-framework package (see csproj note). A test passes by
/// returning normally and fails by throwing (Check.* helpers).
/// </summary>
internal static class Program
{
    private static int Main()
    {
        var tests = new List<(string Name, Action Run)>();
        CandidateTests.Register(tests);
        PlaylistCodecTests.Register(tests);
        FlitzTagsTests.Register(tests);
        LibraryLogicTests.Register(tests);
        TransportLogicTests.Register(tests);

        int failed = 0;
        foreach ((string name, Action run) in tests)
        {
            try
            {
                run();
                Console.WriteLine($"PASS {name}");
            }
            catch (Exception ex)
            {
                failed++;
                Console.WriteLine($"FAIL {name}: {ex.Message}");
            }
        }
        Console.WriteLine(
            $"{tests.Count - failed}/{tests.Count} tests passed");
        return failed == 0 ? 0 : 1;
    }
}

internal static class Check
{
    public static void True(bool condition, string what)
    {
        if (!condition)
            throw new InvalidOperationException(
                $"expected true: {what}");
    }

    public static void Equal<T>(T expected, T actual, string what)
    {
        if (!EqualityComparer<T>.Default.Equals(expected, actual))
            throw new InvalidOperationException(
                $"{what}: expected <{expected}>, got <{actual}>");
    }
}
