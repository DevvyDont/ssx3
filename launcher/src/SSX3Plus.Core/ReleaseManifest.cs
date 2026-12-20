// The signed release manifest and its envelope (DESIGN.md 2.2, R-3, R-8, R-9; notes/launcher/RELEASE.md): the
// launcher's reader, the twin of tools/pc/release_manifest.py. Both pass the shared vectors in
// launcher/tests/vectors/release/ (cases.txt, seq_cases.txt) with the same outcome codes.
//
// The checks, in order: the envelope's form; the signature with a trusted key (release or backup; no length check on
// the DER signature, R-8); the JSON (ASCII, no repeated key, integers only); the format; the canonical form (the bytes
// are exactly what the writer makes of their content: two readers can't disagree on what was signed); the schema and
// the member paths (R-9); the channel. The seq rule (R-3) is SeqRule's, against the highest accepted manifest.
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace SSX3Plus.Core;

/// <summary>Why a manifest or an envelope was refused: the shared vectors' codes.</summary>
public enum RefusalCode { Envelope, Signature, Canonical, Schema, Format, Channel, Path, Seq }

/// <summary>A refused manifest or envelope; nothing it names may be installed.</summary>
public sealed class ManifestRefusedException(RefusalCode code, string why) : Exception($"{code}: {why}")
{
    public RefusalCode Code { get; } = code;
    /// <summary>Round LT: a Format refusal of a format above this reader's (a newer launcher's release).</summary>
    public bool NewerFormat { get; init; }
}

/// <summary>The release key signs every manifest; the backup key only a recovery launcher (DESIGN.md 2.2: its
/// manifest's game part is not used).</summary>
public enum KeyRole { Release, Backup }

/// <summary>A compiled-in public key (P-256, as a PEM "PUBLIC KEY": SubjectPublicKeyInfo).</summary>
public sealed class TrustedKey
{
    readonly byte[] _spki;

    public KeyRole Role { get; }

    TrustedKey(KeyRole role, byte[] spki) => (Role, _spki) = (role, spki);

    public static TrustedKey FromPem(KeyRole role, string pem)
    {
        using var k = ECDsa.Create();
        k.ImportFromPem(pem);
        if (k.KeySize != 256)
            throw new ArgumentException("not a P-256 key");
        return new TrustedKey(role, k.ExportSubjectPublicKeyInfo());
    }

    internal bool Verifies(byte[] data, byte[] signature)
    {
        using var k = ECDsa.Create();
        k.ImportSubjectPublicKeyInfo(_spki, out _);
        try {
            return k.VerifyData(data, signature, HashAlgorithmName.SHA256, DSASignatureFormat.Rfc3279DerSequence);
        } catch (CryptographicException) {
            return false;                           // not a DER signature at all
        }
    }
}

/// <summary>A file the manifest names: its size and SHA-256 (lower-case hex).</summary>
public sealed record FileEntry(long Size, string Sha256);

/// <summary>A zip the manifest names (DESIGN.md 2.3).</summary>
public sealed record ZipRef(string Name, long Size, string Sha256);

/// <summary>The game's part: game\&lt;id&gt;\ and its update zip.</summary>
public sealed record GamePart(string Id, string Label, string Converter, ZipRef Zip,
                              IReadOnlyDictionary<string, FileEntry> Files, string Notes, string? NotesUrl);

/// <summary>The launcher's part: the install's root files and its update zip.</summary>
public sealed record LauncherPart(string Version, string Min, ZipRef Zip, IReadOnlyDictionary<string, FileEntry> Files);

/// <summary>A new source announced (DESIGN.md 2.8): an https origin and a channel.</summary>
public sealed record MovedTo(string Origin, string Channel);

