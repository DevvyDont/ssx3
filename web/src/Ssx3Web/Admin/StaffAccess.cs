using System.Security.Claims;
using Ssx3Web.Account;
using Ssx3Web.Data;

namespace Ssx3Web.Admin;

/// <summary>
/// What a signed-in user may do in the admin panel, as web.db says now. The root admin has every permission and alone
/// manages staff; anyone else has their staff entry's permissions, or none. <see cref="NeedsTwoFactor"/> (round WB9):
/// staff whose sign-in had no Discord two-factor; they have no access until they sign in again with it.
/// </summary>
public sealed record StaffView(long? AccountId, string Name, bool IsRoot, string? Preset,
    IReadOnlySet<string> Permissions, bool NeedsTwoFactor = false)
{
    /// <summary>Not signed in.</summary>
    public static readonly StaffView None = new(null, "", false, null, new HashSet<string>());

    /// <summary>May open the admin panel at all.</summary>
    public bool IsStaff => AccountId is not null && (IsRoot || Permissions.Count > 0);

    /// <summary>May use <paramref name="permission"/>.</summary>
    public bool Can(string permission) => IsStaff && (IsRoot || Permissions.Contains(permission));

    /// <summary>May add, change and remove staff: the root admin only.</summary>
    public bool CanManageStaff => AccountId is not null && IsRoot;

    /// <summary>The role's label: Root admin, Admin, Moderator, Custom, or empty.</summary>
    public string RoleLabel => IsRoot ? "Root admin" : Preset is { } preset ? Presets.Label(preset) : "";
}

/// <summary>
/// Round WB3 (WEB.md 3.7): reads a user's <see cref="StaffView"/> from web.db at each call, never from the cookie,
/// so a removed or changed staff member's access changes at once. The root admin comes from the cookie's root role,
/// set at sign-in from the box's configuration (3.6); the cookie is encrypted and signed, so it can't be forged.
/// Round WB9 (Q-WEB15, ASVS V4.3.1): staff, the root admin included, need Discord two-factor on the sign-in (its
/// cookie's <see cref="SiteAuth.TwoFactorClaim"/>); without it the view has no access and says why.
/// </summary>
public sealed class StaffAccess(StaffStore store)
{
    /// <summary>The user's access now.</summary>
    public async Task<StaffView> GetAsync(ClaimsPrincipal user, CancellationToken cancel = default)
    {
        if (user.AccountId() is not { } id)
        {
            return StaffView.None;
        }
        var name = user.Identity?.Name ?? "";
        var none = StaffView.None with { AccountId = id, Name = name };
        if (user.IsInRole(SiteAuth.RootRole))
        {
            return user.HasTwoFactor() ? new StaffView(id, name, true, null, Permissions.Admin)
                : none with { NeedsTwoFactor = true };
        }
        var entry = await store.GetAsync(id, cancel);
        return entry is null ? none
            : user.HasTwoFactor() ? new StaffView(id, name, false, entry.Preset, entry.Permissions)
            : none with { NeedsTwoFactor = entry.Permissions.Count > 0 };
    }
}
