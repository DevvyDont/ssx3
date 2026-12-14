// Round L1d (DESIGN.md 2.4 and its "As built" contract, round LW): linking this PC on the website, in RFC 8628's
// shape. POST /get/link/start gives a link code (the launcher's secret for polling, `lc_`...) and a user code
// (XXXX-XXXX, what the tester checks on the website); the launcher shows the user code, opens <origin>/link?code=...
// in the browser when the tester asks, and polls POST /get/link/token at the interval: 428 pending, 403 declined,
// 410 expired (or used), 503 try later, 200 the key. DELETE /get/link with the key unlinks it. Every request goes to
// the compiled-in origin only, never redirected (R-10). No key, link code or user code is ever logged: the log names
// a link by the account page's "PC <8 hex>" only.
using System.Net;
using System.Net.Http.Headers;
using System.Text;
using System.Text.Json;

namespace SSX3Plus.Core;

/// <summary>Where a link stands (the link screen's states).</summary>
public enum LinkState { Idle, Starting, Code, Linked, Declined, Expired, Offline, Unavailable, Failed }

/// <summary>The link screen's data: the state, the user code while it is shown, when it expires, whether the
/// launcher opened the website, a plain-text detail, and the linked PC's name.</summary>
public sealed record LinkView(LinkState State, string UserCode = "", DateTimeOffset Expires = default,
                              bool Opened = false, string Detail = "", string Pc = "", int Minutes = 10)
{
    public static readonly LinkView Idle = new(LinkState.Idle);

    /// <summary>Still going: a code asked for or shown, the poll running.</summary>
    public bool Running => State is LinkState.Starting or LinkState.Code;
}

/// <summary>/get/link/start's answer.</summary>
public sealed record LinkStart(string LinkCode, string UserCode, TimeSpan Interval, TimeSpan ExpiresIn);

/// <summary>Why /get/link/start gave no code.</summary>
public enum StartProblem { DownloadsOff, Busy, TooMany, Unreachable, Refused }

public sealed class LinkStartException(StartProblem problem, string message, Exception? inner = null)
    : Exception(message, inner)
{
    public StartProblem Problem { get; } = problem;
}

/// <summary>One poll's answer.</summary>
public enum PollAnswer { Pending, SlowDown, TryLater, Unreachable, Declined, Expired, Key, Refused }

public readonly record struct PollResult(PollAnswer Answer, string? Key = null, string Detail = "");

/// <summary>DELETE /get/link's answer: unlinked (204), ended already (401), or not told.</summary>
public enum UnlinkAnswer { Unlinked, EndedAlready, Unreachable, Refused }

/// <summary>The website's three link endpoints.</summary>
public interface ILinkApi
{
    Task<LinkStart> StartAsync(CancellationToken ct);
    Task<PollResult> PollAsync(string linkCode, CancellationToken ct);
    Task<UnlinkAnswer> UnlinkAsync(string key, CancellationToken ct);
    /// <summary>The page the tester opens: the origin's /link with the code filled in.</summary>
    Uri VerifyPage(string userCode);
}

/// <summary>The link endpoints over HTTP(S) on the launcher's origin; no redirect followed.</summary>
public sealed class HttpLinkApi(HttpClient http, Uri origin) : ILinkApi
{
    static readonly TimeSpan RequestTimeout = TimeSpan.FromSeconds(15);

    /// <summary>The user code's shape: two groups of 4 letters (the hub's 20 consonants, any case).</summary>
    public static bool IsUserCode(string? s) =>
        s is { Length: 9 } && s[4] == '-' && s.Remove(4, 1).All(c => c is >= 'A' and <= 'Z' or >= 'a' and <= 'z');

    public Uri VerifyPage(string userCode) =>
        new(origin, "/link?code=" + Uri.EscapeDataString(userCode.ToUpperInvariant()));

