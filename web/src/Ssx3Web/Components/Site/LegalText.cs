namespace Ssx3Web.Components.Site;

/// <summary>
/// Round WB9 (Q-WEB14): who runs the site and how to reach them, for the legal pages. Both come from the box's
/// configuration (<c>Site:Operator</c>, <c>Site:Contact</c>; web.env's <c>WEB_OPERATOR</c> and <c>WEB_CONTACT</c>),
/// never from git, so they change without a release; a site without them names "the alpha's team".
/// </summary>
public static class LegalText
{
    /// <summary>The longest value shown.</summary>
    private const int Longest = 80;

    /// <summary>Who runs the site ("@name"), or "the alpha's team".</summary>
    public static string Operator(IConfiguration configuration) => Value(configuration["Site:Operator"]) ?? "the alpha's team";

    /// <summary>How to reach them ("name on Discord"), or "the alpha's team on Discord".</summary>
    public static string Contact(IConfiguration configuration) =>
        Value(configuration["Site:Contact"]) ?? "the alpha's team on Discord";

    private static string? Value(string? value) =>
        value?.Trim() is { Length: > 0 and <= Longest } v && !v.Any(char.IsControl) ? v : null;
}
