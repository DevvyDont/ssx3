// Round L1d (DESIGN.md 2.4, 8.3 test 7): the link's state machine (each poll answer, expiry, a cancelled link, a
// restart mid-link), the website's link endpoints over a fake handler, the key's store / load / delete (the owner-only
// file here; DPAPI on Windows), the Bearer header on every update request and the 401 / 404 / 429 / 503 answers, and
// no key, link code or user code in the launcher's log.
using System.Net;
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

/// <summary>A scripted website: Start's answer, then one poll answer per poll (the last one repeats).</summary>
sealed class ScriptedApi : ILinkApi
{
    public static readonly string LinkCode = "lc_" + new string('A', 40) + "xyz";
    public const string UserCode = "BCDF-GHJK";
    public LinkStartException? StartFails;
    public TimeSpan Interval = TimeSpan.FromSeconds(5), Expires = TimeSpan.FromMinutes(10);
    public readonly Queue<PollResult> Answers = new();
    public readonly List<string> Calls = [];
    public Action<int>? OnPoll;
    PollResult _last = new(PollAnswer.Pending);
    int _starts;

    public Task<LinkStart> StartAsync(CancellationToken ct)
    {
        Calls.Add("start");
        if (StartFails is not null)
            throw StartFails;
        _starts++;
        return Task.FromResult(new LinkStart(LinkCode[..^1] + _starts, UserCode, Interval, Expires));
    }

    public Task<PollResult> PollAsync(string linkCode, CancellationToken ct)
    {
        Calls.Add("poll " + linkCode[^1]);
        OnPoll?.Invoke(Calls.Count(c => c.StartsWith("poll", StringComparison.Ordinal)));
        if (Answers.Count > 0)
            _last = Answers.Dequeue();
        return Task.FromResult(_last);
    }

    public Task<UnlinkAnswer> UnlinkAsync(string key, CancellationToken ct)
    {
        Calls.Add("unlink " + DownloadKey.PcName(key));
        return Task.FromResult(UnlinkResult);
    }

    public UnlinkAnswer UnlinkResult = UnlinkAnswer.Unlinked;

    public Uri VerifyPage(string userCode) => new($"https://site.test/link?code={userCode}");
}

sealed class MemoryStore : IKeyStore
{
    public string? Stored;
    public bool FailSave;
    public string Describe => "memory";
    public string? Load(out string? problem)
    {
        problem = null;
        return Stored;
    }
    public void Save(string key)
    {
        if (FailSave)
            throw new IOException("disk says no");
        Stored = DownloadKey.IsKey(key) ? key : throw new ArgumentException("not a key");
    }
    public bool Delete()
    {
        bool had = Stored is not null;
        Stored = null;
        return had;
    }
}

/// <summary>A clock that moves only by the flow's delays.</summary>
sealed class StepClock
{
    public DateTimeOffset Now = new(2026, 12, 14, 12, 0, 0, TimeSpan.Zero);
    public readonly List<double> Waits = [];
    public Func<TimeSpan, CancellationToken, Task> Delay => (d, ct) => {
        ct.ThrowIfCancellationRequested();
        Waits.Add(d.TotalSeconds);
        Now += d;
        return Task.CompletedTask;
    };
}

public sealed class LinkTests
{
    static CancellationToken Ct => TestContext.Current.CancellationToken;
    static readonly string Key = KeyStores.Throwaway();

    static (LinkFlow Flow, ScriptedApi Api, MemoryStore Store, StepClock Clock, List<string> Log) New(
        Action<ScriptedApi>? setup = null)
    {
        var api = new ScriptedApi();
        setup?.Invoke(api);
        var store = new MemoryStore();
        var clock = new StepClock();
        var log = new List<string>();
        var flow = new LinkFlow(api, new KeyHolder(store, log.Add), log.Add, () => clock.Now, clock.Delay);
        return (flow, api, store, clock, log);
    }

