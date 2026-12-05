using System.Diagnostics.CodeAnalysis;
using AirlineLab;

[ExcludeFromCodeCoverage]
public static class Program
{
    public static void Main()
    {
        var menu = new ConsoleMenu();
        menu.Run();
    }
}
