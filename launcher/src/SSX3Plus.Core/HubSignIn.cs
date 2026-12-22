// Round AV3 (DESIGN.md 7.3; port/ANTIVIRUS.md 8; online/HUB.md 16.6): the online sign-in is the launcher's. The game's
// release exe keeps no credentials (no Credential Manager call, no DPAPI, no Discord sign-in screen): the launcher
// signs in with the hub's device flow (the browser page with a code, the poll), keeps the refresh token where the game
// kept it (Windows Credential Manager, the generic credential "SSX3+ online sign-in <16 hex>" of the save folder, user
// "SSX3+": a player signed in by an earlier game stays signed in), does every renewal, and answers the game's requests
// over a private channel at Play (GameChannel in Game.cs): the game gets the hub's renewal answer without the refresh
// token, so its access tokens live in its memory only. Renewals are serialised across processes by a named mutex (the
// store is read again before each one), so two launchers, or a launcher and an older game, never spend one token
// twice. No token is ever logged, put on a command line, in the environment or in a file of ours.
using System.Net.Http.Headers;
using System.Runtime.InteropServices;
using System.Runtime.Versioning;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

namespace SSX3Plus.Core;

/// <summary>The stored sign-in, in the game's text since round H5 ("ssx3-session 1", "service S", "refresh T"),
/// with the launcher's "name N" line (the rider name the home screen shows; earlier games ignore it).</summary>
public sealed record StoredSession(string Service, string Refresh, string Name = "")
{
    public const string Header = "ssx3-session 1";

    public string Text =>
        $"{Header}\nservice {Service}\nrefresh {Refresh}\n" + (Name.Length > 0 ? $"name {Name}\n" : "");

    /// <summary>The text's session, or null when it isn't one (hubstore.cpp's rules: the header first, then the
    /// "service " and "refresh " lines; CR tolerated).</summary>
    public static StoredSession? Parse(string text)
    {
        var lines = text.Replace("\r", "", StringComparison.Ordinal).Split('\n');
        if (lines.Length < 3 || lines[0] != Header)
            return null;
        string? Value(string key) =>
            lines.Skip(1).FirstOrDefault(l => l.StartsWith(key + " ", StringComparison.Ordinal))?[(key.Length + 1)..];
        var svc = Value("service");
        var refresh = Value("refresh");
        var name = Value("name") ?? "";
        if (string.IsNullOrEmpty(svc) || string.IsNullOrEmpty(refresh) || refresh.Length >= 384)
            return null;
        return new StoredSession(svc, refresh, SignInNames.IsRiderName(name) ? name : "");
    }
}

/// <summary>The names the launcher shares with the game.</summary>
public static class SignInNames
{
    /// <summary>The game's save folder (host/plat/savefs.c SaveFsRootNow): SSX3_SAVE_DIR as it is, else
    /// %APPDATA%\SSX3 (Linux: XDG_DATA_HOME/ssx3, else ~/.local/share/ssx3).</summary>
    public static string SaveRoot()
    {
        var dir = Environment.GetEnvironmentVariable("SSX3_SAVE_DIR");
        if (!string.IsNullOrEmpty(dir))
            return dir;
        if (OperatingSystem.IsWindows()) {
            var app = Environment.GetEnvironmentVariable("APPDATA");
            if (string.IsNullOrEmpty(app))
                app = Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData);
            return app + "\\SSX3";
        }
        var xdg = Environment.GetEnvironmentVariable("XDG_DATA_HOME");
        return string.IsNullOrEmpty(xdg)
            ? (Environment.GetEnvironmentVariable("HOME") ?? "/") + "/.local/share/ssx3" : xdg + "/ssx3";
    }

    /// <summary>The credential's target name (pc/hub/hubstore.cpp Target, round LT): "SSX3+ online sign-in " and 16 hex
    /// digits, FNV-1a 64 of the save folder's UTF-8 bytes, ASCII lower-cased, '/' as '\', no trailing
    /// separator.</summary>
    public static string Target(string saveRoot)
    {
        ulong h = 14695981039346656037UL;
        var b = Encoding.UTF8.GetBytes(saveRoot.TrimEnd('\\', '/'));
        foreach (var x in b) {
            byte c = x == '/' ? (byte)'\\' : x is >= (byte)'A' and <= (byte)'Z' ? (byte)(x + 32) : x;
            h = (h ^ c) * 1099511628211UL;
        }
        return "SSX3+ online sign-in " + h.ToString("x16", System.Globalization.CultureInfo.InvariantCulture);
    }

    /// <summary>The hub's address as the game writes it (pc/hub/hubhttp.cpp's HttpBackend: "https://host:port", or
    /// "host:port" for http): the stored token's service, and the channel's hello.</summary>
    public static string Service(Uri origin) =>
        (origin.Scheme == Uri.UriSchemeHttps ? "https://" : "") + origin.Host + ":"
        + origin.Port.ToString(System.Globalization.CultureInfo.InvariantCulture);

    /// <summary>A rider name as the hub allows them (3-12 letters, digits, '-', '_').</summary>
    public static bool IsRiderName(string? s) =>
        s is { Length: >= 3 and <= 12 } && s.All(c => c is >= 'a' and <= 'z' or >= 'A' and <= 'Z' or >= '0' and <= '9'
                                                           or '-' or '_');
}