    public async Task<LinkStart> StartAsync(CancellationToken ct)
    {
        HttpResponseMessage r;
        try {
            r = await SendAsync(new HttpRequestMessage(HttpMethod.Post, new Uri(origin, "/get/link/start")), ct)
                .ConfigureAwait(false);
        } catch (Exception x) when (Offline(x, ct)) {
            throw new LinkStartException(StartProblem.Unreachable, Why(x), x);
        }
        using (r) {
            int c = (int)r.StatusCode;
            var (error, body) = await ReadAsync(r, ct).ConfigureAwait(false);
            switch (c) {
            case 200:
                break;
            case 404:
                throw new LinkStartException(error == "downloads_off" ? StartProblem.DownloadsOff
                                                                      : StartProblem.Refused, $"HTTP 404 {error}");
            case 503:
                throw new LinkStartException(StartProblem.Busy, $"HTTP 503 {error}");
            case 429:
                throw new LinkStartException(StartProblem.TooMany, "HTTP 429");
            default:
                throw new LinkStartException(StartProblem.Refused, c is >= 300 and < 400
                    ? $"a redirect (HTTP {c}), not followed" : $"HTTP {c} {error}".TrimEnd());
            }
            try {
                using var j = JsonDocument.Parse(body);
                var o = j.RootElement;
                var link = o.GetProperty("link_code").GetString();
                var user = o.GetProperty("user_code").GetString();
                int interval = o.GetProperty("interval").GetInt32(), expires = o.GetProperty("expires_in").GetInt32();
                if (!DownloadKey.IsSecret(link, "lc_") || !IsUserCode(user) || interval is < 1 or > 60
                    || expires is < 30 or > 3600)
                    throw new LinkStartException(StartProblem.Refused, "the website's answer isn't a link code");
                return new LinkStart(link!, user!.ToUpperInvariant(), TimeSpan.FromSeconds(Math.Max(interval, 2)),
                                     TimeSpan.FromSeconds(expires));
            } catch (Exception x) when (x is JsonException or KeyNotFoundException or InvalidOperationException
                                        or FormatException) {
                throw new LinkStartException(StartProblem.Refused, "the website's answer isn't a link code", x);
            }
        }
    }

    public async Task<PollResult> PollAsync(string linkCode, CancellationToken ct)
    {
        var json = "{\"link_code\":" + JsonSerializer.Serialize(linkCode, LinkJson.Default.String) + "}";
        var req = new HttpRequestMessage(HttpMethod.Post, new Uri(origin, "/get/link/token")) {
            Content = new StringContent(json, Encoding.UTF8, "application/json"),
        };
        HttpResponseMessage r;
        try {
            r = await SendAsync(req, ct).ConfigureAwait(false);
        } catch (Exception x) when (Offline(x, ct)) {
            return new PollResult(PollAnswer.Unreachable, Detail: Why(x));
        }
        using (r) {
            var (error, body) = await ReadAsync(r, ct).ConfigureAwait(false);
            switch ((int)r.StatusCode) {
            case 428: return new PollResult(PollAnswer.Pending);
            case 403: return new PollResult(PollAnswer.Declined, Detail: error);
            case 410: return new PollResult(PollAnswer.Expired, Detail: error);
            case 503: return new PollResult(PollAnswer.TryLater, Detail: error);
            case 429: return new PollResult(PollAnswer.SlowDown);
            case 200:
                try {
                    using var j = JsonDocument.Parse(body);
                    var key = j.RootElement.GetProperty("key").GetString();
                    if (DownloadKey.IsKey(key))
                        return new PollResult(PollAnswer.Key, key);
                } catch (Exception x) when (x is JsonException or KeyNotFoundException or InvalidOperationException) {
                }
                return new PollResult(PollAnswer.Refused, Detail: "the website's answer isn't a download key");
            default:
                return new PollResult(PollAnswer.Refused, Detail: $"HTTP {(int)r.StatusCode} {error}".TrimEnd());
            }
        }
    }

    public async Task<UnlinkAnswer> UnlinkAsync(string key, CancellationToken ct)
    {
        var req = new HttpRequestMessage(HttpMethod.Delete, new Uri(origin, "/get/link"));
        req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", key);
        try {
            using var r = await SendAsync(req, ct).ConfigureAwait(false);
            return (int)r.StatusCode switch {
                204 or 200 => UnlinkAnswer.Unlinked,
                401 => UnlinkAnswer.EndedAlready,
                _ => UnlinkAnswer.Refused,
            };
        } catch (Exception x) when (Offline(x, ct)) {
            return UnlinkAnswer.Unreachable;
        }
    }

    async Task<HttpResponseMessage> SendAsync(HttpRequestMessage req, CancellationToken ct)
    {
        using (req) {
            req.Headers.Accept.ParseAdd("application/json");
            using var cts = CancellationTokenSource.CreateLinkedTokenSource(ct);
            cts.CancelAfter(RequestTimeout);
            return await http.SendAsync(req, HttpCompletionOption.ResponseContentRead, cts.Token).ConfigureAwait(false);
        }
    }

    /// <summary>The body (at most 64 KiB) and its <c>error</c> word, if it is the website's JSON error.</summary>
    static async Task<(string Error, byte[] Body)> ReadAsync(HttpResponseMessage r, CancellationToken ct)
    {
        var body = await r.Content.ReadAsByteArrayAsync(ct).ConfigureAwait(false);
        if (body.Length > 65536)
            return ("", []);
        return (ErrorWord(body), body);
    }

