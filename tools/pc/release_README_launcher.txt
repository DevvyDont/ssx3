SSX3+ - online alpha {VERSION}, with the SSX3+ Launcher {LAUNCHER}
==================================================================
Version {ID}: the game shows it as "{LABEL}" in the bottom-right corner of every screen.

SSX3+ is SSX 3 running natively on Windows, with online events for up to six riders on our own server. This zip is
for you only: please do not share it or post it anywhere. It contains no game data and never copies any: the game
reads your own SSX 3 disc image every time it starts.

1. Start here
-------------
Unzip the whole zip into a new folder of your own, outside Program Files (C:\Games\SSX3Plus, for example), and run
SSX3Plus.exe, the SSX3+ Launcher. SIGN IN (with Discord) to play online, then press PLAY; PLAY OFFLINE works without
signing in. From now on the launcher updates the game and itself: there are no more zips to download.
The first time, SSX 3 asks for your SSX 3 (USA) disc image (.iso), or choose it in the launcher: the cog at the top
right, then Games. How to make one from your own disc, and the rest of the game's guide (controls, Track Packs), is
in game\{ID}\README.txt.
The program is not signed, so Windows SmartScreen may say "Windows protected your PC": click "More info", then "Run
anyway". If your antivirus doubts a new program, compare the zip's SHA-256 with the one on the download page.

2. Coming from an earlier launcher (1.1.x or 0.7.x)
--------------------------------------------------
Launchers up to 1.1.2 can't update themselves to this one: their Updates say "The update failed" (format 2). Unzip
this zip into a new folder (section 1), then delete the old folder: nothing in it is needed any more. Your settings,
saves and disc images' paths stay in %APPDATA%\SSX3, the Track Packs and logs in %LOCALAPPDATA%\SSX3, and this
version uses them. Sign in once more in the launcher: the sign-in is now kept in Windows Credential Manager
(section 5), and the old sign-in file is deleted unread. Link this PC again if the launcher asks (section 3).

3. Link this PC (once, for updates)
-----------------------------------
Updates download only to a PC linked to your account. When an update is waiting, the launcher's Home shows "Link
this PC": it shows a code, and its button opens the website's Link a PC page. Sign in there with Discord, check that
the page shows the same code, and press Link. The link can only download SSX3+ releases; PLAY works without it.
To unlink: Settings > Updates in the launcher, or Linked PCs on your account page on the website.

4. Updates
----------
The launcher checks for updates when it starts (Settings > Updates: Check now). Each update is signed by us and
every file is checked before it is used; an update that fails leaves the installed version as it was. A game update
installs while SSX 3 is closed; a launcher update replaces the launcher, which then restarts by itself. Settings >
Updates also has Verify files (it checks every installed file) and Install from a file (a zip from the website, with
no internet on this PC).
If SSX 3 says "Update needed", close it, then start the launcher again (or Settings > Updates > Check now): it
fetches the new version.

5. What is where
----------------
This folder        SSX3Plus.exe, launcher\ (bin\: the launcher's own files; its state and licences), game\{ID}\
                   (the game, with its own guide README.txt and licences), downloads\ (unfinished downloads)
%APPDATA%\SSX3     the game's settings, saves (mc0) and disc.ini; launcher\ (the launcher's settings and this PC's
                   download key)
Credential Manager the game's sign-in: "SSX3+ online sign-in ..." in Control Panel > Credential Manager > Windows
                   Credentials
%LOCALAPPDATA%\SSX3   the Track Packs, logs\ (the game's and the launcher's logs, the newest 5 of each), crashes\
Paste a folder's name (%LOCALAPPDATA%\SSX3, for example) into Explorer's address bar to open it.

6. If Windows warns, or a file is missing
-----------------------------------------
- If Windows Security (or another antivirus) removes or blocks a file, Windows Security > Virus & threat protection
  > Protection history names the file and the detection. Please send us both, and the "Security intelligence
  version" under Virus & threat protection updates. The launcher never downloads a removed file again by itself:
  its "Repair" downloads the release's files once.
- If SSX3Plus.exe itself is missing (removed by an antivirus, or a launcher update was cut off): run
  launcher\bin\SSX3Plus.exe (it puts a cut update back), or start the game directly with game\{ID}\ssx3.exe.
  Downloading the zip again from the website and unzipping it over this folder repairs the install; your data is
  not in this folder.

7. Reporting bugs and crashes
-----------------------------
Post in the testers' channel, as game\{ID}\README.txt section 11 says: the version ("{LABEL}"), what happened, and
the run's log from %LOCALAPPDATA%\SSX3\logs (ssx3-<date>-<time>.log; for a launcher problem, its
launcher-<date>-<time>.log). If SSX 3 crashes, the launcher says so; the crash report (text only) is in
%LOCALAPPDATA%\SSX3\crashes. Your Windows user name and the disc image's path are removed from logs and reports.

8. Uninstall
------------
Sign out in SSX 3's online menu (it removes the sign-in from Windows Credential Manager), then delete this folder,
%APPDATA%\SSX3 (settings, saves, disc.ini and the launcher's settings) and %LOCALAPPDATA%\SSX3 (the logs, crash
reports and Track Packs). Nothing else is installed: no registry entries, no services, nothing that starts with
Windows. To unlink this PC first: section 3.

The launcher's own licences are in launcher\licenses\; the game's in game\{ID}\licenses\.