/// <summary>A manifest, as read from its exact bytes.</summary>
public sealed partial record ReleaseManifest(int Format, string Channel, long Seq, string Issued, GamePart Game,
                                             LauncherPart Launcher, MovedTo? MovedTo)
{
    /// <summary>The format this reader takes, and only it. 2 (round LT, DESIGN.md 2.2): the launcher's files are a
    /// folder publish (the root's SSX3Plus.exe and launcher/bin/); format 1 named the single-file launcher of
    /// 1.0.0-1.1.2, whose self-update can't install a folder launcher: those launchers refuse a format-2 manifest
    /// before downloading anything ("format 2, not 1"), and their testers install the new launcher from /get.</summary>
    public const int KnownFormat = 2;
    public const int MaxBytes = 4 << 20;
    public const int MaxFiles = 10_000;
    public const long MaxFile = 1L << 30;
    public const long MaxTotal = 4L << 30;
    public const int MaxNotes = 4000;
    public const int MaxPath = 240;

    /// <summary>Reads a manifest's bytes; <paramref name="channel"/>, when given, must be its channel. Throws
    /// <see cref="ManifestRefusedException"/>.</summary>
    public static ReleaseManifest Parse(ReadOnlySpan<byte> bytes, string? channel = null)
    {
        if (bytes.Length > MaxBytes)
            throw Refuse(RefusalCode.Schema, $"{bytes.Length} bytes, more than {MaxBytes}");
        var root = Json.Read(bytes);
        if (root is not JObj top || top.Get("format") is not { } fmt)
            throw Refuse(RefusalCode.Schema, "no format");
        if (fmt is not JInt { Value: KnownFormat })
            throw new ManifestRefusedException(RefusalCode.Format, $"format {Json.Text(fmt)}, not {KnownFormat}") {
                NewerFormat = fmt is JInt { Value: > KnownFormat } };
        if (!bytes.SequenceEqual(Json.Canonical(root)))
            throw Refuse(RefusalCode.Canonical, "not the canonical form (key order, spacing, escapes)");

        Keys(top, "manifest", "channel", "format", "game", "issued", "launcher", "moved_to", "seq");
        var ch = Str(top, "channel", ChannelRe(), "channel");
        long seq = Int(top, "seq", 1, 999_999_999_999_999_999, "seq");
        var issued = Str(top, "issued", IssuedRe(), "issued");

        var g = Obj(top, "game", "game", "converter", "files", "id", "label", "notes", "notes_url", "zip");
        var id = g.Get("id") is JStr { Value: var gid } && IsGameId(gid) ? gid
            : throw Refuse(RefusalCode.Schema, "game.id is not a build id");
        var label = g.Get("label") is JStr { Value: var l } && l.Length is > 0 and <= 64 && Printable(l, false) ? l
            : throw Refuse(RefusalCode.Schema, "game.label: not 1 to 64 printable ASCII characters");
        var conv = Str(g, "converter", ConverterRe(), "game.converter");
        var notes = g.Get("notes") is JStr { Value: var n } && n.Length <= MaxNotes && Printable(n, true) ? n
            : throw Refuse(RefusalCode.Schema, $"game.notes: not up to {MaxNotes} printable ASCII characters");
        string? notesUrl = g.Get("notes_url") is JNull ? null : Str(g, "notes_url", UrlRe(), "game.notes_url");
        var gzip = Zip(g, $"ssx3-game-{id}.zip", "game.zip");
        var gfiles = Files(g, "game.files");

        var lp = Obj(top, "launcher", "launcher", "files", "min", "version", "zip");
        var ver = Str(lp, "version", VersionRe(), "launcher.version");
        var min = Str(lp, "min", VersionRe(), "launcher.min");
        if (CompareVersions(min, ver) > 0)
            throw Refuse(RefusalCode.Schema, $"launcher.min {min} is above launcher.version {ver}");
        var lzip = Zip(lp, $"ssx3-launcher-{ver}.zip", "launcher.zip");
        var lfiles = Files(lp, "launcher.files");

        MovedTo? moved = null;
        if (top.Get("moved_to") is not JNull) {
            var mv = Obj(top, "moved_to", "moved_to", "channel", "origin");
            moved = new MovedTo(Str(mv, "origin", OriginRe(), "moved_to.origin"),
                                Str(mv, "channel", ChannelRe(), "moved_to.channel"));
        }
        if (channel is not null && ch != channel)
            throw Refuse(RefusalCode.Channel, $"a '{ch}' manifest, not '{channel}'");
        return new ReleaseManifest(KnownFormat, ch, seq, issued, new GamePart(id, label, conv, gzip, gfiles, notes,
                                   notesUrl), new LauncherPart(ver, min, lzip, lfiles), moved);
    }

    /// <summary>-1, 0 or 1 as version <paramref name="a"/> is below, equal to or above <paramref name="b"/>
    /// (MAJOR.MINOR.PATCH).</summary>
    public static int CompareVersions(string a, string b)
    {
        var x = a.Split('.').Select(int.Parse).ToArray();
        var y = b.Split('.').Select(int.Parse).ToArray();
        for (int i = 0; i < 3; i++)
            if (x[i] != y[i])
                return x[i] < y[i] ? -1 : 1;
        return 0;
    }

    /// <summary>A build id that is also a safe folder name under game\ (Names.IsGameId, anchored at the very
    /// end).</summary>
    public static bool IsGameId(string s) => GameIdRe().IsMatch(s) && !s.Contains("..", StringComparison.Ordinal)
                                             && !ManifestPaths.IsDeviceName(s);

    static ManifestRefusedException Refuse(RefusalCode c, string why) => new(c, why);

    static bool Printable(string s, bool newline) => s.All(c => c is >= ' ' and <= '~' || newline && c == '\n');

    static void Keys(JObj o, string where, params string[] keys)
    {
        var got = o.Members.Select(m => m.Key).Order(StringComparer.Ordinal);
        if (!got.SequenceEqual(keys.Order(StringComparer.Ordinal)))
            throw Refuse(RefusalCode.Schema,
                         $"{where}: keys [{string.Join(", ", got)}], not [{string.Join(", ", keys)}]");
    }

    static JObj Obj(JObj o, string key, string where, params string[] keys) => ObjOf(o.Get(key), where, keys);

    static JObj ObjOf(JNode? n, string where, params string[] keys)
    {
        if (n is not JObj v)
            throw Refuse(RefusalCode.Schema, $"{where}: not an object");
        Keys(v, where, keys);
        return v;
    }

    static string Str(JObj o, string key, Regex re, string where) =>
        o.Get(key) is JStr { Value: var s } && re.IsMatch(s) ? s
            : throw Refuse(RefusalCode.Schema, $"{where}: not {re}");

    static long Int(JObj o, string key, long lo, long hi, string where) =>
        o.Get(key) is JInt { Value: var v } && v >= lo && v <= hi ? v
            : throw Refuse(RefusalCode.Schema, $"{where}: not an integer from {lo} to {hi}");

    static ZipRef Zip(JObj o, string name, string where)
    {
        var z = Obj(o, "zip", where, "name", "sha256", "size");
        if (z.Get("name") is not JStr { Value: var n } || n != name)
            throw Refuse(RefusalCode.Schema, $"{where}.name is not {name}");
        return new ZipRef(n, Int(z, "size", 1, MaxTotal, where + ".size"),
                          Str(z, "sha256", Sha256Re(), where + ".sha256"));
    }

    static IReadOnlyDictionary<string, FileEntry> Files(JObj o, string where)
    {
        if (o.Get("files") is not JObj f || f.Members.Count is 0 or > MaxFiles)
            throw Refuse(RefusalCode.Schema, $"{where}: not an object of 1 to {MaxFiles} files");
        ManifestPaths.CheckAll(f.Members.Select(m => m.Key));
        var map = new Dictionary<string, FileEntry>(StringComparer.Ordinal);
        long total = 0;
        foreach (var (path, node) in f.Members) {
            var e = ObjOf(node, $"{where}[{path}]", "sha256", "size");
            long size = Int(e, "size", 0, MaxFile, $"{where}[{path}].size");
            map.Add(path, new FileEntry(size, Str(e, "sha256", Sha256Re(), $"{where}[{path}].sha256")));
            total += size;
        }
        if (total > MaxTotal)
            throw Refuse(RefusalCode.Schema, $"{where}: {total} bytes in all, more than {MaxTotal}");
        return map;
    }

    [GeneratedRegex(@"^[0-9A-Za-z](?:[0-9A-Za-z.+\-]{0,62}[0-9A-Za-z])?\z")] private static partial Regex GameIdRe();
    [GeneratedRegex(@"^(?:0|[1-9][0-9]{0,3})\.(?:0|[1-9][0-9]{0,3})\.(?:0|[1-9][0-9]{0,3})\z")]
    private static partial Regex VersionRe();
    [GeneratedRegex(@"^[a-z][a-z0-9\-]{0,31}\z")] private static partial Regex ChannelRe();
    [GeneratedRegex(@"^[0-9a-f]{64}\z")] private static partial Regex ConverterRe();
    [GeneratedRegex(@"^[0-9a-f]{64}\z")] private static partial Regex Sha256Re();
    [GeneratedRegex(@"^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z\z")]
    private static partial Regex IssuedRe();
    [GeneratedRegex(@"^https://[a-z0-9](?:[a-z0-9.\-]{0,251}[a-z0-9])?(?::[0-9]{1,5})?\z")]
    private static partial Regex OriginRe();
    [GeneratedRegex(@"^https://[a-z0-9](?:[a-z0-9.\-]{0,251}[a-z0-9])?(?::[0-9]{1,5})?(?:/[!#-~]*)?\z")]
    private static partial Regex UrlRe();
}