    /// <summary>The website's <c>{"error": "word"}</c>, or "".</summary>
    public static string ErrorWord(byte[] body)
    {
        try {
            using var j = JsonDocument.Parse(body);
            if (j.RootElement.ValueKind == JsonValueKind.Object && j.RootElement.TryGetProperty("error", out var e)
                && e.GetString() is { Length: > 0 and <= 40 } w && w.All(c => c is >= 'a' and <= 'z' or '_'))
                return w;
        } catch (JsonException) {
        }
        return "";
    }

    static bool Offline(Exception x, CancellationToken ct) =>
        x is HttpRequestException or IOException || x is OperationCanceledException && !ct.IsCancellationRequested;

    static string Why(Exception x) => x is OperationCanceledException ? "timed out" : x.Message;
}

[System.Text.Json.Serialization.JsonSerializable(typeof(string))]
internal sealed partial class LinkJson : System.Text.Json.Serialization.JsonSerializerContext;

/// <summary>This session's download key: loaded once from the store, replaced by a link, dropped by a 401 or an
/// Unlink (DESIGN.md 2.4's end of a link).</summary>
public sealed class KeyHolder(IKeyStore store, Action<string> log)
{
    readonly Lock _lock = new();
    string? _key;
    bool _loaded;

    public IKeyStore Store => store;

    /// <summary>The key, or null (never linked, or the link ended).</summary>
    public string? Key
    {
        get {
            lock (_lock) {
                if (!_loaded) {
                    _loaded = true;
                    _key = store.Load(out var problem);
                    if (problem is not null)
                        log($"download key: {problem}: deleted; link this PC again");
                    log(_key is null ? "download key: none (this PC isn't linked)"
                                     : $"download key: {DownloadKey.PcName(_key)} ({store.Describe})");
                }
                return _key;
            }
        }
    }

    /// <summary>The website ended the link this session (a 401): Home says "Link this PC again".</summary>
    public bool Ended { get; private set; }

    /// <summary>The linked PC's name (the account page's), or "".</summary>
    public string Pc => Key is { } k ? DownloadKey.PcName(k) : "";

    /// <summary>A link's key: stored, then used.</summary>
    public void Set(string key)
    {
        store.Save(key);
        lock (_lock) {
            _key = key;
            _loaded = true;
            Ended = false;
        }
        log($"download key: {DownloadKey.PcName(key)} stored ({store.Describe})");
    }

    /// <summary>The website answered 401 to the key: the link has ended (an Unlink on the website, a ban, 90 days
    /// unused). The file is deleted; the next download asks for a new link.</summary>
    public void Rejected()
    {
        string? was;
        lock (_lock) {
            was = _key;
            _key = null;
            _loaded = true;
            if (was is null)
                return;
            Ended = true;
        }
        store.Delete();
        log($"download key: the website ended {DownloadKey.PcName(was)}'s link (HTTP 401): the key file is deleted; "
            + "link this PC again");
    }

    /// <summary>Unlink (Settings > Updates): DELETE /get/link with the key, then the file deleted whatever the website
    /// answered (unreached: the account page still lists the PC until it is unlinked there or 90 days pass).</summary>
    public async Task<(UnlinkAnswer Answer, string Pc)> UnlinkAsync(ILinkApi api, CancellationToken ct)
    {
        var k = Key;
        if (k is null)
            return (UnlinkAnswer.EndedAlready, "");
        var pc = DownloadKey.PcName(k);
        var a = await api.UnlinkAsync(k, ct).ConfigureAwait(false);
        lock (_lock) {
            _key = null;
            _loaded = true;
            Ended = false;
        }
        bool deleted = store.Delete();
        log($"unlink: {pc}: the website {a switch {
            UnlinkAnswer.Unlinked => "unlinked it",
            UnlinkAnswer.EndedAlready => "had ended it already",
            UnlinkAnswer.Unreachable => "didn't answer (the account page unlinks it too)",
            _ => "refused the request" }}; the key file {(deleted ? "is deleted" : "was gone")}");
        return (a, pc);
    }
}

