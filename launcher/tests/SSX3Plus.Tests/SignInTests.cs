// Round AV3 (DESIGN.md 7.3): the launcher's online sign-in. The credential's target and the stored text as the game
// wrote them (pc/hub/hubstore.cpp: the vectors were computed by its Target() rule in C), the renewal taking the
// refresh token out of the game's answer, the device flow's ends, sign-out, and the game's channel over real
// anonymous pipes (the game's side played by a client in this process).
using System.Globalization;
using System.Text;
using Microsoft.Win32.SafeHandles;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class SignInTests
{
    sealed class MemoryStore : ISessionStore
    {
        public StoredSession? S;
        public int Saves;
        public string Describe => "memory";
        public StoredSession? Load(out string? problem)
        {
            problem = null;
            return S;
        }
        public void Save(StoredSession s)
        {
            S = s;
            Saves++;
        }
        public bool Delete()
        {
            bool had = S is not null;
            S = null;
            return had;
        }
    }

    sealed class FakeApi : IHubAuthApi
    {
        public Queue<HubReply> Device = new(), Token = new(), Refresh = new();
        public List<string> Calls = [];
        static HubReply J(int st, string body) => new(st, Encoding.UTF8.GetBytes(body));
        public static HubReply Of(int st, string body) => J(st, body);
        public Task<HubReply> DeviceAsync(CancellationToken ct)
        {
            Calls.Add("device");
            return Task.FromResult(Device.Dequeue());
        }
        public Task<HubReply> DeviceTokenAsync(string deviceCode, CancellationToken ct)
        {
            Calls.Add("token " + deviceCode);
            return Task.FromResult(Token.Dequeue());
        }
        public Task<HubReply> RefreshAsync(string refresh, bool boot, CancellationToken ct)
        {
            Calls.Add($"refresh {refresh}{(boot ? " boot" : "")}");
            return Task.FromResult(Refresh.Dequeue());
        }
        public Task<HubReply> LogoutAsync(string refresh, CancellationToken ct)
        {
            Calls.Add("logout " + refresh);
            return Task.FromResult(J(200, "{}"));
        }
    }

    const string Svc = "https://hub.example.invalid:443";
    static CancellationToken Ct => TestContext.Current.CancellationToken;

    static HubSession Session(FakeApi api, MemoryStore store, List<string>? log = null) =>
        new(api, store, Svc, l => log?.Add(l), delay: (_, _) => Task.CompletedTask);

    [Theory]
    [InlineData(@"C:\Users\Tester\AppData\Roaming\SSX3", "SSX3+ online sign-in 9449b9598a1bfc2a")]
    [InlineData("C:/Users/tester/AppData/Roaming/ssx3/", "SSX3+ online sign-in 9449b9598a1bfc2a")]
    [InlineData("D:\\saves\\\u00e9", "SSX3+ online sign-in 65edf240a5832aef")]
    public void TheTargetIsTheGames(string root, string target) => Assert.Equal(target, SignInNames.Target(root));

    [Fact]
    public void TheServiceIsWrittenAsTheGameWritesIt()
    {
        Assert.Equal("https://hub.example.invalid:443", SignInNames.Service(new Uri("https://hub.example.invalid")));
        Assert.Equal("127.0.0.1:47811", SignInNames.Service(new Uri("http://127.0.0.1:47811")));
    }

    [Fact]
    public void TheGamesStoredTextReadsAndTheNameLineIsOurs()
    {
        var s = StoredSession.Parse("ssx3-session 1\r\nservice " + Svc + "\r\nrefresh rt_abc\r\n");
        Assert.Equal(new StoredSession(Svc, "rt_abc"), s);
        var named = s! with { Name = "h5ann" };
        Assert.Equal("ssx3-session 1\nservice " + Svc + "\nrefresh rt_abc\nname h5ann\n", named.Text);
        Assert.Equal(named, StoredSession.Parse(named.Text));
        Assert.Null(StoredSession.Parse("ssx3-session 2\nservice x\nrefresh y\n"));
        Assert.Null(StoredSession.Parse("ssx3-session 1\nservice x\n"));
        Assert.Equal("", StoredSession.Parse("ssx3-session 1\nservice x\nrefresh y\nname a b\n")!.Name);
    }

    [Fact]
    public void TheRenewalTakesTheRefreshTokenOut()
    {
        var (body, refresh, name) = HubSession.TakeRefresh(Encoding.UTF8.GetBytes(
            "{\"access\":\"at_1\",\"refresh\":\"rt_2\",\"expires_in\":900,"
            + "\"me\":{\"name\":\"h5ann\",\"name_set\":true}}"));
        Assert.Equal("rt_2", refresh);
        Assert.Equal("h5ann", name);
        var text = Encoding.UTF8.GetString(body);
        Assert.DoesNotContain("rt_2", text);
        Assert.Equal("{\"access\":\"at_1\",\"expires_in\":900,\"me\":{\"name\":\"h5ann\",\"name_set\":true}}", text);
        Assert.Null(HubSession.TakeRefresh("{\"me\":{\"name\":\"Rider7\",\"name_set\":false}}"u8.ToArray()).Name);
    }

    [Fact]
    public async Task RenewalsRotateTheStoredTokenAndARefusalForgetsIt()
    {
        var api = new FakeApi();
        var store = new MemoryStore();
        var hub = Session(api, store);
        var none = await hub.RenewAsync(true, Ct);
        Assert.Equal(401, none.Status);
        Assert.Empty(api.Calls);

        store.S = new StoredSession(Svc, "rt_1", "h5ann");
        api.Refresh.Enqueue(FakeApi.Of(200, "{\"access\":\"at_1\",\"refresh\":\"rt_2\",\"me\":{\"name\":\"h5ann\"}}"));
        var r = await hub.RenewAsync(true, Ct);
        Assert.Equal(200, r.Status);
        Assert.DoesNotContain("rt_2", Encoding.UTF8.GetString(r.Body));
        Assert.Equal("refresh rt_1 boot", api.Calls[^1]);
        Assert.Equal(new StoredSession(Svc, "rt_2", "h5ann"), store.S);
        Assert.Equal(SignInState.SignedIn, hub.View.State);

        api.Refresh.Enqueue(HubReply.Unreached);
        Assert.Equal(0, (await hub.RenewAsync(false, Ct)).Status);
        Assert.Equal("rt_2", store.S!.Refresh);             // kept: the hub was not reached

        api.Refresh.Enqueue(FakeApi.Of(401, "{\"error\":\"signed_out\",\"message\":\"Your sign-in expired.\"}"));
        Assert.Equal(401, (await hub.RenewAsync(false, Ct)).Status);
        Assert.Null(store.S);
        Assert.Equal(new SignInView(SignInState.SignedOut, Detail: "Your sign-in expired."), hub.View);
    }

    /// <summary>Round LC1: why a sign-in ended stays on the screens when the store is read again (a game's end), until
    /// the next sign-in.</summary>
    [Fact]
    public async Task TheReasonASignInEndedStays()
    {
        var store = new MemoryStore { S = new StoredSession(Svc, "rt_1", "Rider7") };
        var api = new FakeApi();
        var hub = Session(api, store);
        Assert.Equal(new SignInView(SignInState.SignedIn, "Rider7"), hub.FromStore());
        api.Refresh.Enqueue(FakeApi.Of(401, "{\"error\":\"bad_refresh\"}"));
        await hub.RenewAsync(false, Ct);
        Assert.Equal("Your sign-in ended. Sign in again.", hub.View.Detail);
        Assert.Equal(SignInView.SignedOut with { Detail = "Your sign-in ended. Sign in again." }, hub.FromStore());
        store.S = new StoredSession(Svc, "rt_2", "Rider7");
        Assert.Equal(new SignInView(SignInState.SignedIn, "Rider7"), hub.FromStore());
        await hub.SignOutAsync(Ct);
        Assert.Equal(SignInView.SignedOut, hub.FromStore());
    }

    [Fact]
    public async Task AnotherServicesTokenReadsAsNone()
    {
        var api = new FakeApi();
        var store = new MemoryStore { S = new StoredSession("127.0.0.1:47800", "rt_x") };
        var hub = Session(api, store);
        Assert.Null(hub.Stored());
        Assert.Equal(401, (await hub.RenewAsync(false, Ct)).Status);
        Assert.Empty(api.Calls);
    }

    [Fact]
    public async Task TheDeviceFlowStoresTheSignIn()
    {
        var api = new FakeApi();
        var store = new MemoryStore();
        var hub = Session(api, store);
        api.Device.Enqueue(FakeApi.Of(200, "{\"device_code\":\"dc_1\",\"user_code\":\"BCDF-GHJK\",\"verify_url\":"
                                           + "\"https://hub.example.invalid/device\",\"verify_url_complete\":"
                                           + "\"https://hub.example.invalid/device?code=BCDF-GHJK\",\"interval\":5,"
                                           + "\"expires_in\":600}"));
        api.Token.Enqueue(FakeApi.Of(428, "{\"error\":\"authorization_pending\"}"));
        api.Token.Enqueue(HubReply.Unreached);
        api.Token.Enqueue(FakeApi.Of(200, "{\"access\":\"at\",\"refresh\":\"rt_9\",\"me\":{\"name\":\"h5bob\","
                                          + "\"name_set\":true}}"));
        var views = new List<SignInView>();
        hub.Changed += views.Add;
        var end = await hub.SignInAsync(Ct);
        Assert.Equal(new SignInView(SignInState.SignedIn, "h5bob"), end);
        Assert.Equal(new StoredSession(Svc, "rt_9", "h5bob"), store.S);
        Assert.Contains(views, v => v.State == SignInState.Code && v.UserCode == "BCDF-GHJK");
        Assert.Contains(views, v => v.Detail == "Can't reach SSX 3 Online: still trying.");
        Assert.Equal(["device", "token dc_1", "token dc_1", "token dc_1"], api.Calls);
        Assert.Null(hub.Page);
    }

    [Theory]
    [InlineData(403, "The sign-in was declined.")]
    [InlineData(410, "The code expired. Sign in again for a new one.")]
    public async Task ADeclinedOrExpiredCodeEndsSignedOut(int status, string detail)
    {
        var api = new FakeApi();
        var store = new MemoryStore();
        var hub = Session(api, store);
        api.Device.Enqueue(FakeApi.Of(200, "{\"device_code\":\"dc\",\"user_code\":\"BCDF-GHJK\",\"verify_url\":"
                                           + "\"http://127.0.0.1:1/device\",\"interval\":1,\"expires_in\":60}"));
        api.Token.Enqueue(FakeApi.Of(status, "{}"));
        var end = await hub.SignInAsync(Ct);
        Assert.Equal(SignInState.SignedOut, end.State);
        Assert.Equal(detail, end.Detail);
        Assert.Null(store.S);
    }

    [Fact]
    public async Task SignOutRevokesAndForgets()
    {
        var api = new FakeApi();
        var store = new MemoryStore { S = new StoredSession(Svc, "rt_5", "h5ann") };
        var hub = Session(api, store);
        await hub.SignOutAsync(Ct);
        Assert.Equal(["logout rt_5"], api.Calls);
        Assert.Null(store.S);
        Assert.Equal(SignInState.SignedOut, hub.View.State);
    }

    [Fact]
    public async Task TheChannelAnswersTheGameOverAnonymousPipes()
    {
        var api = new FakeApi();
        var store = new MemoryStore { S = new StoredSession(Svc, "rt_1", "h5ann") };
        var log = new List<string>();
        var hub = Session(api, store, log);
        api.Refresh.Enqueue(FakeApi.Of(200, "{\"access\":\"at_1\",\"refresh\":\"rt_2\",\"me\":{\"name\":\"h5ann\"}}"));
        using var ch = new GameChannel();
        var ends = ch.GameEnds.Split(',');
        // the game's side: its read end and its write end, as pc/launcher.cpp opens them from SSX3_LAUNCHER_PIPE
        // (plain file streams borrowing the handles, in this process: .NET's Unix pipe client takes them for sockets)
        using var gameIn = new FileStream(new SafeFileHandle(nint.Parse(ends[0], CultureInfo.InvariantCulture), false),
                                          FileAccess.Read, 1);
        using var gameOut = new FileStream(new SafeFileHandle(nint.Parse(ends[1], CultureInfo.InvariantCulture), false),
                                           FileAccess.Write, 1);
        var serve = ch.ServeAsync(l => ChannelProtocol.AnswerAsync(l, hub, log.Add), log.Add);
        var reader = new StreamReader(gameIn, Encoding.UTF8);
        string? Ask(string line)                            // the game's side blocks, as pc/launcher.cpp's does
        {
            gameOut.Write(Encoding.UTF8.GetBytes(line + "\n"));
            gameOut.Flush();
            return reader.ReadLine();
        }
        Assert.Equal("hello 1 signed-in " + Svc, Ask("hello 1"));
        var renew = Ask("renew boot");
        Assert.StartsWith("reply 200 {\"access\":\"at_1\"", renew);
        Assert.DoesNotContain("rt_2", renew);
        Assert.Equal("rt_2", store.S!.Refresh);
        Assert.Equal("reply 200 {}", Ask("logout"));
        Assert.Null(store.S);
        Assert.Equal("hello 1 signed-out " + Svc, Ask("hello 1"));
        Assert.Equal("reply 401 " + HubSession.NoSignInBody, Ask("renew"));
        ch.Started();                                       // the game's ends closed (its exit): the channel ends
        await serve.WaitAsync(TimeSpan.FromSeconds(10), Ct);
        Assert.Contains("channel: ended after 5 requests", log);
        Assert.DoesNotContain(log, l => l.Contains("rt_", StringComparison.Ordinal));
    }

    [Fact]
    public void PlayAddsThePipeOnlyWithAChannel()
    {
        var env = GameRun.AddedEnvironment("1.3.0", @"C:\x\crashes", "1234,5678");
        Assert.Equal(3, env.Count);
        Assert.Equal("1234,5678", env["SSX3_LAUNCHER_PIPE"]);
    }
}
