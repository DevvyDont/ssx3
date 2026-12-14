// Round L1c2 (DESIGN.md 2.4, 2.5 step 2, 2.8, 6.1): where updates come from. The website's update channel:
// GET <origin>/get/update/<channel> (the envelope, no auth) and GET <origin>/get/update/<channel>/<zip> (ranges; from
// L1d with the download key, sent only to the compiled-in origin). No redirect is ever followed (R-10). The download
// resumes a .part file with HTTP Range, checks the size and the SHA-256, then renames it to .zip.
// Round L1d (DESIGN.md 2.4's "As built"): the key goes as `Authorization: Bearer` on the zips and, when there is one,
// on the envelope too (it keeps the link alive). 401: the link has ended (the key is dropped, "Link this PC again";
// the envelope is fetched again without it); 429 `daily_cap` with Retry-After; 404 `no_zip`: a release switched
// mid-download, fetch the envelope again; 503: the website couldn't check the account, try later.
using System.Net;
using System.Net.Http.Headers;
using System.Security.Cryptography;

namespace SSX3Plus.Core;

/// <summary>An update channel: its envelope and its zips.</summary>
public interface IUpdateSource
{
    /// <summary>For the log and Settings > Updates.</summary>
    string Describe { get; }

    /// <summary>The channel's envelope (at most <see cref="Envelope.MaxBytes"/>).</summary>
    Task<byte[]> EnvelopeAsync(CancellationToken ct);

    /// <summary>The zip's bytes from <paramref name="from"/> (resumed: true) or from 0 (the source ignored the
    /// range: false).</summary>
    Task<(Stream Body, bool Resumed)> OpenZipAsync(string name, long from, CancellationToken ct);
}

