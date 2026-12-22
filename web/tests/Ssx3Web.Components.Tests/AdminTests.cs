using System.Globalization;
using System.Net;
using System.Security.Claims;
using Bunit;
using Microsoft.AspNetCore.Components;
using Microsoft.Data.Sqlite;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using Ssx3Web.Account;
using Ssx3Web.Admin;
using Ssx3Web.Components.Admin;
using Ssx3Web.Components.Hub;
using Ssx3Web.Components.Pages.Admin;
using Ssx3Web.Data;
using Ssx3Web.Hub;
using Xunit;
using static Ssx3Web.Components.Tests.FakeHub;

namespace Ssx3Web.Components.Tests;

/// <summary>
/// Round WB3a (WEB.md 3.7): web.db (its migrations, the staff table, the append-only audit log), the permissions and
/// their presets, a user's access, and the one admin write path: permission, fresh sign-in, reason, the hub's headers,
/// and the audit row that matches the hub's log by request id.
/// </summary>
public sealed class AdminDataTests : IDisposable
{
    private readonly WebDb db = new(null);
    private readonly StepTime clock = new();
    private readonly HubTestContext.RecordingCache cache = new();
    private readonly StaffStore staff;
    private readonly AuditStore audit;

    public AdminDataTests()
    {
        staff = new StaffStore(db, clock);
        audit = new AuditStore(db, clock);
    }

    private static CancellationToken Cancel => Xunit.TestContext.Current.CancellationToken;

    public void Dispose() => db.Dispose();

    [Fact]
    public async Task A_new_database_migrates_once_to_the_latest_version()
    {
        Assert.True(db.InMemory);
        Assert.Equal(0, await db.VersionAsync(Cancel));
        Assert.Equal(0, await db.MigrateAsync(Cancel));
        Assert.Equal(WebDb.LatestVersion, await db.VersionAsync(Cancel));
        Assert.Equal(WebDb.LatestVersion, await db.MigrateAsync(Cancel));
        Assert.Equal(WebDb.LatestVersion, await db.VersionAsync(Cancel));
    }

    [Fact]
    public async Task A_database_newer_than_the_site_is_refused()
    {
        await db.MigrateAsync(Cancel);
        await ExecAsync(FormattableString.Invariant($"PRAGMA user_version = {WebDb.LatestVersion + 1};"));
        var e = await Assert.ThrowsAsync<InvalidOperationException>(() => db.MigrateAsync(Cancel));
        Assert.Contains("newer than this site", e.Message, StringComparison.Ordinal);
    }

    [Fact]
    public async Task A_file_database_keeps_its_data_in_wal_mode()
    {
        var path = Path.Combine(Path.GetTempPath(), "ssx3web-unit-" + Guid.NewGuid().ToString("N") + ".db");
        try
        {
            using (var file = new WebDb(path))
            {
                Assert.False(file.InMemory);
                await file.MigrateAsync(Cancel);
                await new StaffStore(file, clock).SetAsync(1030, Permissions.Moderator, 1002, Cancel);
                await using var connection = await file.OpenAsync(Cancel);
                await using var command = connection.CreateCommand();
                command.CommandText = "PRAGMA journal_mode;";
                Assert.Equal("wal", (string?)await command.ExecuteScalarAsync(Cancel));
            }
            using var again = new WebDb(path);
            Assert.Equal(WebDb.LatestVersion, await again.MigrateAsync(Cancel));
            Assert.Equal(Presets.Moderator, (await new StaffStore(again, clock).GetAsync(1030, Cancel))?.Preset);
        }
        finally
        {
            SqliteConnection.ClearAllPools();
            foreach (var file in new[] { path, path + "-wal", path + "-shm" })
            {
                File.Delete(file);
            }
        }
    }

    [Fact]
    public async Task The_audit_log_refuses_updates_and_deletes()
    {
        await db.MigrateAsync(Cancel);
        await audit.AppendAsync(Draft(1002, "maintenance.on"), Cancel);
        var update = await Assert.ThrowsAsync<SqliteException>(() => ExecAsync("UPDATE audit_log SET reason = 'x';"));
        Assert.Contains("append-only", update.Message, StringComparison.Ordinal);
        await Assert.ThrowsAsync<SqliteException>(() => ExecAsync("DELETE FROM audit_log;"));
        Assert.Equal("why", Assert.Single(await audit.QueryAsync(new AuditQuery(), Cancel)).Reason);
    }

    [Fact]
    public async Task Staff_are_set_with_known_permissions_and_their_preset_follows_the_set()
    {
        await db.MigrateAsync(Cancel);
        var moderator = await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        Assert.Equal(Presets.Moderator, moderator.Preset);
        Assert.Equal(1002, moderator.GrantedBy);
        Assert.Equal(Permissions.Moderator.Order(StringComparer.Ordinal),
            moderator.Permissions.Order(StringComparer.Ordinal));

        clock.Advance(TimeSpan.FromMinutes(5));
        var custom = await staff.SetAsync(1030, [Permissions.AccountsView, Permissions.News], 1002, Cancel);
        Assert.Equal(Presets.Custom, custom.Preset);
        Assert.Equal(moderator.GrantedAt, custom.GrantedAt);
        Assert.Equal(moderator.GrantedAt + TimeSpan.FromMinutes(5), custom.UpdatedAt);
        Assert.Equal([Permissions.AccountsView, Permissions.News], (await staff.GetAsync(1030, Cancel))!.Permissions
            .Order(StringComparer.Ordinal));

        await staff.SetAsync(1040, Permissions.Admin, 1002, Cancel);
        Assert.Equal([1030L, 1040L], (await staff.ListAsync(Cancel)).Select(s => s.AccountId));
        Assert.Equal(Presets.Admin, (await staff.GetAsync(1040, Cancel))!.Preset);

        await Assert.ThrowsAsync<ArgumentException>(() => staff.SetAsync(1050, [], 1002, Cancel));
        await Assert.ThrowsAsync<ArgumentException>(() => staff.SetAsync(1050, ["root"], 1002, Cancel));
        Assert.Null(await staff.GetAsync(1050, Cancel));

        Assert.True(await staff.RemoveAsync(1030, Cancel));
        Assert.False(await staff.RemoveAsync(1030, Cancel));
        Assert.Null(await staff.GetAsync(1030, Cancel));
        Assert.Equal(0L, await CountAsync("SELECT count(*) FROM staff_permissions WHERE account_id = 1030;"));
    }

