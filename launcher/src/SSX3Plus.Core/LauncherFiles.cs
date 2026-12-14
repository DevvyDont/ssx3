// The three files of L1a (DESIGN.md 8.2): launcher\state.txt (the install's state: the channel, the highest seq
// accepted, the current game, the launcher's version; written by the launcher only: L1c's switch, the tests' fixture
// in L1a), game\<id>\release.txt (the installed version's id, label and converter; made by release.sh) and
// %APPDATA%\SSX3\launcher\launcher.ini (the player's choices).
namespace SSX3Plus.Core;

/// <summary>launcher\state.txt.</summary>
public sealed record InstallState(string Channel, long Seq, string Game, string Launcher)
{
    const string Header = "SSX3+ Launcher: the install's state (written by the launcher; notes/launcher/DESIGN.md 2.5)";

    /// <summary>Parses state.txt; throws <see cref="MalformedFileException"/>.</summary>
    public static InstallState Parse(ReadOnlySpan<byte> bytes)
    {
        var m = KeyValueText.Parse(bytes);
        var channel = KeyValueText.Require(m, "channel");
        var seqText = KeyValueText.Require(m, "seq");
        var game = KeyValueText.Require(m, "game");
        var launcher = KeyValueText.Require(m, "launcher");
        if (!Names.IsChannel(channel))
            throw new MalformedFileException($"channel '{channel}' is not a channel name");
        if (!Names.TryParseSeq(seqText, out long seq))
            throw new MalformedFileException($"seq '{seqText}' is not a number");
        if (!Names.IsGameId(game))
            throw new MalformedFileException($"game '{game}' is not a build id");
        if (!Names.IsLauncherVersion(launcher))
            throw new MalformedFileException($"launcher '{launcher}' is not a version");
        return new InstallState(channel, seq, game, launcher);
    }

    /// <summary>The file's bytes (fixed key order).</summary>
    public byte[] Format()
    {
        if (!Names.IsChannel(Channel) || Seq < 0 || !Names.IsGameId(Game) || !Names.IsLauncherVersion(Launcher))
            throw new ArgumentException("an invalid install state");
        return KeyValueText.Format(Header, [new("channel", Channel), new("seq", Seq.ToString(
            System.Globalization.CultureInfo.InvariantCulture)), new("game", Game), new("launcher", Launcher)]);
    }

    /// <summary>Reads <paramref name="path"/>: null when missing; else parsed (or a
    /// <see cref="MalformedFileException"/>).</summary>
    public static InstallState? Read(string path) => AtomicFile.ReadSmall(path) is { } b ? Parse(b) : null;

    /// <summary>Writes it atomically (a flushed temporary file, then a replacing rename).</summary>
    public void Write(string path) => AtomicFile.Write(path, Format());
}

/// <summary>game\&lt;id&gt;\release.txt (DESIGN.md 3.1: not .json, which the client zip's check refuses).</summary>
public sealed record ReleaseInfo(string Id, string Label, string Converter)
{
    const string Header = "SSX 3 PC: this version (made by tools/pc/release.sh; notes/launcher/DESIGN.md 3.1)";

    public static ReleaseInfo Parse(ReadOnlySpan<byte> bytes)
    {
        var m = KeyValueText.Parse(bytes);
        var id = KeyValueText.Require(m, "id");
        var label = KeyValueText.Require(m, "label");
        var converter = KeyValueText.Require(m, "converter");
        if (!Names.IsGameId(id))
            throw new MalformedFileException($"id '{id}' is not a build id");
        if (!Names.IsLabel(label))
            throw new MalformedFileException("label is not 1 to 64 printable characters");
        if (!Names.IsConverter(converter))
            throw new MalformedFileException($"converter '{converter}' is not 16 hex digits");
        return new ReleaseInfo(id, label, converter);
    }

    public byte[] Format()
    {
        if (!Names.IsGameId(Id) || !Names.IsLabel(Label) || !Names.IsConverter(Converter))
            throw new ArgumentException("an invalid release");
        return KeyValueText.Format(Header, [new("id", Id), new("label", Label), new("converter", Converter)]);
    }

    public static ReleaseInfo? Read(string path) => AtomicFile.ReadSmall(path) is { } b ? Parse(b) : null;

    public void Write(string path) => AtomicFile.Write(path, Format());
}

/// <summary>What the launcher does with its window while the game runs (DESIGN.md 4.5).</summary>
public enum WhilePlaying { Tray, Minimize }

/// <summary>%APPDATA%\SSX3\launcher\launcher.ini: the player's choices.</summary>
public sealed record LauncherSettings(bool CheckUpdates, WhilePlaying WhilePlaying)
{
    const string Header = "SSX3+ Launcher: your choices (Settings > General writes this file)";

    public static readonly LauncherSettings Default = new(true, WhilePlaying.Tray);

    public static LauncherSettings Parse(ReadOnlySpan<byte> bytes)
    {
        var m = KeyValueText.Parse(bytes);
        var s = Default;
        if (m.TryGetValue("check_updates", out var c))
            s = s with { CheckUpdates = c switch {
                "1" => true, "0" => false,
                _ => throw new MalformedFileException($"check_updates '{c}' is not 0 or 1") } };
        if (m.TryGetValue("while_playing", out var w))
            s = s with { WhilePlaying = w switch {
                "tray" => WhilePlaying.Tray, "minimize" => WhilePlaying.Minimize,
                _ => throw new MalformedFileException($"while_playing '{w}' is not tray or minimize") } };
        return s;
    }

    public byte[] Format() => KeyValueText.Format(Header, [
        new("check_updates", CheckUpdates ? "1" : "0"),
        new("while_playing", WhilePlaying == WhilePlaying.Tray ? "tray" : "minimize")]);

    /// <summary>The file's choices; the defaults when it is missing; throws when malformed.</summary>
    public static LauncherSettings Read(string path) => AtomicFile.ReadSmall(path) is { } b ? Parse(b) : Default;

    public void Write(string path) => AtomicFile.Write(path, Format());
}
