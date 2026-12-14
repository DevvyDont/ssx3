// DESIGN.md 8.2 test 1: the log scrub on the shared vectors that host/plat/logfile.c passes too (launcher/build.sh
// scrub), with both platforms' rules.
using System.Text;
using SSX3Plus.Core;

namespace SSX3Plus.Tests;

public sealed class ScrubTests
{
    static IEnumerable<string[]> Vectors() =>
        File.ReadAllLines(Path.Combine(AppContext.BaseDirectory, "scrub_vectors.txt"), Encoding.UTF8)
            .Where(l => l.Length > 0 && l[0] != '#').Select(l => l.Split('\t'));

    [Theory]
    [InlineData(true)]
    [InlineData(false)]
    public void TheSharedVectorsPass(bool windows)
    {
        var scrub = new LogScrub(windows);
        int lines = 0;
        foreach (var f in Vectors()) {
            if (f[0] == "needle") {
                scrub.Add(f[1], f[2]);
            } else {
                Assert.Equal("line", f[0]);
                Assert.Equal(windows ? f[2] : f[3], scrub.Apply(f[1]));
                lines++;
            }
        }
        Assert.True(lines >= 10);
    }

    [Fact]
    public void TheLogFileHoldsOnlyScrubbedLines()
    {
        var dir = Directory.CreateTempSubdirectory("ssx3plus-log-").FullName;
        try {
            var scrub = new LogScrub(true);
            scrub.Add(@"C:\Users\Alice", "%USERPROFILE%");
            string path;
            using (var log = LauncherLog.Open(dir, scrub, new DateTime(2026, 12, 14, 12, 0, 0))) {
                path = log.Path!;
                log.Line(@"install c:/users/alice/Games/SSX3");
                log.Line("two\nlines");
            }
            Assert.Equal("launcher-20261214-120000.log", Path.GetFileName(path));
            var text = File.ReadAllText(path);
            Assert.Contains(@"install %USERPROFILE%/Games/SSX3", text);
            Assert.DoesNotContain("alice", text, StringComparison.OrdinalIgnoreCase);
            Assert.Contains("two | lines", text);
        } finally {
            Directory.Delete(dir, true);
        }
    }

    [Fact]
    public void FiveLogsAreKeptAndASameSecondStartGetsItsOwnFile()
    {
        var dir = Directory.CreateTempSubdirectory("ssx3plus-logs-").FullName;
        try {
            for (int d = 1; d <= 7; d++)
                File.WriteAllText(Path.Combine(dir, $"launcher-2026120{d}-100000.log"), "old");
            File.WriteAllText(Path.Combine(dir, "ssx3-20261201-100000.log"), "the game's");
            var t = new DateTime(2026, 12, 14, 12, 0, 0);
            using (var a = LauncherLog.Open(dir, new LogScrub(false), t))
            using (var b = LauncherLog.Open(dir, new LogScrub(false), t)) {
                Assert.EndsWith("launcher-20261214-120000-1.log", b.Path);
            }
            var left = Directory.GetFiles(dir, "launcher-*.log").Select(Path.GetFileName).Order().ToArray();
            // each opening prunes to 4, then adds its own: 5 kept
            Assert.Equal(["launcher-20261205-100000.log", "launcher-20261206-100000.log",
                          "launcher-20261207-100000.log", "launcher-20261214-120000-1.log",
                          "launcher-20261214-120000.log"], left);
            Assert.True(File.Exists(Path.Combine(dir, "ssx3-20261201-100000.log")));   // the game's logs stay
            LauncherLog.Prune(dir);
            Assert.Equal(LauncherLog.Keep - 1, Directory.GetFiles(dir, "launcher-*.log").Length);
        } finally {
            Directory.Delete(dir, true);
        }
    }
}