/// <summary>R-9: the paths a manifest may name, relative to the folder the launcher writes.</summary>
public static class ManifestPaths
{
    static readonly HashSet<string> Devices =
        new(StringComparer.Ordinal) { "CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$" };

    /// <summary>A Windows device name, whatever its extension ("aux.txt" too).</summary>
    public static bool IsDeviceName(string segment)
    {
        var stem = segment.Split('.')[0].ToUpperInvariant();
        return Devices.Contains(stem) || stem.Length == 4 && (stem.StartsWith("COM", StringComparison.Ordinal)
               || stem.StartsWith("LPT", StringComparison.Ordinal)) && stem[3] is >= '0' and <= '9';
    }

    /// <summary>Relative, '/'-separated, printable ASCII; no empty, '.' or '..' part, no \ : * ? " &lt; &gt; |, no
    /// part ending in a dot or a space, no device name.</summary>
    public static void Check(string p)
    {
        if (p.Length is 0 or > ReleaseManifest.MaxPath || p.Any(c => c is < ' ' or > '~'))
            throw new ManifestRefusedException(RefusalCode.Path, $"'{p}': not 1 to 240 printable ASCII characters");
        foreach (var seg in p.Split('/')) {
            if (seg is "" or "." or "..")
                throw new ManifestRefusedException(RefusalCode.Path, $"'{p}': an empty, '.' or '..' part");
            if (seg.IndexOfAny(['\\', ':', '*', '?', '"', '<', '>', '|']) >= 0)
                throw new ManifestRefusedException(RefusalCode.Path, $"'{p}': a character Windows refuses");
            if (seg[^1] is '.' or ' ')
                throw new ManifestRefusedException(RefusalCode.Path, $"'{p}': a part ending in a dot or a space");
            if (IsDeviceName(seg))
                throw new ManifestRefusedException(RefusalCode.Path, $"'{p}': a Windows device name");
        }
    }

