namespace FlitzPdbFixture;
public static class Alpha
{
    // This non-executable comment must not become a zero line.
    public static int Conditional(int x)
    {
        if (x == 0)
            return 7;
#line hidden
        int y = x + 1;
#line default
        return y;
    }

    public static int Twice(int x)
    {
        return x * 2;
    }
}
