namespace FlitzPdbFixture;
public static class Beta
{
    // No target fixture assembly is loaded by the analyzer.
    public static int Clamp(int x)
    {
        if (x < 0)
            return 0;
        if (x > 12)
            return 12;
        return x;
    }

    public static int Add(int x, int y)
    {
        return x + y;
    }
}