    /// <summary>Each path's rules, no two equal ignoring case, no file where another path needs a folder.</summary>
    public static void CheckAll(IEnumerable<string> paths)
    {
        var files = new Dictionary<string, string>(StringComparer.Ordinal);
        var dirs = new HashSet<string>(StringComparer.Ordinal);
        foreach (var p in paths) {
            Check(p);
            var k = p.ToLowerInvariant();
            if (!files.TryAdd(k, p))
                throw new ManifestRefusedException(RefusalCode.Path, $"'{p}' and '{files[k]}' are one file on Windows");
            for (int i = k.IndexOf('/'); i >= 0; i = k.IndexOf('/', i + 1))
                dirs.Add(k[..i]);
        }
        foreach (var d in dirs)
            if (files.TryGetValue(d, out var f))
                throw new ManifestRefusedException(RefusalCode.Path, $"'{f}' is a file and a folder");
    }
}

/// <summary>The envelope (R-8): the manifest's exact bytes and the signature over them, in one text file served as
/// one response and kept as launcher\manifest.txt.</summary>
public static partial class Envelope
{
    public const int MaxBytes = 8 << 20;
    static readonly byte[] Magic = "ssx3plus-envelope 1"u8.ToArray();

    /// <summary>The three lines: "ssx3plus-envelope 1", "signature &lt;base64&gt;", "manifest &lt;base64&gt;", each
    /// ending in LF.</summary>
    public static byte[] Format(byte[] manifest, byte[] signature) =>
        Encoding.ASCII.GetBytes($"ssx3plus-envelope 1\nsignature {Convert.ToBase64String(signature)}\n"
                                + $"manifest {Convert.ToBase64String(manifest)}\n");