    [Fact]
    public async Task PendingThenTheKey_Linked_TheKeyStored()
    {
        var (flow, api, store, clock, log) = New(a => {
            a.Answers.Enqueue(new(PollAnswer.Pending));
            a.Answers.Enqueue(new(PollAnswer.TryLater));
            a.Answers.Enqueue(new(PollAnswer.Key, Key));
        });
        var states = new List<LinkState>();
        flow.Changed += v => states.Add(v.State);
        var end = await flow.RunAsync(Ct);
        Assert.Equal(LinkState.Linked, end.State);
        Assert.Equal(DownloadKey.PcName(Key), end.Pc);
        Assert.Equal(Key, store.Stored);
        Assert.Equal([LinkState.Starting, LinkState.Code, LinkState.Linked], states);
        Assert.Equal(3, flow.Polls);
        Assert.Equal([5.0, 5.0, 5.0], clock.Waits);              // the website's interval
        Assert.Null(flow.Page);                                  // the page is offered only while a code is shown
        Assert.Matches(@"^PC [0-9a-f]{8}$", end.Pc);
    }

    [Fact]
    public async Task TheCodeShown_ThePageFromTheOrigin_Opened()
    {
        LinkView? shown = null;
        Uri? page = null;
        var (flow, api, store, _, _) = New(a => a.Answers.Enqueue(new(PollAnswer.Pending)));
        flow.Changed += v => {
            if (v.State == LinkState.Code && shown is null) {
                shown = v;
                page = flow.Page;
                flow.MarkOpened();
            }
        };
        api.OnPoll = n => { if (n == 2) api.Answers.Enqueue(new(PollAnswer.Declined, Detail: "access_denied")); };
        var end = await flow.RunAsync(Ct);
        Assert.Equal(ScriptedApi.UserCode, shown!.UserCode);
        Assert.Equal(10, shown.Minutes);
        Assert.Equal("https://site.test/link?code=BCDF-GHJK", page!.ToString());
        Assert.Equal(LinkState.Declined, end.State);
        Assert.Null(store.Stored);
    }

    [Theory]
    [InlineData(PollAnswer.Declined, LinkState.Declined)]
    [InlineData(PollAnswer.Expired, LinkState.Expired)]
    [InlineData(PollAnswer.Refused, LinkState.Failed)]
    public async Task EachEndingAnswer(PollAnswer answer, LinkState state)
    {
        var (flow, _, store, _, _) = New(a => a.Answers.Enqueue(new(answer, Detail: "x")));
        Assert.Equal(state, (await flow.RunAsync(Ct)).State);
        Assert.Null(store.Stored);
        Assert.Equal(1, flow.Polls);
    }

    [Fact]
    public async Task TheCodeExpiresOnThisPCsClock_NoPollAfterIt()
    {
        var (flow, api, store, clock, _) = New(a => a.Expires = TimeSpan.FromSeconds(60));
        var end = await flow.RunAsync(Ct);
        Assert.Equal(LinkState.Expired, end.State);
        Assert.Equal(11, flow.Polls);                            // polls at 5 .. 55 s; at 60 s the code has expired
        Assert.Equal(60, clock.Waits.Sum());
        Assert.Null(store.Stored);
    }

    [Fact]
    public async Task SlowDownAddsFiveSeconds_UnreachableKeepsPolling()
    {
        var (flow, api, store, clock, log) = New(a => {
            a.Answers.Enqueue(new(PollAnswer.SlowDown));
            a.Answers.Enqueue(new(PollAnswer.Unreachable, Detail: "Connection refused"));
            a.Answers.Enqueue(new(PollAnswer.Unreachable, Detail: "Connection refused"));
            a.Answers.Enqueue(new(PollAnswer.Pending));
            a.Answers.Enqueue(new(PollAnswer.Key, Key));
        });
        var details = new List<string>();
        flow.Changed += v => details.Add(v.Detail);
        var end = await flow.RunAsync(Ct);
        Assert.Equal(LinkState.Linked, end.State);
        Assert.Equal([5.0, 10, 10, 10, 10], clock.Waits);
        Assert.Contains("Can't reach the website right now: still trying.", details);
        Assert.Equal(1, log.Count(l => l.Contains("can't reach the website", StringComparison.Ordinal)));
    }

