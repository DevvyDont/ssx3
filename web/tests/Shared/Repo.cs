namespace Ssx3Web.TestSupport;

/// <summary>Round WB1: the fork's folders, found from the tests' own location (contract and e2e tests).</summary>
internal static class Repo
{
    private static readonly Lazy<string> root = new(() =>
    {
        for (var dir = new DirectoryInfo(AppContext.BaseDirectory); dir is not null; dir = dir.Parent)
        {
            if (File.Exists(Path.Combine(dir.FullName, "tools", "online", "hub_stub.py"))
                && Directory.Exists(Path.Combine(dir.FullName, "web")))
            {
                return dir.FullName;
            }
        }
        throw new InvalidOperationException("the fork's root (tools/online/hub_stub.py) is not above the tests");
    });

    /// <summary>The fork's root.</summary>
    internal static string Root => root.Value;

    /// <summary>The fork's web/ folder.</summary>
    internal static string Web => Path.Combine(Root, "web");

    /// <summary>The hub.</summary>
    internal static string HubStub => Path.Combine(Root, "tools", "online", "hub_stub.py");
}