/// <summary>One link (DESIGN.md 2.4 steps 1-5): a code, the poll at the website's interval until the tester links
/// or declines, the code expires or the player leaves (Later: the code expires unused on the website). Nothing of a
/// link is kept on disk but the key: a launcher restarted mid-link starts a new one.</summary>
public sealed class LinkFlow(ILinkApi api, KeyHolder keys, Action<string> log,
                             Func<DateTimeOffset>? now = null, Func<TimeSpan, CancellationToken, Task>? delay = null)
{
    readonly Func<DateTimeOffset> _now = now ?? (() => DateTimeOffset.UtcNow);
    readonly Func<TimeSpan, CancellationToken, Task> _delay = delay ?? Task.Delay;
    readonly Lock _lock = new();

    public LinkView View { get; private set; } = LinkView.Idle;
    /// <summary>Each change of <see cref="View"/> (from the flow's task: the UI posts it to its thread).</summary>
    public event Action<LinkView>? Changed;
    /// <summary>The page to open while a code is shown; null otherwise.</summary>
    public Uri? Page { get; private set; }
    /// <summary>Polls sent (the tests).</summary>
    public int Polls { get; private set; }

    /// <summary>The launcher opened the website for the tester (the waiting text).</summary>
    public void MarkOpened()
    {
        lock (_lock) {
            if (View.State != LinkState.Code || View.Opened)
                return;
        }
        Set(View with { Opened = true });
    }

    void Set(LinkView v)
    {
        lock (_lock)
            View = v;
        Changed?.Invoke(v);
    }

    /// <summary>Runs one link to its end; cancelled (Later, the window closed): back to Idle.</summary>
    public async Task<LinkView> RunAsync(CancellationToken ct)
    {
        Page = null;
        Set(new LinkView(LinkState.Starting));
        LinkStart s;
        try {
            s = await api.StartAsync(ct).ConfigureAwait(false);
        } catch (LinkStartException x) {
            log($"link: no code from the website: {x.Problem} ({x.Message})");
            return End(x.Problem switch {
                StartProblem.Unreachable => new LinkView(LinkState.Offline, Detail: x.Message),
                StartProblem.DownloadsOff => new LinkView(LinkState.Unavailable,
                    Detail: "The website's downloads are off for now. Try again later."),
                StartProblem.Busy or StartProblem.TooMany => new LinkView(LinkState.Unavailable,
                    Detail: "The website is busy. Try again in a minute."),
                _ => new LinkView(LinkState.Failed, Detail: x.Message),
            });
        } catch (OperationCanceledException) when (ct.IsCancellationRequested) {
            return Cancelled();
        }
        var deadline = _now() + s.ExpiresIn;
        var interval = s.Interval;
        Page = api.VerifyPage(s.UserCode);
        log($"link: a code from the website (it works for {s.ExpiresIn.TotalMinutes:0} minutes; polled every "
            + $"{interval.TotalSeconds:0} s)");
        Set(new LinkView(LinkState.Code, s.UserCode, deadline, Minutes: (int)Math.Ceiling(s.ExpiresIn.TotalMinutes)));
        int offline = 0;
        try {
            for (;;) {
                await _delay(interval, ct).ConfigureAwait(false);
                if (_now() >= deadline) {
                    log($"link: the code expired after {Polls} polls");
                    return End(new LinkView(LinkState.Expired));
                }
                Polls++;
                var r = await api.PollAsync(s.LinkCode, ct).ConfigureAwait(false);
                if (r.Answer != PollAnswer.Unreachable && offline > 0) {
                    log($"link: the website answers again (after {offline} polls without)");
                    offline = 0;
                    Set(View with { Detail = "" });
                }
                switch (r.Answer) {
                case PollAnswer.Pending:
                case PollAnswer.TryLater:
                    continue;
                case PollAnswer.SlowDown:
                    interval = TimeSpan.FromSeconds(Math.Min(60, interval.TotalSeconds + 5));
                    log($"link: the website asked to slow down: polled every {interval.TotalSeconds:0} s");
                    continue;
                case PollAnswer.Unreachable:
                    if (offline++ == 0) {
                        log($"link: can't reach the website ({r.Detail}); still polling until the code expires");
                        Set(View with { Detail = "Can't reach the website right now: still trying." });
                    }
                    continue;
                case PollAnswer.Declined:
                    log($"link: declined on the website ({r.Detail})");
                    return End(new LinkView(LinkState.Declined));
                case PollAnswer.Expired:
                    log($"link: the website says the code expired or was used ({r.Detail})");
                    return End(new LinkView(LinkState.Expired));
                case PollAnswer.Key:
                    try {
                        keys.Set(r.Key!);
                    } catch (Exception x) when (x is IOException or UnauthorizedAccessException or ArgumentException) {
                        log($"link: the key couldn't be stored: {x.GetType().Name}: {x.Message}");
                        return End(new LinkView(LinkState.Failed, Detail: "The launcher couldn't save the link on "
                                                + $"this PC ({x.Message})."));
                    }
                    log($"link: linked after {Polls} polls: {DownloadKey.PcName(r.Key!)}");
                    return End(new LinkView(LinkState.Linked, Pc: DownloadKey.PcName(r.Key!)));
                default:
                    log($"link: the website refused the poll ({r.Detail})");
                    return End(new LinkView(LinkState.Failed, Detail: r.Detail));
                }
            }
        } catch (OperationCanceledException) when (ct.IsCancellationRequested) {
            return Cancelled();
        }
    }

    LinkView End(LinkView v)
    {
        Page = null;
        Set(v);
        return v;
    }

    LinkView Cancelled()
    {
        log("link: left before linking (the code expires unused on the website)");
        return End(LinkView.Idle);
    }
}