/// <summary>Where the sign-in is kept.</summary>
public interface ISessionStore
{
    /// <summary>For the log: where it is kept (never the token).</summary>
    string Describe { get; }
    /// <summary>The stored sign-in, or null (none, or not readable: then deleted and <paramref name="problem"/>
    /// says why).</summary>
    StoredSession? Load(out string? problem);
    void Save(StoredSession s);
    /// <summary>Deletes it; true when there was one.</summary>
    bool Delete();
}

/// <summary>The store of this platform: Credential Manager on Windows, else the game's owner-only file.</summary>
public static class SessionStores
{
    public static ISessionStore ForThisPlatform(string saveRoot) =>
        OperatingSystem.IsWindows() ? new CredentialSessionStore(SignInNames.Target(saveRoot))
                                    : new OwnerFileSessionStore(Path.Combine(saveRoot, "pc", "online_session.bin"));
}

/// <summary>Windows Credential Manager (advapi32 CredReadW / CredWriteW / CredDeleteW / CredFree through
/// LibraryImport, resolved at run time): the game's credential since round LT, CRED_PERSIST_LOCAL_MACHINE, user name
/// "SSX3+"; Windows encrypts the blob for the current user.</summary>
[SupportedOSPlatform("windows")]
public sealed partial class CredentialSessionStore(string target) : ISessionStore
{
    const uint Generic = 1, PersistLocalMachine = 2, NotFound = 1168;

    public string Target { get; } = target;
    public string Describe => "Windows Credential Manager";

    public unsafe StoredSession? Load(out string? problem)
    {
        problem = null;
        if (!CredReadW(Target, Generic, 0, out var p)) {
            int e = Marshal.GetLastPInvokeError();
            if (e != NotFound) {
                problem = $"Credential Manager error {e}";
                Delete();
            }
            return null;
        }
        try {
            var c = (Credential*)p;
            var blob = new Span<byte>(c->Blob, (int)c->BlobSize);
            var text = Encoding.UTF8.GetString(blob);
            blob.Clear();
            var s = StoredSession.Parse(text);
            if (s is null) {
                problem = "the stored sign-in isn't one";
                Delete();
            }
            return s;
        } finally {
            CredFree(p);
        }
    }

    public unsafe void Save(StoredSession s)
    {
        var bytes = Encoding.UTF8.GetBytes(s.Text);
        try {
            fixed (char* t = Target)
            fixed (char* u = "SSX3+")
            fixed (char* comment = "SSX3+: the online sign-in (a refresh token); signing out removes it")
            fixed (byte* b = bytes) {
                var c = new Credential {
                    Type = Generic, TargetName = t, Comment = comment, BlobSize = (uint)bytes.Length, Blob = b,
                    Persist = PersistLocalMachine, UserName = u,
                };
                if (!CredWriteW(ref c, 0))
                    throw new IOException("Credential Manager refused the sign-in (error "
                                          + $"{Marshal.GetLastPInvokeError()})");
            }
        } finally {
            CryptographicOperations.ZeroMemory(bytes);
        }
    }

    public bool Delete() => CredDeleteW(Target, Generic, 0);