    [Theory]
    [InlineData(StartProblem.Unreachable, LinkState.Offline)]
    [InlineData(StartProblem.DownloadsOff, LinkState.Unavailable)]
    [InlineData(StartProblem.Busy, LinkState.Unavailable)]
    [InlineData(StartProblem.TooMany, LinkState.Unavailable)]
    [InlineData(StartProblem.Refused, LinkState.Failed)]
    public async Task NoCode(StartProblem problem, LinkState state)
    {
        var (flow, api, _, _, _) = New(a => a.StartFails = new LinkStartException(problem, "why"));
        Assert.Equal(state, (await flow.RunAsync(Ct)).State);
        Assert.Equal(["start"], api.Calls);
    }

    [Fact]
    public async Task LaterCancels_NoKeyNoMorePolls()
    {
        using var cts = new CancellationTokenSource();
        var (flow, api, store, _, log) = New();
        api.OnPoll = n => { if (n == 3) cts.Cancel(); };
        var end = await flow.RunAsync(cts.Token);
        Assert.Equal(LinkState.Idle, end.State);
        Assert.Equal(3, flow.Polls);
        Assert.Null(store.Stored);
        Assert.Contains(log, l => l.Contains("left before linking", StringComparison.Ordinal));
    }

    [Fact]
    public async Task ARestartMidLinkStartsANewLink_TheOldCodeIsNeverPolledAgain()
    {
        var api = new ScriptedApi();
        var store = new MemoryStore();
        var clock = new StepClock();
        using (var cts = new CancellationTokenSource()) {
            api.OnPoll = n => { if (n == 2) cts.Cancel(); };       // the launcher closes while the code shows
            var first = new LinkFlow(api, new KeyHolder(store, _ => { }), _ => { }, () => clock.Now, clock.Delay);
            await first.RunAsync(cts.Token);
        }
        Assert.Null(store.Stored);                                // nothing of a link is kept but the key
        api.OnPoll = null;
        api.Answers.Enqueue(new(PollAnswer.Key, Key));
        var second = new LinkFlow(api, new KeyHolder(store, _ => { }), _ => { }, () => clock.Now, clock.Delay);
        var end = await second.RunAsync(Ct);
        Assert.Equal(LinkState.Linked, end.State);
        Assert.Equal(["start", "poll 1", "poll 1", "start", "poll 2"], api.Calls);
        Assert.Equal(Key, store.Stored);
    }

    [Fact]
    public async Task AKeyThatCantBeStored_Failed()
    {
        var (flow, api, store, _, _) = New(a => a.Answers.Enqueue(new(PollAnswer.Key, Key)));
        store.FailSave = true;
        var end = await flow.RunAsync(Ct);
        Assert.Equal(LinkState.Failed, end.State);
        Assert.Contains("disk says no", end.Detail);
    }

    // ---- the key holder ----------------------------------------------------------------------------------------

    [Fact]
    public async Task TheHolder_Rejected_Unlink()
    {
        var store = new MemoryStore { Stored = Key };
        var log = new List<string>();
        var h = new KeyHolder(store, log.Add);
        Assert.Equal(Key, h.Key);
        Assert.Equal(DownloadKey.PcName(Key), h.Pc);
        h.Rejected();
        Assert.Null(h.Key);
        Assert.True(h.Ended);
        Assert.Null(store.Stored);
        h.Rejected();                                             // once only
        Assert.Single(log, l => l.Contains("HTTP 401", StringComparison.Ordinal));

        foreach (var answer in new[] { UnlinkAnswer.Unlinked, UnlinkAnswer.EndedAlready, UnlinkAnswer.Unreachable,
                                       UnlinkAnswer.Refused }) {
            var api = new ScriptedApi { UnlinkResult = answer };
            h.Set(Key);
            Assert.False(h.Ended);
            var (a, pc) = await h.UnlinkAsync(api, Ct);
            Assert.Equal(answer, a);
            Assert.Equal(DownloadKey.PcName(Key), pc);
            Assert.Null(h.Key);
            Assert.Null(store.Stored);                            // deleted whatever the website said
        }
        var none = await h.UnlinkAsync(new ScriptedApi(), Ct);
        Assert.Equal(UnlinkAnswer.EndedAlready, none.Answer);
    }

