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

/// <summary>%APPDATA%\SSX3\launcher\launcher.ini: the player's choices. Round L1B: the Track Packs' memory (the
/// first start's offer made; the packs whose conversion the player put off with "finish next time"; per pack, the
/// converter whose conversion ended with the pack still not current, so it isn't tried again at every start, R-22).
/// Round AV2: pictures_for, the packs' pictures' key (PackPictures) after the last thumbnails' run that made them all.
/// Round LC1: ask_sign_in, whether Play asks to sign in first when signed out (Settings > General; "Don't ask again" in
/// that question). Those keys are written only when set (ask_sign_in only when off).</summary>
public sealed record LauncherSettings(bool CheckUpdates, WhilePlaying WhilePlaying, bool PacksOffered = false,
                                      string PacksNext = "", string TriedTricky = "", string TriedOg = "",
                                      string PicturesFor = "", bool AskSignIn = true)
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
        if (m.TryGetValue("packs_offered", out var o))
            s = s with { PacksOffered = o switch {
                "1" => true, "0" => false,
                _ => throw new MalformedFileException($"packs_offered '{o}' is not 0 or 1") } };
        if (m.TryGetValue("packs_next", out var n)) {
            if (n.Split(' ', StringSplitOptions.RemoveEmptyEntries).Any(id => PackDef.ById(id) is null))
                throw new MalformedFileException($"packs_next '{n}' names an unknown pack");
            s = s with { PacksNext = n };
        }
        foreach (var (key, og) in new[] { ("tried_tricky", false), ("tried_ssx", true) })
            if (m.TryGetValue(key, out var v)) {
                if (v.Length > 0 && !Names.IsConverter(v))
                    throw new MalformedFileException($"{key} is not a converter version");
                s = og ? s with { TriedOg = v } : s with { TriedTricky = v };
            }
        if (m.TryGetValue("pictures_for", out var pf)) {
            if (pf.Length > 0 && (pf.Length != 16 || !pf.All(char.IsAsciiHexDigitLower)))
                throw new MalformedFileException("pictures_for is not 16 hex digits");
            s = s with { PicturesFor = pf };
        }
        if (m.TryGetValue("ask_sign_in", out var a))
            s = s with { AskSignIn = a switch {
                "1" => true, "0" => false,
                _ => throw new MalformedFileException($"ask_sign_in '{a}' is not 0 or 1") } };
        return s;
    }

    /// <summary>The packs put off ("finish next time"), by id.</summary>
    public IReadOnlyList<string> Next => PacksNext.Split(' ', StringSplitOptions.RemoveEmptyEntries);

    /// <summary>The converter that last left pack <paramref name="p"/> not current ("" none).</summary>
    public string Tried(PackDef p) => p == PackDef.Og ? TriedOg : TriedTricky;

    public LauncherSettings WithTried(PackDef p, string conv) =>
        p == PackDef.Og ? this with { TriedOg = conv } : this with { TriedTricky = conv };

    public LauncherSettings WithNext(PackDef p, bool on)
    {
        var ids = Next.Where(id => id != p.Id).ToList();
        if (on)
            ids.Add(p.Id);
        return this with { PacksNext = string.Join(' ', PackDef.All.Select(d => d.Id).Where(ids.Contains)) };
    }

    public byte[] Format()
    {
        var pairs = new List<KeyValuePair<string, string>> {
            new("check_updates", CheckUpdates ? "1" : "0"),
            new("while_playing", WhilePlaying == WhilePlaying.Tray ? "tray" : "minimize") };
        if (PacksOffered)
            pairs.Add(new("packs_offered", "1"));
        if (PacksNext.Length > 0)
            pairs.Add(new("packs_next", PacksNext));
        if (TriedTricky.Length > 0)
            pairs.Add(new("tried_tricky", TriedTricky));
        if (TriedOg.Length > 0)
            pairs.Add(new("tried_ssx", TriedOg));
        if (PicturesFor.Length > 0)
            pairs.Add(new("pictures_for", PicturesFor));
        if (!AskSignIn)
            pairs.Add(new("ask_sign_in", "0"));
        return KeyValueText.Format(Header, pairs);
    }

    /// <summary>The file's choices; the defaults when it is missing; throws when malformed.</summary>
    public static LauncherSettings Read(string path) => AtomicFile.ReadSmall(path) is { } b ? Parse(b) : Default;

    public void Write(string path) => AtomicFile.Write(path, Format());
}