    /// <summary>-> the manifest's bytes and the signature; strict (exactly the three lines, canonical
    /// base64).</summary>
    public static (byte[] Manifest, byte[] Signature) Parse(ReadOnlySpan<byte> data)
    {
        if (data.Length > MaxBytes)
            throw new ManifestRefusedException(RefusalCode.Envelope, $"{data.Length} bytes, more than {MaxBytes}");
        var lines = new List<byte[]>();
        int start = 0;
        for (int i = 0; i < data.Length; i++)
            if (data[i] == (byte)'\n') {
                lines.Add(data[start..i].ToArray());
                start = i + 1;
            }
        if (start != data.Length || lines.Count != 3 || !lines[0].AsSpan().SequenceEqual(Magic))
            throw new ManifestRefusedException(RefusalCode.Envelope,
                                               "not three lines starting with 'ssx3plus-envelope 1'");
        if (!lines[1].AsSpan().StartsWith("signature "u8) || !lines[2].AsSpan().StartsWith("manifest "u8))
            throw new ManifestRefusedException(RefusalCode.Envelope,
                                               "the lines are not 'signature ...' then 'manifest ...'");
        var sig = Base64(lines[1].AsSpan("signature ".Length), "signature");
        var man = Base64(lines[2].AsSpan("manifest ".Length), "manifest");
        if (sig.Length == 0 || man.Length == 0)
            throw new ManifestRefusedException(RefusalCode.Envelope, "an empty signature or manifest");
        return (man, sig);
    }

    static byte[] Base64(ReadOnlySpan<byte> text, string what)
    {
        var s = Encoding.ASCII.GetString(text);
        if (text.ContainsAnyExceptInRange((byte)0x20, (byte)0x7E) || !B64Re().IsMatch(s))
            throw new ManifestRefusedException(RefusalCode.Envelope, $"{what}: not strict base64");
        var raw = Convert.FromBase64String(s);
        if (Convert.ToBase64String(raw) != s)
            throw new ManifestRefusedException(RefusalCode.Envelope, $"{what}: not canonical base64");
        return raw;
    }

    [GeneratedRegex(@"^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?\z")]
    private static partial Regex B64Re();
}

/// <summary>A manifest whose envelope, signature, form and channel checked.</summary>
public sealed record VerifiedManifest(ReleaseManifest Manifest, byte[] Bytes, KeyRole SignedBy);