    // ---- the key's stores --------------------------------------------------------------------------------------

    [Fact]
    public void TheKeysShape()
    {
        Assert.True(DownloadKey.IsKey(Key));
        Assert.Equal(46, Key.Length);
        Assert.False(DownloadKey.IsKey("dk_" + new string('A', 42)));
        Assert.False(DownloadKey.IsKey("dk_" + new string('A', 42) + "="));
        Assert.False(DownloadKey.IsKey("lc_" + new string('A', 43)));
        Assert.True(DownloadKey.IsSecret("lc_" + new string('A', 43), "lc_"));
        Assert.False(DownloadKey.IsKey(null));
        // the website's account page: PC and the first 8 hex digits of SHA-256(key)
        Assert.Equal("PC " + Convert.ToHexStringLower(System.Security.Cryptography.SHA256.HashData(
            Encoding.UTF8.GetBytes(Key)))[..8], DownloadKey.PcName(Key));
    }

    [Fact]
    [System.Runtime.Versioning.UnsupportedOSPlatform("windows")]
    public void TheOwnerFile_StoreLoadDelete()
    {
        if (OperatingSystem.IsWindows()) {
            Assert.Skip("Windows uses DPAPI (the launcher's --key-selftest)");
            return;
        }
        var dir = Directory.CreateTempSubdirectory("ssx3plus-key-").FullName;
        try {
            var path = Path.Combine(dir, "launcher", "download_key.bin");
            var store = new OwnerFileKeyStore(path);
            Assert.Null(store.Load(out var p0));
            Assert.Null(p0);
            store.Save(Key);
            Assert.Equal(UnixFileMode.UserRead | UnixFileMode.UserWrite, File.GetUnixFileMode(path));
            Assert.Equal(Key, store.Load(out _));
            Assert.Throws<ArgumentException>(() => store.Save("dk_short"));
            Assert.Equal(Key, store.Load(out _));                 // a refused save keeps the old key
            File.WriteAllText(path, "SSX3PDK0\nnot a key\n");
            Assert.Null(store.Load(out var p1));
            Assert.NotNull(p1);
            Assert.False(File.Exists(path));                      // a bad file is deleted: the next link starts clean
            store.Save(Key);
            Assert.True(store.Delete());
            Assert.False(store.Delete());
            Assert.True(KeyStores.SelfTest(Path.Combine(dir, "selftest.bin"), _ => { }));
            Assert.Empty(Directory.GetFiles(Path.Combine(dir, "launcher")));
        } finally {
            Directory.Delete(dir, true);
        }
    }

    [Fact]
    public void Dpapi_StoreLoadDelete()
    {
        if (!OperatingSystem.IsWindows())
            Assert.Skip("DPAPI is Windows': the Windows run's --key-selftest covers it");
        var dir = Directory.CreateTempSubdirectory("ssx3plus-key-").FullName;
        try {
            Assert.True(KeyStores.SelfTest(Path.Combine(dir, "download_key.bin"), _ => { }));
        } finally {
            Directory.Delete(dir, true);
        }
    }

    // ---- the website's link endpoints over HTTP ----------------------------------------------------------------

    sealed class Site(Func<HttpRequestMessage, HttpResponseMessage> answer) : HttpMessageHandler
    {
        public readonly List<(HttpMethod Method, Uri Uri, string? Auth, string? Body, string? Range)> Seen = [];