/// <summary>The website's update channel over HTTPS (http only on the loopback, in development).</summary>
public sealed class HttpUpdateSource(HttpClient http, Uri origin, string channel, Func<string?>? key = null,
                                     Action? keyRejected = null) : IUpdateSource
{
    public string Describe => $"{origin.GetLeftPart(UriPartial.Authority)}/get/update/{channel}";

    /// <summary>An HttpClient for updates: no redirects, the system's proxy and TLS, no overall timeout (the
    /// downloads' stall timer instead).</summary>
    public static HttpClient NewClient(string launcherVersion)
    {
        var h = new HttpClient(new SocketsHttpHandler { AllowAutoRedirect = false,
                                                        AutomaticDecompression = DecompressionMethods.None }) {
            Timeout = Timeout.InfiniteTimeSpan
        };
        h.DefaultRequestHeaders.UserAgent.ParseAdd($"SSX3Plus/{launcherVersion}");
        return h;
    }

    Uri At(string? zip) => new(origin, zip is null ? $"/get/update/{channel}" : $"/get/update/{channel}/{zip}");

    string? Key() => key?.Invoke() is { Length: > 0 } k ? k : null;

    public Task<byte[]> EnvelopeAsync(CancellationToken ct) => EnvelopeAsync(true, ct);

    async Task<byte[]> EnvelopeAsync(bool withKey, CancellationToken ct)
    {
        using var cts = CancellationTokenSource.CreateLinkedTokenSource(ct);
        cts.CancelAfter(TimeSpan.FromSeconds(20));
        try {
            var k = withKey ? Key() : null;
            using var req = new HttpRequestMessage(HttpMethod.Get, At(null));
            if (k is not null)                      // sent along, it keeps the link alive (90 days unused end it)
                req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", k);
            using var resp = await http.SendAsync(req, HttpCompletionOption.ResponseHeadersRead, cts.Token)
                                       .ConfigureAwait(false);
            if (resp.StatusCode == HttpStatusCode.Unauthorized && k is not null) {
                keyRejected?.Invoke();              // the link ended: the envelope needs no key
                resp.Dispose();
                return await EnvelopeAsync(false, ct).ConfigureAwait(false);
            }
            Check(resp, "the envelope");
            await using var s = await resp.Content.ReadAsStreamAsync(cts.Token).ConfigureAwait(false);
            var ms = new MemoryStream();
            var buf = new byte[65536];
            for (int n; (n = await s.ReadAsync(buf, cts.Token).ConfigureAwait(false)) > 0;) {
                if (ms.Length + n > Envelope.MaxBytes)
                    throw new UpdateException(UpdateError.Refused, "the envelope is larger than 8 MiB");
                ms.Write(buf, 0, n);
            }
            return ms.ToArray();
        } catch (Exception x) when (x is HttpRequestException or OperationCanceledException or IOException
                                    && !ct.IsCancellationRequested) {
            throw new UpdateException(UpdateError.Network, $"can't reach the update source ({Why(x)})", x);
        }
    }

    public async Task<(Stream Body, bool Resumed)> OpenZipAsync(string name, long from, CancellationToken ct)
    {
        // L1d: the download key, to this origin only (R-10); without one the website answers 401: don't ask
        var k = Key() ?? throw new UpdateException(UpdateError.NeedsLink, "this PC isn't linked to an account on "
                                                                          + "the website: link it to download updates");
        using var req = new HttpRequestMessage(HttpMethod.Get, At(name));
        if (from > 0)
            req.Headers.Range = new RangeHeaderValue(from, null);
        req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", k);
        HttpResponseMessage resp;
        try {
            using var cts = CancellationTokenSource.CreateLinkedTokenSource(ct);
            cts.CancelAfter(TimeSpan.FromSeconds(30));
            resp = await http.SendAsync(req, HttpCompletionOption.ResponseHeadersRead, cts.Token).ConfigureAwait(false);
        } catch (Exception x) when (x is HttpRequestException or OperationCanceledException && !ct.IsCancellationRequested) {
            throw new UpdateException(UpdateError.Network, $"can't reach the update source ({Why(x)})", x);
        }
        if (from > 0 && resp.StatusCode == HttpStatusCode.RequestedRangeNotSatisfiable) {
            resp.Dispose();
            return await OpenZipAsync(name, 0, ct).ConfigureAwait(false);
        }
        try {
            await CheckZipAsync(resp, name, ct).ConfigureAwait(false);
        } catch {
            resp.Dispose();
            throw;
        }
        bool resumed = from > 0 && resp.StatusCode == HttpStatusCode.PartialContent
                       && resp.Content.Headers.ContentRange?.From == from;
        var body = await resp.Content.ReadAsStreamAsync(ct).ConfigureAwait(false);
        return (new OwnedStream(body, resp), resumed);
    }

    static void Check(HttpResponseMessage r, string what)
    {
        int c = (int)r.StatusCode;
        if (c is >= 300 and < 400)
            throw new UpdateException(UpdateError.Network, $"{what}: a redirect (HTTP {c}), not followed");
        if (r.StatusCode == HttpStatusCode.NotFound)
            throw new UpdateException(UpdateError.NotFound, $"{what}: not on the update source (HTTP 404)");
        if (c is not (200 or 206))
            throw new UpdateException(UpdateError.Network, $"{what}: HTTP {c}");
    }

    // A zip's answer (DESIGN.md 2.4's "As built"): the key's outcomes first, then Check's.
    async Task CheckZipAsync(HttpResponseMessage r, string name, CancellationToken ct)
    {
        int c = (int)r.StatusCode;
        if (c is 401 or 404 or 429 or 503) {
            byte[] body = [];
            try {
                if (r.Content.Headers.ContentLength is null or <= 4096)
                    body = await r.Content.ReadAsByteArrayAsync(ct).ConfigureAwait(false);
            } catch (Exception x) when (x is HttpRequestException or IOException) {
            }
            var error = HttpLinkApi.ErrorWord(body);
            switch (c) {
            case 401:
                keyRejected?.Invoke();
                throw new UpdateException(UpdateError.LinkEnded, "the website ended this PC's link (HTTP 401): "
                                                                 + "link this PC again");
            case 404 when error == "no_zip":
                throw new UpdateException(UpdateError.NoZip, $"{name}: the website switched releases during the "
                                                             + "download (HTTP 404 no_zip)");
            case 429:
                var wait = RetryAfter(r);
                throw new UpdateException(error == "daily_cap" ? UpdateError.DailyCap : UpdateError.Network,
                    error == "daily_cap" ? "this PC reached today's download limit on the website (HTTP 429)"
                                         : "the website asks to slow down (HTTP 429)") { RetryAfter = wait };
            case 503:
                throw new UpdateException(UpdateError.Network, $"{name}: the website can't check this PC's link "
                                                               + "right now (HTTP 503)");
            }
        }
        Check(r, name);
    }

    /// <summary>Retry-After in seconds (the daily cap's: the seconds to midnight UTC), or null.</summary>
    static TimeSpan? RetryAfter(HttpResponseMessage r) =>
        r.Headers.RetryAfter?.Delta is { } d && d >= TimeSpan.Zero ? d
        : r.Headers.RetryAfter?.Date is { } t ? t - DateTimeOffset.UtcNow : null;

    static string Why(Exception x) => x is OperationCanceledException ? "timed out" : x.Message;

    sealed class OwnedStream(Stream inner, IDisposable owner) : Stream
    {
        public override bool CanRead => true;
        public override bool CanSeek => false;
        public override bool CanWrite => false;
        public override long Length => throw new NotSupportedException();
        public override long Position { get => throw new NotSupportedException(); set => throw new NotSupportedException(); }
        public override void Flush() { }
        public override int Read(byte[] buffer, int offset, int count) => inner.Read(buffer, offset, count);
        public override ValueTask<int> ReadAsync(Memory<byte> buffer, CancellationToken ct = default) =>
            inner.ReadAsync(buffer, ct);
        public override long Seek(long offset, SeekOrigin origin) => throw new NotSupportedException();
        public override void SetLength(long value) => throw new NotSupportedException();
        public override void Write(byte[] buffer, int offset, int count) => throw new NotSupportedException();
        protected override void Dispose(bool disposing)
        {
            if (disposing) {
                inner.Dispose();
                owner.Dispose();
            }
            base.Dispose(disposing);
        }
    }
}