    [Fact]
    public async Task The_audit_log_reads_newest_first_with_filters_and_pages()
    {
        await db.MigrateAsync(Cancel);
        var first = await audit.AppendAsync(Draft(1002, "staff.set", "account:1030"), Cancel);
        clock.Advance(TimeSpan.FromSeconds(1));
        await audit.AppendAsync(Draft(1030, "maintenance.on", "server"), Cancel);
        clock.Advance(TimeSpan.FromSeconds(1));
        await audit.AppendAsync(Draft(1002, "staff.remove", "account:1030"), Cancel);
        clock.Advance(TimeSpan.FromSeconds(1));
        var last = await audit.AppendAsync(Draft(1002, "maintenance.off", "server", reason: new string('r', 1000)),
            Cancel);

        var all = await audit.QueryAsync(new AuditQuery(), Cancel);
        Assert.Equal(["maintenance.off", "staff.remove", "maintenance.on", "staff.set"], all.Select(r => r.Action));
        Assert.Equal(last, all[0].Id);
        Assert.Equal(AuditStore.MaxField, all[0].Reason.Length);
        Assert.Equal(new DateTimeOffset(2026, 12, 10, 12, 0, 3, TimeSpan.Zero), all[0].At);

        Assert.Equal(["staff.remove", "staff.set"],
            (await audit.QueryAsync(new AuditQuery(Action: "staff."), Cancel)).Select(r => r.Action));
        Assert.Equal(["maintenance.on"],
            (await audit.QueryAsync(new AuditQuery(Action: "maintenance.on"), Cancel)).Select(r => r.Action));
        Assert.Empty(await audit.QueryAsync(new AuditQuery(Action: "maintenance"), Cancel));
        Assert.Equal(["maintenance.on"],
            (await audit.QueryAsync(new AuditQuery(ActorId: 1030), Cancel)).Select(r => r.Action));
        Assert.Equal(2, (await audit.QueryAsync(new AuditQuery(Target: "account:1030"), Cancel)).Count);

        var page = await audit.QueryAsync(new AuditQuery(Limit: 2), Cancel);
        var older = await audit.QueryAsync(new AuditQuery(Before: page[^1].Id, Limit: 2), Cancel);
        Assert.Equal(["maintenance.on", "staff.set"], older.Select(r => r.Action));
        Assert.Equal(first, older[^1].Id);
        Assert.Single(await audit.QueryAsync(new AuditQuery(Limit: 0), Cancel));
    }

    [Fact]
    public void Presets_name_the_set_they_match()
    {
        Assert.Equal(Presets.Moderator, Permissions.PresetOf(Permissions.Moderator));
        Assert.Equal(Presets.Admin, Permissions.PresetOf(Permissions.Admin));
        Assert.Equal(Presets.Custom, Permissions.PresetOf(new HashSet<string> { Permissions.AccountsView }));
        Assert.Equal(Permissions.All.Count, Permissions.Admin.Count);
        Assert.All(Permissions.All, p => Assert.True(Permissions.IsKnown(p.Name)));
        Assert.True(Permissions.Moderator.IsSubsetOf(Permissions.Admin));
        Assert.DoesNotContain(Permissions.Maintenance, Permissions.Moderator);
        Assert.False(Permissions.IsKnown("staff"));
        Assert.Equal("Moderator", Presets.Label(Presets.Moderator));
    }

    [Fact]
    public async Task Access_comes_from_the_root_role_or_web_db_at_each_read()
    {
        await db.MigrateAsync(Cancel);
        var access = new StaffAccess(staff);

        Assert.False((await access.GetAsync(new ClaimsPrincipal(new ClaimsIdentity()), Cancel)).IsStaff);

        var root = await access.GetAsync(User(1002, "Kestrel", root: true), Cancel);
        Assert.True(root.IsRoot && root.CanManageStaff && root.Can(Permissions.AccountsDelete));
        Assert.Equal("Root admin", root.RoleLabel);

        var player = await access.GetAsync(User(1030, "Slope23"), Cancel);
        Assert.Equal(1030, player.AccountId);
        Assert.False(player.IsStaff || player.Can(Permissions.AccountsView));

        await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        var moderator = await access.GetAsync(User(1030, "Slope23"), Cancel);
        Assert.True(moderator.IsStaff && moderator.Can(Permissions.AccountsBan));
        Assert.False(moderator.Can(Permissions.Maintenance) || moderator.CanManageStaff);
        Assert.Equal("Moderator", moderator.RoleLabel);

        await staff.RemoveAsync(1030, Cancel);
        Assert.False((await access.GetAsync(User(1030, "Slope23"), Cancel)).IsStaff);
    }

    [Fact]
    public async Task Staff_need_discord_two_factor_on_the_sign_in()
    {
        await db.MigrateAsync(Cancel);
        var access = new StaffAccess(staff);

        var root = await access.GetAsync(User(1002, "Kestrel", root: true, twoFactor: false), Cancel);
        Assert.True(root.NeedsTwoFactor);
        Assert.False(root.IsStaff || root.IsRoot || root.CanManageStaff || root.Can(Permissions.AccountsView));
        Assert.True((await access.GetAsync(User(1002, "Kestrel", root: true), Cancel)).IsRoot);

        await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        var moderator = await access.GetAsync(User(1030, "Slope23", twoFactor: false), Cancel);
        Assert.True(moderator.NeedsTwoFactor);
        Assert.False(moderator.IsStaff || moderator.Can(Permissions.AccountsBan));
        Assert.True((await access.GetAsync(User(1030, "Slope23"), Cancel)).IsStaff);

        var player = await access.GetAsync(User(1050, "Slope43", twoFactor: false), Cancel);
        Assert.False(player.NeedsTwoFactor || player.IsStaff);                  // not staff: nothing to ask for

        var actions = NewActions();
        var (hub, handler) = Client(_ => Json(HttpStatusCode.OK, "{}"));
        var result = await actions.RunAsync(User(1002, "Kestrel", root: true, twoFactor: false),
            AdminCatalog.MaintenanceOn, "server", "testing", (write, cancel) => hub.SetMaintenanceAsync("x", write, cancel),
            Cancel);
        Assert.Equal(AdminOutcome.Denied, result.Outcome);
        Assert.Equal(0, handler.Calls);
    }

    [Fact]
    public async Task A_write_without_the_permission_is_refused_and_audited()
    {
        await db.MigrateAsync(Cancel);
        await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        var actions = NewActions();
        var (hub, handler) = Client(_ => Json(HttpStatusCode.OK, "{}"));

        var result = await actions.RunAsync(User(1030, "Slope23"), AdminCatalog.MaintenanceOn, "server", "testing",
            (write, cancel) => hub.SetMaintenanceAsync("x", write, cancel), Cancel);
        var staffChange = await actions.RunLocalAsync(User(1030, "Slope23"), AdminCatalog.StaffSet, "account:1040",
            "testing", (_, _) => Task.FromResult(true), Cancel);

        Assert.Equal(AdminOutcome.Denied, result.Outcome);
        Assert.Equal(AdminOutcome.Denied, staffChange.Outcome);
        Assert.Equal(0, handler.Calls);
        Assert.Equal(["denied", "denied"], (await audit.QueryAsync(new AuditQuery(ActorId: 1030), Cancel))
            .Select(r => r.Result));

        var stranger = await actions.RunAsync(User(1050, "Slope43"), AdminCatalog.MaintenanceOn, "server", "x",
            (write, cancel) => hub.SetMaintenanceAsync("x", write, cancel), Cancel);
        Assert.Equal(AdminOutcome.Denied, stranger.Outcome);
        var signedOut = await actions.RunAsync(new ClaimsPrincipal(new ClaimsIdentity()), AdminCatalog.MaintenanceOn,
            "server", "x", (write, cancel) => hub.SetMaintenanceAsync("x", write, cancel), Cancel);
        Assert.Equal(AdminOutcome.Denied, signedOut.Outcome);
        Assert.Equal(3, (await audit.QueryAsync(new AuditQuery(), Cancel)).Count);
    }