        protected override async Task<HttpResponseMessage> SendAsync(HttpRequestMessage r, CancellationToken ct)
        {
            var body = r.Content is null ? null : await r.Content.ReadAsStringAsync(ct);
            Seen.Add((r.Method, r.RequestUri!, r.Headers.Authorization?.ToString(), body, r.Headers.Range?.ToString()));
            return answer(r);
        }
    }

    static HttpResponseMessage Json(int code, string json) =>
        new((HttpStatusCode)code) { Content = new StringContent(json, Encoding.UTF8, "application/json") };

    static readonly Uri Origin = new("https://site.test");

    static string StartJson(string link, string user, int interval = 5, int expires = 600) =>
        $$"""
        {"link_code": "{{link}}", "user_code": "{{user}}", "verify_url": "https://elsewhere.test/link",
         "verify_url_complete": "https://elsewhere.test/link?code={{user}}", "interval": {{interval}},
         "expires_in": {{expires}}}
        """;

    [Fact]
    public async Task Start_TheAnswerChecked_ThePageFromTheOrigin()
    {
        var link = "lc_" + new string('b', 43);
        var site = new Site(_ => Json(200, StartJson(link, "bcdf-ghjk")));
        var api = new HttpLinkApi(new HttpClient(site), Origin);
        var s = await api.StartAsync(Ct);
        Assert.Equal(link, s.LinkCode);
        Assert.Equal("BCDF-GHJK", s.UserCode);
        Assert.Equal(TimeSpan.FromSeconds(5), s.Interval);
        Assert.Equal(TimeSpan.FromMinutes(10), s.ExpiresIn);
        Assert.Equal((HttpMethod.Post, "https://site.test/get/link/start"), (site.Seen[0].Method,
                                                                             site.Seen[0].Uri.ToString()));
        // never the answer's verify URL (another host): the page is built from the launcher's own origin (R-10)
        Assert.Equal("https://site.test/link?code=BCDF-GHJK", api.VerifyPage(s.UserCode).ToString());

        foreach (var (bad, why) in new[] {
                     (StartJson("lc_short", "BCDF-GHJK"), "a short link code"),
                     (StartJson(link, "BCDFGHJK"), "a user code without its dash"),
                     (StartJson(link, "BC1F-GHJK"), "a digit in the user code"),
                     (StartJson(link, "BCDF-GHJK", interval: 0), "no interval"),
                     (StartJson(link, "BCDF-GHJK", expires: 86400), "a day to expire"),
                     ("{}", "no fields"), ("<html>", "not JSON") }) {
            var x = await Assert.ThrowsAsync<LinkStartException>(() =>
                new HttpLinkApi(new HttpClient(new Site(_ => Json(200, bad))), Origin).StartAsync(Ct));
            Assert.True(x.Problem == StartProblem.Refused, why);
        }
        foreach (var (code, body, problem) in new[] {
                     (404, """{"error": "downloads_off"}""", StartProblem.DownloadsOff),
                     (503, """{"error": "busy"}""", StartProblem.Busy), (429, "", StartProblem.TooMany),
                     (302, "", StartProblem.Refused), (500, "", StartProblem.Refused) }) {
            var x = await Assert.ThrowsAsync<LinkStartException>(() =>
                new HttpLinkApi(new HttpClient(new Site(_ => Json(code, body))), Origin).StartAsync(Ct));
            Assert.Equal(problem, x.Problem);
        }
        var off = await Assert.ThrowsAsync<LinkStartException>(() => new HttpLinkApi(new HttpClient(new Site(_ =>
            throw new HttpRequestException("Connection refused"))), Origin).StartAsync(Ct));
        Assert.Equal(StartProblem.Unreachable, off.Problem);
    }