/// <summary>Opens an envelope in DESIGN.md 2.2's order.</summary>
public static class ManifestVerifier
{
    /// <summary>The envelope's form, the signature by one of <paramref name="keys"/>, the manifest's form and schema,
    /// <paramref name="channel"/>. Throws <see cref="ManifestRefusedException"/>.</summary>
    public static VerifiedManifest Open(ReadOnlySpan<byte> envelope, IReadOnlyList<TrustedKey> keys, string channel)
    {
        var (man, sig) = Envelope.Parse(envelope);
        var by = keys.FirstOrDefault(k => k.Verifies(man, sig))
                 ?? throw new ManifestRefusedException(RefusalCode.Signature, "no trusted key's signature");
        return new VerifiedManifest(ReleaseManifest.Parse(man, channel), man, by.Role);
    }
}

/// <summary>The highest manifest accepted: launcher\state.txt's seq with the stored envelope's bytes, or the
/// first-install zip's envelope at the first start (R-3).</summary>
public sealed record SeqFloor(long Seq, byte[] Bytes)
{
    public static SeqFloor Of(VerifiedManifest v) => new(v.Manifest.Seq, v.Bytes);
}

/// <summary>What a verified manifest is against the floor.</summary>
public enum SeqOutcome { Newer, Same }

/// <summary>R-3: a manifest below the highest accepted is refused, an equal seq only with the same bytes.</summary>
public static class SeqRule
{
    public static SeqOutcome Check(SeqFloor? floor, VerifiedManifest candidate)
    {
        long seq = candidate.Manifest.Seq;
        if (floor is null || seq > floor.Seq)
            return SeqOutcome.Newer;
        if (seq == floor.Seq && candidate.Bytes.AsSpan().SequenceEqual(floor.Bytes))
            return SeqOutcome.Same;
        throw new ManifestRefusedException(RefusalCode.Seq, seq == floor.Seq ? $"seq {seq} again with other bytes"
                                                                             : $"seq {seq} is below {floor.Seq}");
    }
}

// ---- the JSON tree and the canonical form (Python's json.dumps(sort_keys=True, indent=1, ensure_ascii=True)) -------

abstract record JNode;
sealed record JObj(List<KeyValuePair<string, JNode>> Members) : JNode
{
    public JNode? Get(string key) => Members.FirstOrDefault(m => m.Key == key).Value;
}
sealed record JArr(List<JNode> Items) : JNode;
sealed record JStr(string Value) : JNode;
sealed record JInt(long Value) : JNode;
sealed record JBool(bool Value) : JNode;
sealed record JNull : JNode;

static class Json
{
    /// <summary>ASCII JSON -> a tree; a repeated key, a number that is not a 64-bit integer, or anything else that
    /// isn't JSON: refused as not canonical.</summary>
    public static JNode Read(ReadOnlySpan<byte> bytes)
    {
        if (bytes.ContainsAnyExceptInRange((byte)0, (byte)0x7F))
            throw new ManifestRefusedException(RefusalCode.Canonical, "not ASCII");
        try {
            var r = new Utf8JsonReader(bytes, new JsonReaderOptions { MaxDepth = 64 });
            if (!r.Read())
                throw new JsonException("empty");
            var node = Node(ref r);
            if (r.Read())
                throw new JsonException("more after the value");
            return node;
        } catch (JsonException e) {
            throw new ManifestRefusedException(RefusalCode.Canonical, "not JSON: " + e.Message);
        } catch (InvalidOperationException e) {
            throw new ManifestRefusedException(RefusalCode.Canonical, "not JSON: " + e.Message);
        }
    }