    [Fact]
    public async Task A_destructive_write_needs_a_sign_in_from_the_last_15_minutes_and_a_reason()
    {
        await db.MigrateAsync(Cancel);
        var actions = NewActions();
        var (hub, handler) = Client(_ => Json(HttpStatusCode.OK, "{}"));
        Task<HubResult<HubMaintenanceChanged>> Write(HubWrite write, CancellationToken cancel) =>
            hub.SetMaintenanceAsync("x", write, cancel);

        var stale = User(1002, "Kestrel", root: true, age: TimeSpan.FromMinutes(16));
        Assert.False(actions.IsFresh(stale));
        Assert.Equal(AdminOutcome.StepUp,
            (await actions.RunAsync(stale, AdminCatalog.MaintenanceOn, "server", "ok", Write, Cancel)).Outcome);
        var noTime = User(1002, "Kestrel", root: true, noTime: true);
        Assert.Equal(AdminOutcome.StepUp,
            (await actions.RunAsync(noTime, AdminCatalog.MaintenanceOn, "server", "ok", Write, Cancel)).Outcome);

        var fresh = User(1002, "Kestrel", root: true, age: TimeSpan.FromMinutes(14));
        Assert.True(actions.IsFresh(fresh));
        foreach (var reason in new[] { null, "", "   ", new string('x', 201), "line\nbreak" })
        {
            Assert.Equal(AdminOutcome.BadReason,
                (await actions.RunAsync(fresh, AdminCatalog.MaintenanceOn, "server", reason, Write, Cancel)).Outcome);
        }
        Assert.Equal(0, handler.Calls);
        Assert.Empty(await audit.QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal("trimmed", AdminActions.CleanReason("  trimmed  "));
        Assert.Equal(200, AdminActions.CleanReason(new string('y', 200))!.Length);
    }

    [Fact]
    public async Task A_write_sends_the_actor_reason_and_request_id_and_audits_the_same_id()
    {
        await db.MigrateAsync(Cancel);
        var actions = NewActions();
        var (hub, handler) = Client(_ => Json(HttpStatusCode.OK,
            """{"maintenance": {"on": true, "message": "Back at 20:00"}, "changed": true}"""));
        var root = User(1002, "Kestrel", root: true);

        var result = await actions.RunAsync(root, AdminCatalog.MaintenanceOn, "server", " deploy 0.6.1, 10 min ",
            (write, cancel) => hub.SetMaintenanceAsync("Back at 20:00", write, cancel), Cancel,
            detail: "Back at 20:00");

        Assert.Equal(AdminOutcome.Ok, result.Outcome);
        Assert.True(result.Value!.Maintenance.On);
        Assert.Null(result.Message);
        var request = handler.Last!;
        Assert.Equal(HttpMethod.Put, request.Method);
        Assert.Equal("/i/v1/maintenance", request.RequestUri!.AbsolutePath);
        Assert.Equal("1002", request.Headers.GetValues("X-Actor").Single());
        Assert.Equal("deploy%200.6.1%2C%2010%20min", request.Headers.GetValues("X-Reason").Single());
        var rid = request.Headers.GetValues("X-Request-Id").Single();
        Assert.Matches("^web-[0-9a-f]{32}$", rid);
        Assert.Equal(rid, result.RequestId);

        var row = Assert.Single(await audit.QueryAsync(new AuditQuery(), Cancel));
        Assert.Equal((1002L, "Kestrel", "maintenance.on", "server", "deploy 0.6.1, 10 min", "Back at 20:00", "ok", rid),
            (row.ActorId, row.ActorName, row.Action, row.Target, row.Reason, row.Detail, row.Result, row.RequestId));
        Assert.Equal([SiteCache.HubTag], cache.Evicted);        // round WB7b: the cached public pages go
    }

    [Fact]
    public async Task A_write_the_hub_refuses_or_misses_is_audited_with_how_it_ended()
    {
        await db.MigrateAsync(Cancel);
        var actions = NewActions();
        var (off, _) = Client(_ => Json(HttpStatusCode.Forbidden,
            """{"error": "writes_off", "message": "Internal writes are off."}"""));
        var (gone, _) = Client(_ => throw new HttpRequestException("Connection refused"));
        var root = User(1002, "Kestrel", root: true);

        var refused = await actions.RunAsync(root, AdminCatalog.MaintenanceOff, "server", "done",
            (write, cancel) => off.ClearMaintenanceAsync(write, cancel), Cancel);
        var missed = await actions.RunAsync(root, AdminCatalog.MaintenanceOff, "server", "done",
            (write, cancel) => gone.ClearMaintenanceAsync(write, cancel), Cancel);

        Assert.Equal(AdminOutcome.Failed, refused.Outcome);
        Assert.Equal("Internal writes are off.", refused.Message);
        Assert.Equal(AdminOutcome.Failed, missed.Outcome);
        Assert.Equal(["unreachable", "403 writes_off"],
            (await audit.QueryAsync(new AuditQuery(), Cancel)).Select(r => r.Result));
    }

    [Fact]
    public async Task A_staff_change_runs_the_same_path_and_a_failed_one_is_audited()
    {
        await db.MigrateAsync(Cancel);
        var actions = NewActions();
        var root = User(1002, "Kestrel", root: true);

        var saved = await actions.RunLocalAsync(root, AdminCatalog.StaffSet, "account:1030", "new moderator",
            (by, cancel) => staff.SetAsync(1030, Permissions.Moderator, by, cancel), Cancel, detail: "moderator");
        var bad = await actions.RunLocalAsync(root, AdminCatalog.StaffSet, "account:1031", "typo",
            (by, cancel) => staff.SetAsync(1031, ["nope"], by, cancel), Cancel);

        Assert.Equal(AdminOutcome.Ok, saved.Outcome);
        Assert.Equal(1002, saved.Value!.GrantedBy);
        Assert.Equal(AdminOutcome.Failed, bad.Outcome);
        Assert.StartsWith("The change wasn't saved", bad.Message, StringComparison.Ordinal);
        Assert.Null(await staff.GetAsync(1031, Cancel));
        Assert.Equal(["failed", "ok"], (await audit.QueryAsync(new AuditQuery(), Cancel)).Select(r => r.Result));
    }

    private AdminActions NewActions(string? root = null) => new(new StaffAccess(staff), audit, staff,
        new HubClient(new HttpClient(new MapHandler(this)) { BaseAddress = HubConnection.BaseAddress },
            HubSecrets.Parse("SSX3_INTERNAL_SECRET=" + Secret + "\n"), NullLogger<HubClient>.Instance),
        clock, Options.Create(new AdminOptions { RootAdminDiscordId = root }), NullLogger<AdminActions>.Instance, cache);

    // Round WB3b: the hub the staff guard asks whose account a Discord id is (GET .../by-discord/{id}).
    private readonly Dictionary<string, string> hubPaths = new(StringComparer.Ordinal);
    private bool hubDown;

    private sealed class MapHandler(AdminDataTests test) : HttpMessageHandler
    {
        protected override Task<HttpResponseMessage> SendAsync(HttpRequestMessage request, CancellationToken cancel) =>
            test.hubDown ? throw new HttpRequestException("hub down")
            : Task.FromResult(test.hubPaths.TryGetValue(request.RequestUri!.AbsolutePath, out var reply)
                ? Json(HttpStatusCode.OK, reply)
                : Json(HttpStatusCode.NotFound, """{"error":"not_found","message":"No such thing."}"""));
    }

    private int writes;

    /// <summary>A hub write that only counts itself.</summary>
    private Task<HubResult<string>> Write(HubWrite write, CancellationToken cancel)
    {
        writes++;
        return Task.FromResult(HubResult<string>.Ok("done", null));
    }

    [Fact]
    public async Task Only_the_root_admin_acts_on_a_staff_members_or_the_root_admins_account()
    {
        await db.MigrateAsync(Cancel);
        await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        await staff.SetAsync(1040, Permissions.Moderator, 1002, Cancel);
        hubPaths["/i/v1/accounts/by-discord/111"] = """{"status":"ok","id":1002}""";
        var actions = NewActions(root: "111");
        var moderator = User(1030, "Slope23");
        var root = User(1002, "Kestrel", root: true);

        var onStaff = await actions.RunAsync(moderator, AdminCatalog.AccountKick, "account:1040", "test", Write, Cancel,
            account: 1040);
        var onRoot = await actions.RunAsync(moderator, AdminCatalog.AccountBan, "account:1002", "test", Write, Cancel,
            account: 1002);
        var onPlayer = await actions.RunAsync(moderator, AdminCatalog.AccountBan, "account:1050", "griefing", Write,
            Cancel, account: 1050);
        var rootOnStaff = await actions.RunAsync(root, AdminCatalog.AccountBan, "account:1040", "test", Write, Cancel,
            account: 1040);
        var ownBan = await actions.RunAsync(root, AdminCatalog.AccountDelete, "account:1002", "test", Write, Cancel,
            account: 1002);
        var ownKick = await actions.RunAsync(root, AdminCatalog.AccountKick, "account:1002", "test", Write, Cancel,
            account: 1002);

        Assert.Equal(AdminOutcome.Denied, onStaff.Outcome);
        Assert.Equal("Only the root admin can do that to a staff member's account.", onStaff.Message);
        Assert.Equal(AdminOutcome.Denied, onRoot.Outcome);
        Assert.Equal("Only the root admin can do that to the root admin's account.", onRoot.Message);
        Assert.Equal(AdminOutcome.Ok, onPlayer.Outcome);
        Assert.Equal(AdminOutcome.Ok, rootOnStaff.Outcome);
        Assert.Equal(AdminOutcome.Denied, ownBan.Outcome);
        Assert.Equal("You can't do that to your own account here.", ownBan.Message);
        Assert.Equal(AdminOutcome.Ok, ownKick.Outcome);
        Assert.Equal(3, writes);
        Assert.Equal(["ok", "denied: own account", "ok", "ok", "denied: root account", "denied: staff account"],
            (await audit.QueryAsync(new AuditQuery(), Cancel)).Select(r => r.Result));
    }

    [Fact]
    public async Task The_staff_guard_fails_closed_when_the_hub_cant_say_whose_account_it_is()
    {
        await db.MigrateAsync(Cancel);
        await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        hubDown = true;
        var actions = NewActions(root: "111");

        var moderator = await actions.RunAsync(User(1030, "Slope23"), AdminCatalog.AccountKick, "account:1050", "test",
            Write, Cancel, account: 1050);
        var root = await actions.RunAsync(User(1002, "Kestrel", root: true), AdminCatalog.AccountKick, "account:1050",
            "test", Write, Cancel, account: 1050);

        Assert.Equal(AdminOutcome.Denied, moderator.Outcome);
        Assert.Equal("The game server couldn't be asked whose account this is. Try again.", moderator.Message);
        Assert.Equal(AdminOutcome.Ok, root.Outcome);
        Assert.Equal(1, writes);
    }

    [Fact]
    public async Task A_Discord_id_ban_is_guarded_as_the_account_that_has_it()
    {
        await db.MigrateAsync(Cancel);
        await staff.SetAsync(1030, Permissions.Moderator, 1002, Cancel);
        await staff.SetAsync(1040, Permissions.Moderator, 1002, Cancel);
        hubPaths["/i/v1/accounts/by-discord/111"] = """{"status":"ok","id":1002}""";
        hubPaths["/i/v1/accounts/by-discord/222"] = """{"status":"ok","id":1040}""";
        hubPaths["/i/v1/accounts/by-discord/333"] = """{"status":"none","id":null}""";
        var actions = NewActions(root: "111");
        var moderator = User(1030, "Slope23");

        async Task<AdminResult<string>> Ban(ClaimsPrincipal who, string id) =>
            await actions.RunAsync(who, AdminCatalog.DiscordBan, "discord:" + id, "test", Write, Cancel, discord: id);

        Assert.Equal("Only the root admin can do that to the root admin's account.",
            (await Ban(moderator, "111")).Message);
        Assert.Equal("Only the root admin can do that to a staff member's account.",
            (await Ban(moderator, "222")).Message);
        Assert.Equal(AdminOutcome.Ok, (await Ban(moderator, "333")).Outcome);
        Assert.Equal("You can't do that to your own account here.",
            (await Ban(User(1002, "Kestrel", root: true), "111")).Message);
        Assert.Equal(1, writes);
    }

    [Theory]
    [InlineData("  for Sam  ", "for Sam")]
    [InlineData("Discord: sam#0001 (EU)", "Discord: sam#0001 (EU)")]
    [InlineData("", null)]
    [InlineData("   ", null)]
    [InlineData("caf\u00e9", null)]
    [InlineData("tab\there", null)]
    public void An_invite_note_is_printable_ascii_up_to_60(string text, string? clean) =>
        Assert.Equal(clean, AdminInvites.CleanNote(text));

    [Fact]
    public void An_invite_note_over_60_characters_is_refused() =>
        Assert.Null(AdminInvites.CleanNote(new string('a', 61)));

    /// <summary>A signed-in user: account <paramref name="id"/>, signed in <paramref name="age"/> ago (none with
    /// <paramref name="noTime"/>).</summary>
    private ClaimsPrincipal User(long id, string name, bool root = false, TimeSpan age = default,
        bool noTime = false, bool twoFactor = true) =>
        Principal(id, name, root, noTime ? null : clock.GetUtcNow() - age, twoFactor);

    internal static ClaimsPrincipal Principal(long id, string name, bool root, DateTimeOffset? signedIn,
        bool twoFactor = true)
    {
        var claims = new List<Claim>
        {
            new(ClaimTypes.NameIdentifier, id.ToString(CultureInfo.InvariantCulture)),
            new(ClaimTypes.Name, name),
        };
        if (root)
        {
            claims.Add(new Claim(ClaimTypes.Role, SiteAuth.AdminRole));
            claims.Add(new Claim(ClaimTypes.Role, SiteAuth.RootRole));
        }
        if (signedIn is { } at)
        {
            claims.Add(new Claim(SiteAuth.SignedInClaim,
                at.ToUnixTimeSeconds().ToString(CultureInfo.InvariantCulture)));
        }
        if (twoFactor)
        {
            claims.Add(new Claim(SiteAuth.TwoFactorClaim, "true"));            // round WB9: staff need it
        }
        return new ClaimsPrincipal(new ClaimsIdentity(claims, "test"));
    }

    private static AuditDraft Draft(long actor, string action, string target = "", string reason = "why") =>
        new(actor, "Rider" + actor, action, target, reason, "", "ok", "web-" + Guid.NewGuid().ToString("N"));

    private async Task ExecAsync(string sql)
    {
        await using var connection = await db.OpenAsync(Cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = sql;
        await command.ExecuteNonQueryAsync(Cancel);
    }

    private async Task<long> CountAsync(string sql)
    {
        await using var connection = await db.OpenAsync(Cancel);
        await using var command = connection.CreateCommand();
        command.CommandText = sql;
        return (long)(await command.ExecuteScalarAsync(Cancel))!;
    }
}

/// <summary>Round WB3a: the admin pages as they first render (prerendered, before the circuit): the shell's access,
/// its menu, and "No access".</summary>
public sealed class AdminPageTests : HubTestContext
{
    [Fact]
    public void The_shell_shows_no_access_to_a_player_and_a_signed_out_user()
    {
        SignIn(1030, "Slope23");
        var player = Render<AdminShell>(p => p
            .Add(s => s.Current, "dashboard")
            .Add(s => s.ChildContent, (RenderFragment<StaffView>)(_ => b => b.AddContent(0, "secret"))));
        player.WaitForAssertion(() => Assert.Contains("No access", player.Markup, StringComparison.Ordinal));
        Assert.Contains("The admin panel is for the alpha's staff.", player.Find(".admin").TextContent,
            StringComparison.Ordinal);
        Assert.DoesNotContain("secret", player.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public async Task The_shell_shows_a_moderator_their_pages_and_refuses_the_root_only_one()
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, Permissions.Moderator, 1002,
            Xunit.TestContext.Current.CancellationToken);
        SignIn(1030, "Slope23");
        var dashboard = Render<AdminShell>(p => p
            .Add(s => s.Current, "dashboard")
            .Add(s => s.ChildContent, (RenderFragment<StaffView>)(v => b => b.AddContent(0, "page for " + v.Name))));
        dashboard.WaitForAssertion(() =>
            Assert.Contains("page for Slope23", dashboard.Markup, StringComparison.Ordinal));
        Assert.Equal(["Dashboard", "Accounts", "Events", "Boards"],
            dashboard.FindAll(".admin-nav__link").Select(a => a.TextContent));
        Assert.Equal("Slope23 · Moderator", dashboard.Find(".admin-nav__who").TextContent);
        Assert.Equal("page", dashboard.Find(".admin-nav__link").GetAttribute("aria-current"));

        var staffPage = Render<AdminShell>(p => p
            .Add(s => s.Current, "staff")
            .Add(s => s.RootOnly, true)
            .Add(s => s.ChildContent, (RenderFragment<StaffView>)(_ => b => b.AddContent(0, "staff list"))));
        staffPage.WaitForAssertion(() => Assert.Contains("No access", staffPage.Markup, StringComparison.Ordinal));
        Assert.Contains("Your role doesn't include this page.", staffPage.Find(".admin").TextContent,
            StringComparison.Ordinal);

        var audit = Render<AdminShell>(p => p
            .Add(s => s.Current, "audit")
            .Add(s => s.Permission, Permissions.AuditView)
            .Add(s => s.ChildContent, (RenderFragment<StaffView>)(_ => b => b.AddContent(0, "audit rows"))));
        audit.WaitForAssertion(() => Assert.Contains("No access", audit.Markup, StringComparison.Ordinal));
    }

    [Fact]
    public void The_root_admin_sees_the_whole_menu_and_the_header_link()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        var shell = Render<AdminShell>(p => p
            .Add(s => s.Current, "audit")
            .Add(s => s.ChildContent, (RenderFragment<StaffView>)(_ => b => b.AddContent(0, "audit rows"))));
        shell.WaitForAssertion(() => Assert.Contains("audit rows", shell.Markup, StringComparison.Ordinal));
        Assert.Equal(["Dashboard", "Accounts", "Deletions", "Invites", "Events", "Boards", "Crash reports", "News", "Staff", "Audit log"],
            shell.FindAll(".admin-nav__link").Select(a => a.TextContent));
        Assert.Equal("Kestrel · Root admin", shell.Find(".admin-nav__who").TextContent);
    }

    [Fact]
    public void The_reason_dialog_asks_for_a_fresh_sign_in_when_the_last_is_old()
    {
        var dialog = Render<ReasonDialog>(p => p
            .Add(d => d.Open, true)
            .Add(d => d.Title, "Turn maintenance on?")
            .Add(d => d.ConfirmText, "Turn it on")
            .Add(d => d.Destructive, true)
            .Add(d => d.NeedsStepUp, true));
        Assert.Contains("needs a recent sign-in", dialog.Markup, StringComparison.Ordinal);
        var link = dialog.Find("a[href^='signin/discord?returnUrl=']");
        Assert.Equal("false", link.GetAttribute("data-enhance-nav"));
        Assert.Empty(dialog.FindAll("textarea"));

        var asks = Render<ReasonDialog>(p => p
            .Add(d => d.Open, true)
            .Add(d => d.Title, "Turn maintenance on?")
            .Add(d => d.ConfirmText, "Turn it on")
            .Add(d => d.Error, "Internal writes are off."));
        Assert.Equal("200", asks.Find("textarea").GetAttribute("maxlength"));
        Assert.True(asks.Find("[data-test=confirm]").HasAttribute("disabled"));
        Assert.Contains("Internal writes are off.", asks.Find(".site-error").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void Admin_words_read_well()
    {
        var now = new DateTimeOffset(2026, 12, 11, 17, 5, 9, TimeSpan.Zero);
        Assert.Equal("11 Dec 17:05", AdminText.When(now));
        Assert.Equal("11 Dec 2026 17:05:09 UTC", AdminText.Exact(now));
        Assert.Equal("4:07", AdminText.Elapsed(now - TimeSpan.FromSeconds(247), now));
        Assert.Equal("Starting", AdminText.Elapsed(null, now));
        Assert.Equal("45 min", AdminText.Uptime(45 * 60));
        Assert.Equal("3 h 12 min", AdminText.Uptime(3 * 3600 + 12 * 60));
        Assert.Equal("1 day 4 h", AdminText.Uptime(28 * 3600));
        Assert.Equal("2 days 0 h", AdminText.Uptime(48 * 3600));
        Assert.Equal("Riding", AdminText.State("racing"));
        Assert.Equal("Refused: no permission", AdminText.Result("denied"));
        Assert.Equal("Refused (403 writes_off)", AdminText.Result("403 writes_off"));
        Assert.Equal("Refused: a staff member's account", AdminText.Result("denied: staff account"));
        Assert.Equal("Ended early", AdminText.Outcome("ended"));
        Assert.Equal("Lost (hub restart)", AdminText.Outcome("lost"));
        Assert.Equal("1:56.83", AdminText.Result("race", 116830, -1));
        Assert.Equal("-", AdminText.Result("race", -1, 500));
        Assert.Equal(HubFormat.Score(30000), AdminText.Result("bigair", -1, 30000));
        Assert.Equal("812 B", AdminText.Size(812));
        Assert.Equal("4.2 KB", AdminText.Size(4300));
        Assert.Equal("Slopestyle · Jam", AdminText.Event("Slopestyle", "jam"));
        // round MF (fork issue #104): the course type and the mode where the event's name alone leaves one out
        Assert.Equal("Backcountry · Race", AdminText.Event("race", "Race", "", -1, 14));
        Assert.Equal("Backcountry · Race", AdminText.Event("race", "Race", "", 1, 22, "backcountry"));
        Assert.Equal("Race", AdminText.Event("race", "Race", "", 1, 22));
        Assert.Equal("Race", AdminText.Event("race", "Race", "", -1, 4));
        Assert.Equal("Race", AdminText.Event("race", "Race", "", 1, 22));
        Assert.Equal("Backcountry · Jam", AdminText.Event("bcjam", "Backcountry", "jam", -1, 15));
        Assert.Equal("Big Air · Showoff", AdminText.Event("bigair", "Big Air", "showoff", -1, 8));
        Assert.Equal("Marathon · Race", AdminText.Event("peakrace", "Marathon Race", "", -1, 16));
        Assert.Equal("Marathon · Jam", AdminText.Event("peakjam", "Marathon", "jam", -1, 14));
        Assert.Equal("Free Ride", AdminText.Event("freeride", "Free Ride", "", -1, 14));
        Assert.Equal("Deleted rider", CrashText.Rider("Zephyr", true, 1001));
        Assert.Equal("account 1001", CrashText.Rider("", false, 1001));
        var status = HubClientJson();
        Assert.True(AdminText.OffBuild("0.5.0-alpha+old", status));
        Assert.False(AdminText.OffBuild("0.6.0-alpha+abc", status));
        Assert.False(AdminText.OffBuild("", status));
    }

    private static HubStatus HubClientJson() =>
        System.Text.Json.JsonSerializer.Deserialize(StatusJson, HubJson.Default.HubStatus)!;

    // Round WB3b: the account page and the account list.

    private const string AccountJson = """
        {"account":{"id":1050,"name":"Powder_Day","name_set":true,"provider":"discord",
         "created_at":"2026-12-01T10:00:00Z","invite":"friends","banned":true,"ban_reason":"griefing in lobbies",
         "lobby":null,"racing":false,"signed_in":false,"build":"aaa25bd6","build_label":"0.6.1-alpha",
         "name_changed_at":null,"name_cooldown_until":null,
         "families":[{"id":"f1","device":"Windows PC","created_at":null,"last_used_at":"2026-12-11T10:00:00Z",
                      "expires_at":"2027-01-10T10:00:00Z"}]}}
        """;

    private const string ListJson = """
        {"items":[
          {"id":1050,"name":"Powder_Day","name_set":true,"provider":"discord","created_at":"2026-12-01T10:00:00Z",
           "invite":"friends","banned":false,"ban_reason":"","lobby":"K7QX2M","racing":false,"signed_in":true,
           "build":"aaa25bd6","build_label":"0.6.1-alpha","discord_id":"333","discord_name":"samwise"},
          {"id":1060,"name":"Samurai_Jack","name_set":true,"provider":"discord","created_at":"2026-12-02T10:00:00Z",
           "invite":"friends","banned":false,"ban_reason":"","lobby":null,"racing":true,"signed_in":true,
           "build":"aaa25bd6","build_label":"0.6.1-alpha","discord_id":"444","discord_name":"jack"}],
         "next":null}
        """;

    [Fact]
    public async Task The_account_page_shows_a_moderator_the_account_and_only_their_actions()
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, Permissions.Moderator, 1002,
            Xunit.TestContext.Current.CancellationToken);
        SignIn(1030, "Slope23");
        UseHubPath("/i/v1/accounts/1050", AccountJson);

        var page = Render<AdminAccount>(p => p.Add(x => x.Id, 1050L));
        page.WaitForAssertion(() => Assert.Contains("Powder_Day", page.Find("[data-test=account]").TextContent,
            StringComparison.Ordinal));
        Assert.Contains("Ban: griefing in lobbies", page.Find(".admin-quote").TextContent, StringComparison.Ordinal);
        Assert.Equal(["Signed out", "Banned"], page.FindAll(".admin-chips .hub-chip").Select(c => c.TextContent));
        Assert.Equal(["Kick", "Unban"],
            page.FindAll("[data-test=actions] .admin-actions .hub-btn").Select(b => b.TextContent.Trim()));
        Assert.Empty(page.FindAll("#rename"));
        Assert.Contains("Windows PC", page.Find("[data-test=devices]").TextContent, StringComparison.Ordinal);
        Assert.Empty(page.FindAll("[data-test=history]"));
        Assert.DoesNotContain("Discord", page.Find("[data-test=account]").TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void The_account_page_shows_the_root_admin_every_action_the_discord_id_and_the_history()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/accounts/1050", AccountJson);
        UseHubPath("/i/v1/accounts", ListJson);

        var page = Render<AdminAccount>(p => p.Add(x => x.Id, 1050L));
        page.WaitForAssertion(() => Assert.Contains("samwise", page.Find("[data-test=account]").TextContent,
            StringComparison.Ordinal));
        Assert.Equal(["Kick", "Unban", "Delete account"],
            page.FindAll("[data-test=actions] .admin-actions .hub-btn").Select(b => b.TextContent.Trim()));
        Assert.Single(page.FindAll("#rename"));
        Assert.Contains("No admin action on this account yet.", page.Find("[data-test=history]").TextContent,
            StringComparison.Ordinal);
    }

    [Fact]
    public async Task The_account_page_offers_sign_out_everywhere_to_staff_who_may_not_kick()
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, [Permissions.AccountsView, Permissions.AccountsRevoke],
            1002, Xunit.TestContext.Current.CancellationToken);
        SignIn(1030, "Slope23");
        UseHubPath("/i/v1/accounts/1050", AccountJson);
        var page = Render<AdminAccount>(p => p.Add(x => x.Id, 1050L));
        page.WaitForAssertion(() => Assert.Equal(["Sign out everywhere"],
            page.FindAll("[data-test=actions] .admin-actions .hub-btn").Select(b => b.TextContent.Trim())));
        Assert.Single(page.FindAll("[data-test=devices] .hub-btn"));
    }