    [Theory]
    [InlineData(428, """{"error": "authorization_pending"}""", PollAnswer.Pending)]
    [InlineData(403, """{"error": "access_denied"}""", PollAnswer.Declined)]
    [InlineData(410, """{"error": "expired_token"}""", PollAnswer.Expired)]
    [InlineData(503, """{"error": "try_later"}""", PollAnswer.TryLater)]
    [InlineData(429, "", PollAnswer.SlowDown)]
    [InlineData(400, """{"error": "invalid_request"}""", PollAnswer.Refused)]
    [InlineData(200, """{"key": "dk_short"}""", PollAnswer.Refused)]
    [InlineData(200, "not json", PollAnswer.Refused)]
    [InlineData(301, "", PollAnswer.Refused)]
    public async Task Poll_EachAnswer(int code, string body, PollAnswer want)
    {
        var site = new Site(_ => Json(code, body));
        var r = await new HttpLinkApi(new HttpClient(site), Origin).PollAsync(ScriptedApi.LinkCode, Ct);
        Assert.Equal(want, r.Answer);
        Assert.Equal("https://site.test/get/link/token", site.Seen[0].Uri.ToString());
        Assert.Equal($$"""{"link_code":"{{ScriptedApi.LinkCode}}"}""", site.Seen[0].Body);
        Assert.Null(site.Seen[0].Auth);
    }

    [Fact]
    public async Task Poll_TheKey_Unreachable()
    {
        var site = new Site(_ => Json(200, $$"""{"key": "{{Key}}"}"""));
        var r = await new HttpLinkApi(new HttpClient(site), Origin).PollAsync(ScriptedApi.LinkCode, Ct);
        Assert.Equal((PollAnswer.Key, Key), (r.Answer, r.Key));
        var off = await new HttpLinkApi(new HttpClient(new Site(_ => throw new HttpRequestException("reset"))),
                                        Origin).PollAsync(ScriptedApi.LinkCode, Ct);
        Assert.Equal(PollAnswer.Unreachable, off.Answer);
    }

    [Theory]
    [InlineData(204, UnlinkAnswer.Unlinked)]
    [InlineData(401, UnlinkAnswer.EndedAlready)]
    [InlineData(500, UnlinkAnswer.Refused)]
    public async Task Unlink_TheKeyAsBearer(int code, UnlinkAnswer want)
    {
        var site = new Site(_ => new HttpResponseMessage((HttpStatusCode)code));
        Assert.Equal(want, await new HttpLinkApi(new HttpClient(site), Origin).UnlinkAsync(Key, Ct));
        Assert.Equal((HttpMethod.Delete, "https://site.test/get/link", "Bearer " + Key),
                     (site.Seen[0].Method, site.Seen[0].Uri.ToString(), site.Seen[0].Auth));
    }

    // ---- the update channel with the key -----------------------------------------------------------------------

    static readonly byte[] EnvelopeBytes = "ssx3plus-envelope 1\n"u8.ToArray();

    [Fact]
    public async Task TheEnvelope_TheKeySentAlong_A401DropsItAndAsksAgainWithout()
    {
        string? key = Key;
        int rejected = 0;
        var site = new Site(r => r.Headers.Authorization is null ? new HttpResponseMessage(HttpStatusCode.OK) {
            Content = new ByteArrayContent(EnvelopeBytes) } : Json(401, """{"error": "link_ended"}"""));
        var src = new HttpUpdateSource(new HttpClient(site), Origin, "alpha", () => key, () => {
            rejected++;
            key = null;
        });
        Assert.Equal(EnvelopeBytes, await src.EnvelopeAsync(Ct));
        Assert.Equal(1, rejected);
        Assert.Equal(["Bearer " + Key, null], site.Seen.Select(s => s.Auth));
        Assert.All(site.Seen, s => Assert.Equal("https://site.test/get/update/alpha", s.Uri.ToString()));

        // no key: one request, without the header; a holder that doesn't drop the key can't loop
        site.Seen.Clear();
        var keyless = new HttpUpdateSource(new HttpClient(site), Origin, "alpha");
        Assert.Equal(EnvelopeBytes, await keyless.EnvelopeAsync(Ct));
        Assert.Single(site.Seen);
        site.Seen.Clear();
        await new HttpUpdateSource(new HttpClient(site), Origin, "alpha", () => Key).EnvelopeAsync(Ct);
        Assert.Equal(2, site.Seen.Count);
    }