    static JNode Node(ref Utf8JsonReader r)
    {
        switch (r.TokenType) {
        case JsonTokenType.StartObject:
            var members = new List<KeyValuePair<string, JNode>>();
            var seen = new HashSet<string>(StringComparer.Ordinal);
            while (r.Read() && r.TokenType != JsonTokenType.EndObject) {
                var key = r.GetString()!;
                if (!seen.Add(key))
                    throw new JsonException($"the key '{key}' twice");
                r.Read();
                members.Add(new(key, Node(ref r)));
            }
            return new JObj(members);
        case JsonTokenType.StartArray:
            var items = new List<JNode>();
            while (r.Read() && r.TokenType != JsonTokenType.EndArray)
                items.Add(Node(ref r));
            return new JArr(items);
        case JsonTokenType.String:
            return new JStr(r.GetString()!);
        case JsonTokenType.Number:
            if (r.ValueSpan.IndexOfAny("."u8) >= 0 || r.ValueSpan.IndexOfAny("eE"u8) >= 0 || !r.TryGetInt64(out long v))
                throw new JsonException("a number that is not a 64-bit integer");
            return new JInt(v);
        case JsonTokenType.True:
            return new JBool(true);
        case JsonTokenType.False:
            return new JBool(false);
        case JsonTokenType.Null:
            return new JNull();
        default:
            throw new JsonException($"unexpected {r.TokenType}");
        }
    }

    /// <summary>The canonical bytes of a tree: tools/pc/release_manifest.py canonical().</summary>
    public static byte[] Canonical(JNode n)
    {
        var sb = new StringBuilder();
        Write(sb, n, 0);
        sb.Append('\n');
        return Encoding.ASCII.GetBytes(sb.ToString());
    }

    public static string Text(JNode n)
    {
        var sb = new StringBuilder();
        Write(sb, n, 0);
        return sb.ToString();
    }

    static void Write(StringBuilder sb, JNode n, int level)
    {
        switch (n) {
        case JObj o when o.Members.Count == 0:
            sb.Append("{}");
            break;
        case JObj o:
            sb.Append('{');
            bool first = true;
            foreach (var (k, v) in o.Members.OrderBy(m => m.Key, StringComparer.Ordinal)) {
                sb.Append(first ? "" : ",").Append('\n').Append(' ', level + 1);
                first = false;
                Str(sb, k);
                sb.Append(": ");
                Write(sb, v, level + 1);
            }
            sb.Append('\n').Append(' ', level).Append('}');
            break;
        case JArr a when a.Items.Count == 0:
            sb.Append("[]");
            break;
        case JArr a:
            sb.Append('[');
            for (int i = 0; i < a.Items.Count; i++) {
                sb.Append(i == 0 ? "" : ",").Append('\n').Append(' ', level + 1);
                Write(sb, a.Items[i], level + 1);
            }
            sb.Append('\n').Append(' ', level).Append(']');
            break;
        case JStr s:
            Str(sb, s.Value);
            break;
        case JInt i:
            sb.Append(i.Value.ToString(System.Globalization.CultureInfo.InvariantCulture));
            break;
        case JBool b:
            sb.Append(b.Value ? "true" : "false");
            break;
        default:
            sb.Append("null");
            break;
        }
    }

    // Python's ensure_ascii escapes: \" \\ \n \r \t \b \f, any other character outside ' '..'~' as \u00xx (lower case)
    static void Str(StringBuilder sb, string s)
    {
        sb.Append('"');
        foreach (var c in s) {
            switch (c) {
            case '"': sb.Append("\\\""); break;
            case '\\': sb.Append("\\\\"); break;
            case '\n': sb.Append("\\n"); break;
            case '\r': sb.Append("\\r"); break;
            case '\t': sb.Append("\\t"); break;
            case '\b': sb.Append("\\b"); break;
            case '\f': sb.Append("\\f"); break;
            default:
                if (c is < ' ' or > '~')
                    sb.Append("\\u").Append(((int)c).ToString("x4", System.Globalization.CultureInfo.InvariantCulture));
                else
                    sb.Append(c);
                break;
            }
        }
        sb.Append('"');
    }
}
