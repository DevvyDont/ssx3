// Round LC1: the game's settings.ini read for its Button prompts setting (host/plat/settings.c's reading rules), never
// written.
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class GameSettingsTests : IDisposable
{
    readonly string _dir = Directory.CreateTempSubdirectory("ssx3plus-settings").FullName;

    public void Dispose() => Directory.Delete(_dir, true);

    [Theory]
    [InlineData("[input]\r\nbutton_prompts = ps5   ; the button pictures (help bars, hints)\r\n", "ps5")]
    [InlineData("button_prompts=xbox", "xbox")]
    [InlineData("  button_prompts  =  auto  \nbutton_prompts = switch\n", "switch")]
    [InlineData("; button_prompts = ps4\n", null)]
    [InlineData("menu_button_prompts = ps4\nbutton_prompt = ps4\n", null)]
    [InlineData("button_prompts =\n", "")]
    [InlineData("", null)]
    public void TheValueIsReadAsTheGameReadsIt(string text, string? want) =>
        Assert.Equal(want, GameSettings.Value(text, "button_prompts"));

    [Fact]
    public void TheFileIsOnlyRead()
    {
        Assert.Null(GameSettings.Read(_dir, "button_prompts"));
        Assert.Null(GameSettings.Read(Path.Combine(_dir, "none"), "button_prompts"));
        var path = Path.Combine(_dir, "settings.ini");
        File.WriteAllText(path, "[input]\nbutton_prompts = ps4 ; ...\n");
        var before = File.GetLastWriteTimeUtc(path);
        using (new FileStream(path, FileMode.Open, FileAccess.ReadWrite, FileShare.ReadWrite))      // (the game open)
            Assert.Equal("ps4", GameSettings.Read(_dir, "button_prompts"));
        Assert.Equal(before, File.GetLastWriteTimeUtc(path));
    }
}