    [Fact]
    public async Task AZip_NeedsTheKey_SentAsBearerOnEveryRequest_ResumesToo()
    {
        var zip = new byte[300_000];
        new Random(7).NextBytes(zip);
        var sha = Downloader.Sha256(zip);
        int cut = 1;
        var site = new Site(r => {
            long from = r.Headers.Range?.Ranges.First().From ?? 0;
            var rest = zip.AsSpan((int)from).ToArray();
            var resp = new HttpResponseMessage(from > 0 ? HttpStatusCode.PartialContent : HttpStatusCode.OK) {
                Content = new StreamContent(cut-- > 0 ? new CutStream(rest, 100_000) : new MemoryStream(rest)) };
            if (from > 0)
                resp.Content.Headers.ContentRange =
                    new System.Net.Http.Headers.ContentRangeHeaderValue(from, zip.Length - 1, zip.Length);
            return resp;
        });
        var dir = Directory.CreateTempSubdirectory("ssx3plus-dl-").FullName;
        try {
            // no key: no request at all
            var none = new HttpUpdateSource(new HttpClient(site), Origin, "alpha", () => null);
            var x = await Assert.ThrowsAsync<UpdateException>(() =>
                Downloader.FetchAsync(none, new ZipRef("g.zip", zip.Length, sha), dir, null, _ => { }, Ct));
            Assert.Equal(UpdateError.NeedsLink, x.Code);
            Assert.Empty(site.Seen);

            var src = new HttpUpdateSource(new HttpClient(site), Origin, "alpha", () => Key);
            var path = await Downloader.FetchAsync(src, new ZipRef("g.zip", zip.Length, sha), dir, null, _ => { }, Ct);
            Assert.Equal(zip, File.ReadAllBytes(path));
            Assert.Equal(2, site.Seen.Count);                     // cut at 100,000 bytes, then resumed with a range
            Assert.Equal("bytes=100000-", site.Seen[1].Range);
            Assert.All(site.Seen, s => Assert.Equal(("Bearer " + Key, "https://site.test/get/update/alpha/g.zip"),
                                                    (s.Auth, s.Uri.ToString())));
        } finally {
            Directory.Delete(dir, true);
        }
    }

    sealed class CutStream(byte[] data, int at) : MemoryStream(data)
    {
        public override int Read(byte[] buffer, int offset, int count) =>
            Position >= at ? throw new IOException("cut")
                           : base.Read(buffer, offset, (int)Math.Min(count, at - Position));
        public override ValueTask<int> ReadAsync(Memory<byte> buffer, CancellationToken ct = default) =>
            Position >= at ? throw new IOException("cut")
                           : base.ReadAsync(buffer[..(int)Math.Min(buffer.Length, at - Position)], ct);
    }

    [Theory]
    [InlineData(401, """{"error": "link_ended"}""", UpdateError.LinkEnded, 1)]
    [InlineData(404, """{"error": "no_zip"}""", UpdateError.NoZip, 0)]
    [InlineData(404, """{"error": "no_channel"}""", UpdateError.NotFound, 0)]
    [InlineData(429, """{"error": "daily_cap"}""", UpdateError.DailyCap, 0)]
    [InlineData(429, "", UpdateError.Network, 0)]
    [InlineData(503, """{"error": "try_later"}""", UpdateError.Network, 0)]
    [InlineData(302, "", UpdateError.Network, 0)]
    public async Task AZip_TheWebsitesAnswers(int code, string body, UpdateError want, int rejected)
    {
        int dropped = 0;
        var site = new Site(_ => {
            var r = Json(code, body);
            if (code == 429)
                r.Headers.RetryAfter =
                    new System.Net.Http.Headers.RetryConditionHeaderValue(TimeSpan.FromSeconds(7200));
            if (code == 302)
                r.Headers.Location = new Uri("https://elsewhere.test/g.zip");
            return r;
        });
        var src = new HttpUpdateSource(new HttpClient(site), Origin, "alpha", () => Key, () => dropped++);
        var x = await Assert.ThrowsAsync<UpdateException>(() => src.OpenZipAsync("g.zip", 0, Ct));
        Assert.Equal(want, x.Code);
        Assert.Equal(rejected, dropped);
        Assert.Single(site.Seen);                                 // a redirect is never followed: one request
        if (want == UpdateError.DailyCap)
            Assert.Equal(TimeSpan.FromHours(2), x.RetryAfter);
    }