/// <summary>DESIGN.md 2.5 step 2: downloads\&lt;zip&gt;.part, resumed, checked, renamed to .zip.</summary>
public static class Downloader
{
    /// <summary>How long a download may receive nothing before it counts as dropped.</summary>
    public static TimeSpan Stall { get; set; } = TimeSpan.FromSeconds(30);

    /// <summary>Downloads <paramref name="zip"/> into <paramref name="dir"/> (resuming a .part left by a cut), up to
    /// <paramref name="tries"/> connections; -> the checked zip's path. A wrong size or hash deletes the .part.</summary>
    public static async Task<string> FetchAsync(IUpdateSource src, ZipRef zip, string dir, Action<long, long>? progress,
                                                Action<string> log, CancellationToken ct, int tries = 3)
    {
        Directory.CreateDirectory(dir);
        var final = Path.Combine(dir, zip.Name);
        if (File.Exists(final) && new FileInfo(final).Length == zip.Size && UpdateFiles.Sha256Of(final) == zip.Sha256) {
            log($"download: {zip.Name} is here already (checked)");
            return final;
        }
        var part = final + ".part";
        for (int attempt = 1; ; attempt++) {
            try {
                await OnceAsync(src, zip, part, progress, log, ct).ConfigureAwait(false);
                break;
            } catch (UpdateException x) when (x.Code == UpdateError.Network && attempt < tries) {
                log($"download: {x.Message}; again with a range (try {attempt + 1} of {tries})");
                await Task.Delay(TimeSpan.FromSeconds(Math.Min(4, attempt)), ct).ConfigureAwait(false);
            }
        }
        long len = new FileInfo(part).Length;
        string? sha = UpdateFiles.Sha256Of(part);
        if (len != zip.Size || sha != zip.Sha256) {
            UpdateFiles.TryDelete(part);
            throw new UpdateException(UpdateError.Hash, $"{zip.Name}: {len} bytes with another SHA-256 than the "
                                                        + "signed manifest's; deleted");
        }
        UpdateFiles.TryDelete(final);
        AtomicFile.Retry(() => File.Move(part, final, true));
        log($"download: {zip.Name} checked ({len} bytes, SHA-256 {sha![..16]}...)");
        return final;
    }

    static async Task OnceAsync(IUpdateSource src, ZipRef zip, string part, Action<long, long>? progress,
                                Action<string> log, CancellationToken ct)
    {
        long have = File.Exists(part) ? new FileInfo(part).Length : 0;
        if (have > zip.Size) {
            UpdateFiles.TryDelete(part);
            have = 0;
        }
        if (have == zip.Size)
            return;
        var (body, resumed) = await src.OpenZipAsync(zip.Name, have, ct).ConfigureAwait(false);
        await using var _ = body;
        if (have > 0)
            log(resumed ? $"download: {zip.Name} resumed at {have} of {zip.Size} bytes"
                        : $"download: {zip.Name}: the source sent the whole file; starting again");
        if (!resumed)
            have = 0;
        var buf = new byte[1 << 16];
        using var stall = CancellationTokenSource.CreateLinkedTokenSource(ct);
        try {
            using var raw = new FileStream(part, resumed ? FileMode.Append : FileMode.Create, FileAccess.Write,
                                           FileShare.Read, 1 << 16);
            using var fs = UpdateFiles.WrapWrite?.Invoke(raw) ?? raw;
            progress?.Invoke(have, zip.Size);
            for (;;) {
                stall.CancelAfter(Stall);
                int n = await body.ReadAsync(buf, stall.Token).ConfigureAwait(false);
                if (n == 0)
                    break;
                if (have + n > zip.Size)
                    throw new UpdateException(UpdateError.Hash, $"{zip.Name}: more bytes than the manifest's {zip.Size}");
                fs.Write(buf, 0, n);
                have += n;
                progress?.Invoke(have, zip.Size);
            }
            fs.Flush();
            raw.Flush(true);
        } catch (Exception x) when (x is IOException && UpdateFiles.IsDiskFull(x)) {
            throw new UpdateException(UpdateError.DiskFull, $"the disk is full ({zip.Name}, {have} bytes down)", x);
        } catch (Exception x) when (x is IOException or HttpRequestException
                                    || x is OperationCanceledException && !ct.IsCancellationRequested) {
            throw new UpdateException(UpdateError.Network, $"the connection dropped at {have} of {zip.Size} bytes "
                                                           + $"({(x is OperationCanceledException ? "stalled" : x.Message)})", x);
        }
        if (have != zip.Size)
            throw new UpdateException(UpdateError.Network, $"the connection ended at {have} of {zip.Size} bytes");
    }

    /// <summary>The SHA-256 of a byte array (lower-case hex).</summary>
    public static string Sha256(byte[] b) => Convert.ToHexStringLower(SHA256.HashData(b));
}
