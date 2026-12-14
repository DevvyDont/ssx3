// What the home screen knows about the install (DESIGN.md 8.2 item 5): state.txt names the current game,
// game\<id>\release.txt its label and converter, and game\<id>\ssx3.exe must be there. L1c seeds and switches
// state.txt; in L1a the tests' fixture writes it.
namespace SSX3Plus.Core;

/// <summary>The install's readiness.</summary>
public enum InstallStatus { Ready, NotInstalled, StateMalformed, GameMissing, ReleaseMalformed }

/// <summary>The installed game as read at the start.</summary>
public sealed record Installed(InstallStatus Status, InstallState? State, ReleaseInfo? Release, string? Exe,
                               string Problem)
{
    /// <summary>The version's label for the screens: release.txt's, else the id, else a dash.</summary>
    public string Label => Release?.Label ?? State?.Game ?? "-";

    public static Installed Read(InstallLayout layout)
    {
        InstallState? st;
        try {
            st = InstallState.Read(layout.StatePath);
        } catch (MalformedFileException e) {
            return new(InstallStatus.StateMalformed, null, null, null, "launcher\\state.txt: " + e.Message);
        }
        if (st is null)
            return new(InstallStatus.NotInstalled, null, null, null, "launcher\\state.txt is missing");
        var exe = layout.GameExe(st.Game);
        if (!File.Exists(exe))
            return new(InstallStatus.GameMissing, st, null, null, $"game\\{st.Game}\\ssx3.exe is missing");
        ReleaseInfo? rel;
        try {
            rel = ReleaseInfo.Read(layout.ReleasePath(st.Game));
        } catch (MalformedFileException e) {
            return new(InstallStatus.ReleaseMalformed, st, null, exe, "release.txt: " + e.Message);
        }
        if (rel is null)
            return new(InstallStatus.ReleaseMalformed, st, null, exe, $"game\\{st.Game}\\release.txt is missing");
        if (rel.Id != st.Game)
            return new(InstallStatus.ReleaseMalformed, st, rel, exe, $"release.txt names {rel.Id}, not {st.Game}");
        return new(InstallStatus.Ready, st, rel, exe, "");
    }
}