    // ---- privacy -----------------------------------------------------------------------------------------------

    [Fact]
    public async Task TheLogNamesNoKeyLinkCodeOrUserCode()
    {
        var dir = Directory.CreateTempSubdirectory("ssx3plus-log-").FullName;
        try {
            var link = "lc_" + Convert.ToBase64String(new byte[32]).TrimEnd('=').Replace('+', '-').Replace('/', '_');
            string path;
            using (var log = LauncherLog.Open(dir, new LogScrub(false), new DateTime(2026, 12, 14, 12, 0, 0))) {
                path = log.Path!;
                int polls = 0;
                var site = new Site(r => r.RequestUri!.AbsolutePath switch {
                    "/get/link/start" => Json(200, StartJson(link, "QRST-VWXZ")),
                    "/get/link/token" => ++polls < 3 ? Json(428, """{"error": "authorization_pending"}""")
                                                     : Json(200, $$"""{"key": "{{Key}}"}"""),
                    "/get/link" => new HttpResponseMessage(HttpStatusCode.NoContent),
                    _ => Json(401, """{"error": "link_ended"}"""),
                });
                var api = new HttpLinkApi(new HttpClient(site), Origin);
                var store = new MemoryStore();
                var keys = new KeyHolder(store, log.Line);
                var clock = new StepClock();
                var end = await new LinkFlow(api, keys, log.Line, () => clock.Now, clock.Delay).RunAsync(Ct);
                Assert.Equal(LinkState.Linked, end.State);
                var src = new HttpUpdateSource(new HttpClient(site), Origin, "alpha", () => keys.Key, keys.Rejected);
                await Assert.ThrowsAsync<UpdateException>(() => src.OpenZipAsync("g.zip", 0, Ct));
                keys.Set(Key);
                await keys.UnlinkAsync(api, Ct);
                // the second net: a line that carried them anyway
                log.Line($"a careless line: {Key} {link} QRST-VWXZ");
            }
            var text = File.ReadAllText(path);
            foreach (var secret in new[] { Key, Key[3..], link, link[3..], "QRST-VWXZ", "dk_A", "lc_A" })
                Assert.DoesNotContain(secret, text, StringComparison.Ordinal);
            Assert.Contains(DownloadKey.PcName(Key), text);
            Assert.Contains("a careless line: dk_<hidden> lc_<hidden> <code>", text);
            Assert.Contains("HTTP 401", text);
        } finally {
            Directory.Delete(dir, true);
        }
    }

    [Fact]
    public void TheSecondNetLeavesOrdinaryLinesAlone()
    {
        foreach (var line in new[] { "installed: 0.8.0-alpha+3f2a91c0 (ALPHA 0.8.0 (3f2a91c0)), channel alpha, seq 12",
                                     "download: ssx3-game-0.8.1-alpha+7c0d55e2.zip checked (16512345 bytes)",
                                     "link: opened http://127.0.0.1:5280/link?code=<the code> in the default browser",
                                     "PC 1a2b3c4d", "task_dk_x", "BCDFG-HJKL is not a code" })
            Assert.Equal(line, LauncherLog.HideSecrets(line));
        Assert.Equal("dk_<hidden> and lc_<hidden>", LauncherLog.HideSecrets("dk_12345678 and lc_abcdefgh"));
        Assert.Equal("code <code>.", LauncherLog.HideSecrets("code bcdf-ghjk."));
    }
}