    [StructLayout(LayoutKind.Sequential)]
    unsafe struct Credential
    {
        public uint Flags, Type;
        public char* TargetName, Comment;
        public uint LastWrittenLow, LastWrittenHigh;
        public uint BlobSize;
        public byte* Blob;
        public uint Persist, AttributeCount;
        public nint Attributes;
        public char* TargetAlias, UserName;
    }

    [LibraryImport("advapi32.dll", EntryPoint = "CredReadW", SetLastError = true,
                   StringMarshalling = StringMarshalling.Utf16)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool CredReadW(string target, uint type, uint flags, out nint credential);

    [LibraryImport("advapi32.dll", EntryPoint = "CredWriteW", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool CredWriteW(ref Credential credential, uint flags);

    [LibraryImport("advapi32.dll", EntryPoint = "CredDeleteW", SetLastError = true,
                   StringMarshalling = StringMarshalling.Utf16)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool CredDeleteW(string target, uint type, uint flags);

    [LibraryImport("advapi32.dll", EntryPoint = "CredFree")]
    private static partial void CredFree(nint buffer);
}

/// <summary>The game's Linux file (hubstore.cpp): &lt;save folder&gt;/pc/online_session.bin, mode 0600 (the tests'
/// store; not Windows).</summary>
[UnsupportedOSPlatform("windows")]
public sealed class OwnerFileSessionStore(string path) : ISessionStore
{
    public string Path { get; } = path;
    public string Describe => "a file only this user can read (not Windows)";

    public StoredSession? Load(out string? problem)
    {
        problem = null;
        byte[]? raw;
        try {
            raw = AtomicFile.ReadSmall(Path);
        } catch (Exception e) when (e is IOException or UnauthorizedAccessException or MalformedFileException) {
            problem = $"the sign-in file can't be read ({e.GetType().Name})";
            Delete();
            return null;
        }
        if (raw is null)
            return null;
        var s = StoredSession.Parse(Encoding.UTF8.GetString(raw));
        CryptographicOperations.ZeroMemory(raw);
        if (s is null || (File.GetUnixFileMode(Path) & (UnixFileMode.GroupRead | UnixFileMode.OtherRead)) != 0) {
            problem = s is null ? "the sign-in file isn't one" : "the sign-in file is readable by others";
            Delete();
            return null;
        }
        return s;
    }

    public void Save(StoredSession s)
    {
        Directory.CreateDirectory(System.IO.Path.GetDirectoryName(System.IO.Path.GetFullPath(Path))!);
        var tmp = Path + ".tmp";
        if (File.Exists(tmp))
            File.Delete(tmp);
        using (var fs = new FileStream(tmp, new FileStreamOptions {
                   Mode = FileMode.CreateNew, Access = FileAccess.Write, Share = FileShare.None,
                   UnixCreateMode = UnixFileMode.UserRead | UnixFileMode.UserWrite })) {
            fs.Write(Encoding.UTF8.GetBytes(s.Text));
            fs.Flush(true);
        }
        File.Move(tmp, Path, true);
    }

    public bool Delete()
    {
        if (!File.Exists(Path))
            return false;
        File.Delete(Path);
        return true;
    }
}

/// <summary>A hub answer: its status (0: not reached) and body.</summary>
public readonly record struct HubReply(int Status, byte[] Body)
{
    public static readonly HubReply Unreached = new(0, "{}"u8.ToArray());
}

/// <summary>The hub's sign-in calls (HUB.md 16.1).</summary>
public interface IHubAuthApi
{
    /// <summary>POST /v1/auth/device {"provider":"discord"}.</summary>
    Task<HubReply> DeviceAsync(CancellationToken ct);
    /// <summary>POST /v1/auth/device/token {device_code}.</summary>
    Task<HubReply> DeviceTokenAsync(string deviceCode, CancellationToken ct);
    /// <summary>POST /v1/auth/refresh {refresh[, boot]}: rotation.</summary>
    Task<HubReply> RefreshAsync(string refresh, bool boot, CancellationToken ct);
    /// <summary>POST /v1/auth/logout {refresh}: the family revoked.</summary>
    Task<HubReply> LogoutAsync(string refresh, CancellationToken ct);
}

/// <summary>The calls over HTTP(S) to the launcher's origin, no redirect followed, with X-SSX3-Build (the installed
/// game's id: every /v1 call needs it).</summary>
public sealed class HttpHubAuthApi(HttpClient http, Uri origin, Func<string> build) : IHubAuthApi
{
    static readonly TimeSpan RequestTimeout = TimeSpan.FromSeconds(15);

    public Task<HubReply> DeviceAsync(CancellationToken ct) =>
        PostAsync("/v1/auth/device", w => w.WriteString("provider", "discord"), ct);

    public Task<HubReply> DeviceTokenAsync(string deviceCode, CancellationToken ct) =>
        PostAsync("/v1/auth/device/token", w => w.WriteString("device_code", deviceCode), ct);

    public Task<HubReply> RefreshAsync(string refresh, bool boot, CancellationToken ct) =>
        PostAsync("/v1/auth/refresh", w => {
            w.WriteString("refresh", refresh);
            if (boot)
                w.WriteBoolean("boot", true);
        }, ct);

    public Task<HubReply> LogoutAsync(string refresh, CancellationToken ct) =>
        PostAsync("/v1/auth/logout", w => w.WriteString("refresh", refresh), ct);

    async Task<HubReply> PostAsync(string path, Action<Utf8JsonWriter> fields, CancellationToken ct)
    {
        var body = new MemoryStream();
        using (var w = new Utf8JsonWriter(body)) {
            w.WriteStartObject();
            fields(w);
            w.WriteEndObject();
        }
        var bytes = body.ToArray();
        using var req = new HttpRequestMessage(HttpMethod.Post, new Uri(origin, path)) {
            Content = new ByteArrayContent(bytes),
        };
        req.Content.Headers.ContentType = new MediaTypeHeaderValue("application/json");
        req.Headers.Accept.ParseAdd("application/json");
        req.Headers.Add("X-SSX3-Build", build());
        using var cts = CancellationTokenSource.CreateLinkedTokenSource(ct);
        cts.CancelAfter(RequestTimeout);
        try {
            using var r = await http.SendAsync(req, HttpCompletionOption.ResponseContentRead, cts.Token)
                                    .ConfigureAwait(false);
            var reply = await r.Content.ReadAsByteArrayAsync(cts.Token).ConfigureAwait(false);
            return new HubReply((int)r.StatusCode, reply.Length <= 60000 ? reply : "{}"u8.ToArray());
        } catch (Exception x) when (x is HttpRequestException or IOException
                                    || x is OperationCanceledException && !ct.IsCancellationRequested) {
            return HubReply.Unreached;
        } finally {
            CryptographicOperations.ZeroMemory(bytes);
        }
    }
}

/// <summary>Where the sign-in stands (the home screen's SSX 3 Online panel).</summary>
public enum SignInState { Off, SignedOut, Checking, Starting, Code, SignedIn }

/// <summary>The panel's data: the state, the rider name, the code while it is shown and when it expires, whether the
/// browser was opened, and a plain-text detail (why a sign-in ended, or the hub is not reached).</summary>
public sealed record SignInView(SignInState State, string Name = "", string UserCode = "",
                                DateTimeOffset Expires = default, bool Opened = false, string Detail = "")
{
    public static readonly SignInView Off = new(SignInState.Off);
    public static readonly SignInView SignedOut = new(SignInState.SignedOut);

    /// <summary>A code asked for or shown: the poll runs.</summary>
    public bool Running => State is SignInState.Starting or SignInState.Code;
}

/// <summary>The launcher's sign-in: the stored refresh token, its renewals (the game's through the channel), the
/// device flow and the sign-out.</summary>
public sealed class HubSession(IHubAuthApi api, ISessionStore store, string service, Action<string> log,
                               Func<DateTimeOffset>? now = null,
                               Func<TimeSpan, CancellationToken, Task>? delay = null)
{
    /// <summary>What the game is told when the launcher holds no sign-in (the hub's refusal's shape).</summary>
    public const string NoSignInBody =
        "{\"error\":\"signed_out\",\"message\":\"Sign in on the SSX3+ launcher to play online.\"}";

    readonly Func<DateTimeOffset> _now = now ?? (() => DateTimeOffset.UtcNow);
    readonly Func<TimeSpan, CancellationToken, Task> _delay = delay ?? Task.Delay;
    readonly Lock _lock = new();
    readonly string _mutexName = "Local\\SSX3Plus.SignIn." + Convert.ToHexString(
        SHA256.HashData(Encoding.UTF8.GetBytes(service + "\n" + store.Describe)))[..16];
    SignInView _view = SignInView.SignedOut;

    public string Service => service;
    public ISessionStore Store => store;
    /// <summary>The device flow's page while a code is shown.</summary>
    public Uri? Page { get; private set; }
    public event Action<SignInView>? Changed;

    public SignInView View
    {
        get {
            lock (_lock)
                return _view;
        }
    }

    void Set(SignInView v)
    {
        lock (_lock)
            _view = v;
        Changed?.Invoke(v);
    }

    /// <summary>The stored sign-in for this service, or null (one for another service reads as none).</summary>
    public StoredSession? Stored()
    {
        var s = store.Load(out var problem);
        if (problem is not null)
            log($"sign-in: {problem}: forgotten");
        return s is not null && s.Service == service ? s : null;
    }

    /// <summary>The view from the store alone (the start, a game's end): signed in with the stored name, or
    /// signed out (round LC1: still with its reason, when one is known).</summary>
    public SignInView FromStore()
    {
        var s = Stored();
        var v = s is not null ? new SignInView(SignInState.SignedIn, s.Name)
            : View.State == SignInState.SignedOut ? View : SignInView.SignedOut;
        if (!View.Running)
            Set(v);
        return v;
    }

    /// <summary>One renewal under the cross-process mutex (the store read again first, the rotated token written
    /// before the mutex is released). -> the hub's answer with "refresh" taken out of its body; 401 with
    /// <see cref="NoSignInBody"/> when nothing is stored; status 0 when the hub isn't reached.</summary>
    public Task<HubReply> RenewAsync(bool boot, CancellationToken ct = default) => Task.Run(() => {
        using var m = new Mutex(false, _mutexName);
        bool owned = false;
        try {
            try {
                owned = m.WaitOne(TimeSpan.FromSeconds(30));
            } catch (AbandonedMutexException) {
                owned = true;
            }
            var s = Stored();
            if (s is null)
                return new HubReply(401, Encoding.UTF8.GetBytes(NoSignInBody));
            var r = api.RefreshAsync(s.Refresh, boot, ct).GetAwaiter().GetResult();
            if (r.Status == 200) {
                var (body, refresh, name) = TakeRefresh(r.Body);
                if (refresh is null) {
                    log("sign-in: the hub's renewal had no refresh token: not used");
                    return HubReply.Unreached;
                }
                store.Save(new StoredSession(service, refresh, name ?? s.Name));
                log($"sign-in: renewed{(boot ? " (the game's first)" : "")}");
                if (!View.Running)
                    Set(new SignInView(SignInState.SignedIn, name ?? s.Name));
                return new HubReply(200, body);
            }
            if (r.Status is 400 or 401 or 403) {
                store.Delete();
                log($"sign-in: the hub refused the renewal (HTTP {r.Status}): forgotten");
                if (!View.Running)
                    Set(SignInView.SignedOut with { Detail = Message(r.Body) ?? "Your sign-in ended. Sign in again." });
            } else {
                log("sign-in: the renewal didn't go through ("
                    + (r.Status == 0 ? "the hub isn't reached" : $"HTTP {r.Status}") + ")");
            }
            return r;
        } finally {
            if (owned)
                m.ReleaseMutex();
        }
    }, ct);

    /// <summary>Sign out: the hub revokes the sign-in (a family), and this PC forgets it whatever the hub
    /// says.</summary>
    public async Task<HubReply> SignOutAsync(CancellationToken ct = default)
    {
        var s = Stored();
        var r = s is null ? new HubReply(200, "{}"u8.ToArray())
                          : await api.LogoutAsync(s.Refresh, ct).ConfigureAwait(false);
        store.Delete();
        log($"sign-in: signed out (the hub said {r.Status})");
        Set(SignInView.SignedOut);
        return new HubReply(r.Status, "{}"u8.ToArray());
    }

    /// <summary>The hub revoked the sign-in (the game saw it on its stream): forgotten here.</summary>
    public void Forget()
    {
        if (store.Delete())
            log("sign-in: the game reports the hub ended it: forgotten");
        Set(SignInView.SignedOut with { Detail = "You were signed out. Sign in again." });
    }

    /// <summary>The device flow (HUB.md 16.1): a code, the page, the poll at the hub's interval until the player
    /// confirms or declines, the code expires or the player cancels.</summary>
    public async Task<SignInView> SignInAsync(CancellationToken ct)
    {
        Page = null;
        Set(new SignInView(SignInState.Starting));
        try {
            var r = await api.DeviceAsync(ct).ConfigureAwait(false);
            string? device = null, user = null, page = null;
            int interval = 5, expires = 600;
            if (r.Status == 200)
                try {
                    using var j = JsonDocument.Parse(r.Body);
                    var o = j.RootElement;
                    device = o.GetProperty("device_code").GetString();
                    user = o.GetProperty("user_code").GetString();
                    page = o.TryGetProperty("verify_url_complete", out var p) ? p.GetString()
                                                                              : o.GetProperty("verify_url").GetString();
                    interval = o.TryGetProperty("interval", out var i) ? i.GetInt32() : 5;
                    expires = o.TryGetProperty("expires_in", out var e) ? e.GetInt32() : 600;
                } catch (Exception x) when (x is JsonException or KeyNotFoundException or InvalidOperationException
                                            or FormatException) {
                    device = null;
                }
            if (r.Status != 200 || string.IsNullOrEmpty(device) || user is null
                || !Uri.TryCreate(page, UriKind.Absolute, out var pageUri)
                || pageUri.Scheme != Uri.UriSchemeHttps && pageUri.Scheme != Uri.UriSchemeHttp) {
                log($"sign-in: no code from the hub ({(r.Status == 0 ? "not reached" : $"HTTP {r.Status}")})");
                return End(SignInView.SignedOut with {
                    Detail = r.Status == 0 ? "Can't reach SSX 3 Online."
                                           : Message(r.Body) ?? "SSX 3 Online refused the sign-in." });
            }
            var deadline = _now() + TimeSpan.FromSeconds(Math.Clamp(expires, 30, 3600));
            var every = TimeSpan.FromSeconds(Math.Clamp(interval, 1, 30));
            Page = pageUri;
            log($"sign-in: a code from the hub (it works for {expires / 60} minutes; polled every "
                + $"{every.TotalSeconds:0} s)");
            Set(new SignInView(SignInState.Code, UserCode: user, Expires: deadline));
            int offline = 0;
            for (;;) {
                await _delay(every, ct).ConfigureAwait(false);
                if (_now() >= deadline) {
                    log("sign-in: the code expired");
                    return End(SignInView.SignedOut with { Detail = "The code expired. Sign in again for a new one." });
                }
                var t = await api.DeviceTokenAsync(device, ct).ConfigureAwait(false);
                if (t.Status == 0) {
                    if (offline++ == 0)
                        Set(View with { Detail = "Can't reach SSX 3 Online: still trying." });
                    continue;
                }
                if (offline > 0) {
                    offline = 0;
                    Set(View with { Detail = "" });
                }
                if (t.Status == 428)
                    continue;
                if (t.Status == 200) {
                    var (_, refresh, name) = TakeRefresh(t.Body);
                    if (refresh is null)
                        return End(SignInView.SignedOut with { Detail = "SSX 3 Online's answer had no sign-in." });
                    try {
                        store.Save(new StoredSession(service, refresh, name ?? ""));
                    } catch (IOException x) {
                        log($"sign-in: not stored: {x.Message}");
                        return End(SignInView.SignedOut with { Detail = "The launcher couldn't keep the sign-in on "
                                                                         + "this PC." });
                    }
                    log("sign-in: signed in" + (name is null ? " (no rider name yet: the game asks for one)" : ""));
                    return End(new SignInView(SignInState.SignedIn, name ?? ""));
                }
                log($"sign-in: the hub ended the code (HTTP {t.Status})");
                return End(SignInView.SignedOut with {
                    Detail = t.Status == 403 ? "The sign-in was declined."
                             : t.Status == 410 ? "The code expired. Sign in again for a new one."
                             : Message(t.Body) ?? "SSX 3 Online refused the sign-in." });
            }
        } catch (OperationCanceledException) when (ct.IsCancellationRequested) {
            log("sign-in: cancelled (the code expires unused)");
            return End(FromStoreView());
        }
    }

    /// <summary>The browser was opened for the code (the panel's text).</summary>
    public void MarkOpened()
    {
        var v = View;
        if (v.State == SignInState.Code && !v.Opened)
            Set(v with { Opened = true });
    }

    SignInView FromStoreView() =>
        Stored() is { } s ? new SignInView(SignInState.SignedIn, s.Name) : SignInView.SignedOut;

    SignInView End(SignInView v)
    {
        Page = null;
        Set(v);
        return v;
    }

    /// <summary>A hub reply's body without its "refresh" member (written again member by member, so nothing else
    /// changes), the refresh token, and the rider name when the account has one (me.name with me.name_set).</summary>
    public static (byte[] Body, string? Refresh, string? Name) TakeRefresh(byte[] body)
    {
        try {
            using var j = JsonDocument.Parse(body);
            if (j.RootElement.ValueKind != JsonValueKind.Object)
                return (body, null, null);
            string? refresh = null, name = null;
            var o = new MemoryStream();
            using (var w = new Utf8JsonWriter(o)) {
                w.WriteStartObject();
                foreach (var p in j.RootElement.EnumerateObject()) {
                    if (p.NameEquals("refresh")) {
                        refresh = p.Value.ValueKind == JsonValueKind.String ? p.Value.GetString() : null;
                        continue;
                    }
                    if (p.NameEquals("me") && p.Value.ValueKind == JsonValueKind.Object
                        && p.Value.TryGetProperty("name", out var n) && n.ValueKind == JsonValueKind.String
                        && (!p.Value.TryGetProperty("name_set", out var set) || set.ValueKind == JsonValueKind.True))
                        name = SignInNames.IsRiderName(n.GetString()) ? n.GetString() : null;
                    p.WriteTo(w);
                }
                w.WriteEndObject();
            }
            return (o.ToArray(), string.IsNullOrEmpty(refresh) ? null : refresh, name);
        } catch (JsonException) {
            return (body, null, null);
        }
    }

    /// <summary>A refusal's "message" as plain text (at most 200 characters), or null.</summary>
    public static string? Message(byte[] body)
    {
        try {
            using var j = JsonDocument.Parse(body);
            if (j.RootElement.ValueKind == JsonValueKind.Object && j.RootElement.TryGetProperty("message", out var m)
                && m.ValueKind == JsonValueKind.String && OnlineStatus.Clean(m.GetString()) is { Length: > 0 } t)
                return t;
        } catch (JsonException) {
        }
        return null;
    }
}

/// <summary>The channel's protocol, the launcher's side (pc/launcher.h): one answer line per request line.</summary>
public static class ChannelProtocol
{
    /// <summary>The answer to <paramref name="line"/> (no newline in either); null ends the channel (not the
    /// protocol).</summary>
    public static async Task<string?> AnswerAsync(string line, HubSession hub, Action<string> log)
    {
        switch (line) {
        case "hello 1":
            return $"hello 1 {(hub.Stored() is null ? "signed-out" : "signed-in")} {hub.Service}";
        case "renew":
        case "renew boot":
            var r = await hub.RenewAsync(line == "renew boot").ConfigureAwait(false);
            return Reply(r);
        case "logout":
            return Reply(await hub.SignOutAsync().ConfigureAwait(false));
        case "forget":
            hub.Forget();
            return "reply 200 {}";
        default:
            log($"channel: a line it doesn't know ({Math.Min(line.Length, 999)} characters): closed");
            return null;
        }
    }

    static string Reply(HubReply r)
    {
        var body = Encoding.UTF8.GetString(r.Body).Replace("\r", "", StringComparison.Ordinal)
                                                  .Replace("\n", "", StringComparison.Ordinal);
        try {
            return $"reply {r.Status.ToString(System.Globalization.CultureInfo.InvariantCulture)} "
                   + (body.Length > 0 ? body : "{}");
        } finally {
            CryptographicOperations.ZeroMemory(r.Body);
        }
    }
}