    [Fact]
    public void The_account_page_says_when_it_cant_read_the_account()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/accounts/9999", """{"error":"not_found","message":"No such account."}""");
        var page = Render<AdminAccount>(p => p.Add(x => x.Id, 9999L));
        page.WaitForAssertion(() => Assert.NotEmpty(page.FindAll(".site-error")));
    }

    [Fact]
    public async Task The_account_list_hides_discord_matches_and_ids_from_staff_without_discord()
    {
        await Services.GetRequiredService<StaffStore>().SetAsync(1030, Permissions.Moderator, 1002,
            Xunit.TestContext.Current.CancellationToken);
        SignIn(1030, "Slope23");
        UseHubPath("/i/v1/accounts", ListJson);

        var list = Render<AdminAccounts>();
        list.WaitForAssertion(() => Assert.Equal(2, list.FindAll("[data-test=accounts] tbody tr").Count));
        Assert.DoesNotContain("Discord", list.Find("thead").TextContent, StringComparison.Ordinal);
        Assert.DoesNotContain("samwise", list.Markup, StringComparison.Ordinal);
        Assert.Equal(["In a lobby", "In an event"],
            list.FindAll("[data-test=accounts] tbody tr td:nth-child(3)").Select(c => c.TextContent));
        Assert.Empty(list.FindAll("[data-test=discord-ban]"));

        // The fake hub finds both for "sam" (one by its Discord name); a moderator sees the rider-name match only.
        list.Find("#account-search").Change("sam");
        list.Find("form.admin-filters").Submit();
        list.WaitForAssertion(() => Assert.Equal(["Samurai_Jack"],
            list.FindAll("[data-test=accounts] tbody tr td:first-child a").Select(a => a.TextContent)));
    }

    [Fact]
    public void The_account_list_shows_the_root_admin_discord_and_the_discord_id_ban()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/accounts", ListJson);

        var list = Render<AdminAccounts>();
        list.WaitForAssertion(() => Assert.Contains("samwise", list.Markup, StringComparison.Ordinal));
        Assert.Contains("Discord", list.Find("thead").TextContent, StringComparison.Ordinal);
        Assert.Single(list.FindAll("[data-test=discord-ban]"));

        list.Find("#account-search").Change("sam");
        list.Find("form.admin-filters").Submit();
        list.WaitForAssertion(() => Assert.Equal(2, list.FindAll("[data-test=accounts] tbody tr").Count));
    }

    [Fact]
    public void The_invites_page_lists_unused_first_and_never_shows_a_code_it_did_not_just_make()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/invites", """
            {"items":[
              {"note":"for sam","created_at":"2026-12-01T10:00:00Z","used":true,"used_at":"2026-12-02T10:00:00Z",
               "used_by":{"id":1050,"name":"Powder_Day","deleted":false}},
              {"note":"for jo","created_at":"2026-12-03T10:00:00Z","used":false,"used_at":null,"used_by":null},
              {"note":"old","created_at":"2026-11-20T10:00:00Z","used":true,"used_at":"2026-11-21T10:00:00Z",
               "used_by":{"id":0,"name":"","deleted":true}}]}
            """);

        var page = Render<AdminInvites>();
        page.WaitForAssertion(() => Assert.Equal(3, page.FindAll("[data-test=invites] tbody tr").Count));
        Assert.Equal(["for jo"], page.FindAll("[data-test=unused] tbody tr td:first-child").Select(c => c.TextContent));
        Assert.Equal(["for sam", "old"],
            page.FindAll("[data-test=used] tbody tr td:first-child").Select(c => c.TextContent));
        Assert.Contains("1 unused, 2 used.", page.Find("[data-test=invites]").TextContent, StringComparison.Ordinal);
        Assert.Equal("admin/accounts/1050", page.Find("[data-test=used] tbody a").GetAttribute("href"));
        Assert.Contains("Deleted rider", page.Find("[data-test=used]").TextContent, StringComparison.Ordinal);
        Assert.Single(page.FindAll("[data-test=unused] tbody .hub-btn"));
        Assert.Empty(page.FindAll("[data-test=used] .hub-btn"));
        Assert.Empty(page.FindAll(".hub-code"));
        Assert.True(page.Find("[data-test=make] button[type=submit]").HasAttribute("disabled"));
        page.Find("#invite-note").Input("for kai");
        Assert.False(page.Find("[data-test=make] button[type=submit]").HasAttribute("disabled"));
    }

    // Round WB3c: races and crash reports.

    private const string LiveJson = """
        {"items":[
          {"id":7,"run_key":"r7","port":7001,"state":"racing","started_at":"2026-12-11T10:00:00Z","event":"race",
           "event_name":"Race","format":"","track":{"pack":0,"location":0,"title":"Snow Jam","code":"ara1"},
           "riders":[{"slot":0,"id":1050,"name":"Powder_Day"}],"ai":5,"lobby":null,"board":"race-ara1",
           "ended_by_host":false},
          {"id":8,"run_key":"r8","port":7002,"state":"racing","started_at":"2026-12-11T10:01:00Z","event":"bigair",
           "event_name":"Big Air","format":"jam","track":{"pack":0,"location":9,"title":"Big Air","code":"bae"},
           "riders":[{"slot":0,"id":1060,"name":"Samurai_Jack"}],"ai":0,"lobby":"K7QX2M","board":null,
           "ended_by_host":true}]}
        """;

    [Fact]
    public void Live_races_offer_end_to_staff_with_races_end_only()
    {
        SignIn(1030, "Slope23");
        var races = System.Text.Json.JsonSerializer.Deserialize(LiveJson, HubJson.Default.HubLiveRaceList)!.Items;
        var viewer = Render<LiveRaces>(p => p
            .Add(x => x.Races, races)
            .Add(x => x.Staff, new StaffView(1030, "Slope23", false, Presets.Moderator, Permissions.Moderator)));
        Assert.Equal(2, viewer.FindAll("tbody tr").Count);
        Assert.Empty(viewer.FindAll("tbody .hub-btn"));
        Assert.Contains("Ending", viewer.FindAll("tbody tr")[1].TextContent, StringComparison.Ordinal);
        Assert.Contains("Powder_Day + 5 AI", viewer.FindAll("tbody tr")[0].TextContent, StringComparison.Ordinal);

        var admin = Render<LiveRaces>(p => p
            .Add(x => x.Races, races)
            .Add(x => x.Staff, new StaffView(1002, "Kestrel", true, null, Permissions.Admin)));
        // One End: race 8 is already ending; so no "End all races" for a single endable race.
        Assert.Equal(["End"], admin.FindAll("tbody .hub-btn").Select(b => b.TextContent.Trim()));
        Assert.DoesNotContain("End all events", admin.Markup, StringComparison.Ordinal);
    }

    [Fact]
    public async Task Ending_a_race_goes_through_the_hub_and_the_audit_log()
    {
        SignInFresh(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/races/7/end", """
            {"race":{"id":7,"run_key":"r7","port":7001,"state":"racing","started_at":"2026-12-11T10:00:00Z",
             "event":"race","event_name":"Race","format":"","track":{"pack":0,"location":0,"title":"Snow Jam",
             "code":"ara1"},"riders":[],"ai":5,"lobby":null,"board":null,"ended_by_host":true},"changed":true}
            """);
        var races = System.Text.Json.JsonSerializer.Deserialize(LiveJson, HubJson.Default.HubLiveRaceList)!.Items;
        var changed = 0;
        var cut = Render<LiveRaces>(p => p
            .Add(x => x.Races, races)
            .Add(x => x.Staff, new StaffView(1002, "Kestrel", true, null, Permissions.Admin))
            .Add(x => x.Changed, () => changed++));

        cut.Find("tbody .hub-btn").Click();
        cut.Find("textarea").Input("e2e: stuck race");
        cut.Find("[data-test=confirm]").Click();

        cut.WaitForAssertion(() => Assert.Equal("Event 7 ended", cut.Find(".hub-toast").TextContent.Trim()));
        Assert.Equal(1, changed);
        var row = Assert.Single(await Services.GetRequiredService<AuditStore>().QueryAsync(new AuditQuery(),
            Xunit.TestContext.Current.CancellationToken));
        Assert.Equal(("races.end", "race:7", "ok"), (row.Action, row.Target, row.Result));
        Assert.Contains("Snow Jam", row.Detail, StringComparison.Ordinal);
    }

    [Fact]
    public void The_races_page_lists_recorded_races_with_links_to_their_results()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/races/live", """{"items":[]}""");
        UseHubPath("/i/v1/races", """
            {"items":[
              {"run_key":"20261202-130000 #1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:00Z",
               "outcome":"finished","track":{"pack":0,"location":9,"code":"bae","title":"Big Air","type":"bigair","peak":null},
               "event":"bigair","event_name":"Big Air","format":"jam","from_lobby":true,"humans":3,"ai":0,"heats":2,
               "build":"aaa25bd6","build_label":"0.6.1-alpha","epoch":"alpha","board":"bigair-bae",
               "riders":[{"slot":0,"ai":false,"name":"Zephyr","name_at_time":"Zephyr","deleted":false,"character":1,
                 "character_name":"Mac","place":2,"finished":true,"dnf":false,"auto":false,"time_ms":-1,
                 "score":30000,"match_total":61000},
                 {"slot":1,"ai":false,"name":"Kestrel","name_at_time":"Kestrel","deleted":false,"character":2,
                 "character_name":"Kaori","place":1,"finished":true,"dnf":false,"auto":false,"time_ms":-1,
                 "score":32000,"match_total":64000}]}],
             "next":null}
            """);
        var page = Render<AdminRaces>();
        page.WaitForAssertion(() => Assert.Single(page.FindAll("[data-test=recorded] tbody tr")));
        Assert.Contains("No events right now.", page.Find("[data-test=live]").TextContent, StringComparison.Ordinal);
        var row = page.Find("[data-test=recorded] tbody tr");
        Assert.Equal("admin/events/20261202-130000%20%231", row.QuerySelector("a")!.GetAttribute("href"));
        Assert.Contains("Big Air · Jam · 2 heats", row.TextContent, StringComparison.Ordinal);
        Assert.Contains("Kestrel, Zephyr", row.TextContent, StringComparison.Ordinal);
        Assert.Contains("bigair-bae", row.TextContent, StringComparison.Ordinal);
    }

    [Fact]
    public void A_race_shows_ai_dnf_auto_heats_runs_and_rules()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/races/r1", """
            {"race":{"run_key":"r1","started_at":"2026-12-02T13:00:00Z","ended_at":"2026-12-02T13:04:07Z",
             "outcome":"finished","track":{"pack":0,"location":0,"code":"ara1","title":"Snow Jam","type":"race","peak":null},
             "event":"race","event_name":"Race","format":"","from_lobby":false,"humans":2,"ai":1,"heats":1,
             "build":"aaa25bd6","build_label":"0.6.1-alpha","epoch":"alpha","board":"race-ara1",
             "rules":{"ai":1,"contact":true,"laps":[1,2]},"board_why":"",
             "riders":[
               {"slot":0,"ai":false,"name":"Zephyr2","name_at_time":"Zephyr","deleted":false,"character":1,
                "character_name":"Mac","place":1,"finished":true,"dnf":false,"auto":true,"time_ms":116830,"score":-1,
                "match_total":null,"heats":[],"runs":[{"run_id":54,"heat":0,"value":116830}]},
               {"slot":1,"ai":false,"name":"Deleted rider","name_at_time":"Deleted rider","deleted":true,"character":2,
                "character_name":"Kaori","place":0,"finished":false,"dnf":true,"auto":false,"time_ms":-1,"score":-1,
                "match_total":null,"heats":[],"runs":[]},
               {"slot":2,"ai":true,"name":"AI rider","name_at_time":"AI rider","deleted":false,"character":3,
                "character_name":"Elise","place":2,"finished":true,"dnf":false,"auto":false,"time_ms":118000,
                "score":-1,"match_total":null,"heats":[],"runs":[]}]}}
            """);
        var page = Render<AdminRace>(p => p.Add(x => x.RunKey, "r1"));
        page.WaitForAssertion(() => Assert.Contains("Snow Jam: Race", page.Find("[data-test=race]").TextContent,
            StringComparison.Ordinal));
        Assert.Contains("4:07", page.Find("[data-test=race]").TextContent, StringComparison.Ordinal);
        Assert.Contains("race-ara1 (alpha)", page.Find("[data-test=race]").TextContent, StringComparison.Ordinal);
        var rows = page.FindAll("[data-test=riders] tbody tr");
        Assert.Equal(3, rows.Count);
        Assert.Contains("Zephyr", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("now Zephyr2", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("1:56.83", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("AUTO: the bot rode the finish", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("On the board: run 54", rows[0].TextContent, StringComparison.Ordinal);
        Assert.Contains("AI rider", rows[1].TextContent, StringComparison.Ordinal);
        Assert.Contains("Did not finish", rows[2].TextContent, StringComparison.Ordinal);
        Assert.Contains("Deleted rider", rows[2].TextContent, StringComparison.Ordinal);
        Assert.Equal(["ai", "contact", "laps"], page.FindAll("[data-test=rules] dt").Select(d => d.TextContent));
        Assert.Equal("[1,2]", page.FindAll("[data-test=rules] dd")[2].TextContent);
    }

    [Fact]
    public void A_crash_report_shows_its_text_as_text()
    {
        SignIn(1002, "Kestrel", SiteAuth.AdminRole, SiteAuth.RootRole);
        UseHubPath("/i/v1/crashes", """
            {"items":[{"id":"c1","account_id":1001,"name":"Zephyr","deleted":false,"received_at":"2026-12-02T13:00:00Z",
              "size":4300,"kind":"crash","build":"0.6.1-alpha"}],"next":null}
            """);
        UseHubPath("/i/v1/crashes/c1", """
            {"crash":{"id":"c1","account_id":1001,"name":"Zephyr","deleted":false,"received_at":"2026-12-02T13:00:00Z",
              "size":4300,"kind":"crash","build":"0.6.1-alpha","text":"crash at <script>alert(1)</script>\n  at Fn"}}
            """);
        var list = Render<AdminCrashes>();
        list.WaitForAssertion(() => Assert.Single(list.FindAll("[data-test=crashes] tbody tr")));
        Assert.Equal("admin/crashes/c1", list.Find("[data-test=crashes] tbody a").GetAttribute("href"));
        Assert.Contains("4.2 KB", list.Find("[data-test=crashes] tbody tr").TextContent, StringComparison.Ordinal);

        var one = Render<AdminCrash>(p => p.Add(x => x.Id, "c1"));
        one.WaitForAssertion(() => Assert.NotEmpty(one.FindAll("pre.admin-pre")));
        Assert.Equal("crash at <script>alert(1)</script>\n  at Fn", one.Find("pre.admin-pre").TextContent);
        Assert.Empty(one.FindAll("pre.admin-pre script"));
        Assert.Equal("admin/accounts/1001", one.Find("[data-test=crash] dd a").GetAttribute("href"));
    }

    [Fact]
    public void The_reason_dialog_waits_for_the_typed_confirmation()
    {
        var dialog = Render<ReasonDialog>(p => p
            .Add(d => d.Open, true)
            .Add(d => d.Title, "Delete Powder_Day?")
            .Add(d => d.ConfirmText, "Delete")
            .Add(d => d.Destructive, true)
            .Add(d => d.ConfirmPhrase, "Powder_Day"));
        dialog.Find("textarea").Input("asked to leave");
        Assert.True(dialog.Find("[data-test=confirm]").HasAttribute("disabled"));
        dialog.Find("input").Input("powder_day");
        Assert.True(dialog.Find("[data-test=confirm]").HasAttribute("disabled"));
        dialog.Find("input").Input("Powder_Day");
        Assert.False(dialog.Find("[data-test=confirm]").HasAttribute("disabled"));
    }
}
