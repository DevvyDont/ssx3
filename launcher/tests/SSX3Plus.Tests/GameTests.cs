// DESIGN.md 8.2 test 1: the exit-code mapping (0, 3, 20, 0xC0000005, other) and the environment Play adds.
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class GameTests
{
    [Theory]
    [InlineData(0, GameEnd.Normal, "0", null)]
    [InlineData(3, GameEnd.DiscCheckFailed, "3", null)]
    [InlineData(20, GameEnd.UpdateRequested, "20", null)]
    [InlineData(unchecked((int)0xC0000005), GameEnd.Crashed, "0xC0000005", "access violation")]
    [InlineData(unchecked((int)0xC00000FD), GameEnd.Crashed, "0xC00000FD", "stack overflow")]
    [InlineData(unchecked((int)0xC0000409), GameEnd.Crashed, "0xC0000409", "a security check failed")]
    [InlineData(unchecked((int)0xC0000135), GameEnd.Crashed, "0xC0000135", "a DLL it needs was not found")]
    [InlineData(unchecked((int)0xC0001234), GameEnd.Crashed, "0xC0001234", null)]
    [InlineData(unchecked((int)0x80000003), GameEnd.Crashed, "0x80000003", "breakpoint")]
    [InlineData(1, GameEnd.Other, "1", null)]
    [InlineData(2, GameEnd.Other, "2", null)]
    [InlineData(-1, GameEnd.Other, "-1", null)]
    [InlineData(259, GameEnd.Other, "259", null)]
    public void ExitCodesMapToOutcomes(int code, GameEnd kind, string text, string? name)
    {
        var o = GameOutcome.FromExitCode(code);
        Assert.Equal(kind, o.Kind);
        Assert.Equal(text, o.CodeText);
        Assert.Equal(name, o.CrashName);
    }

    [Fact]
    public void PlayAddsTheLauncherAndTheCrashFolderOnly()
    {
        var env = GameRun.AddedEnvironment("1.0.0", @"C:\x\SSX3\crashes");
        Assert.Equal(2, env.Count);
        Assert.Equal("1.0.0", env["SSX3_LAUNCHER"]);
        Assert.Equal(@"C:\x\SSX3\crashes", env["SSX3_CRASH_DIR"]);
    }
}
