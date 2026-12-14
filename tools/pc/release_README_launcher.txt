SSX3+ - online alpha {VERSION}, with the SSX3+ Launcher {LAUNCHER}
==================================================================
Version {ID}: the game shows it as "{LABEL}" in the bottom-right corner of every screen.

1. Start here
-------------
Unzip the whole zip into a folder of your own, outside Program Files (C:\Games\SSX3, for example), and run
SSX3Plus.exe, the SSX3+ Launcher. It starts the game, and from now on it updates the game and itself: you do not
download new zips any more. The program is not signed, so Windows SmartScreen may say "Windows protected your PC":
click "More info", then "Run anyway". If your antivirus doubts a new program, compare the zip's SHA-256 with the one
on the download page.

The game itself is in game\{ID}\: its guide is game\{ID}\README.txt (your disc image, the controls, signing in,
Track Packs, reporting bugs). Your settings, saves, sign-in and disc images' paths stay in %APPDATA%\SSX3, the Track
Packs and logs in %LOCALAPPDATA%\SSX3, as before.

2. Updates
----------
The launcher checks for updates when it starts. Each update is signed by us and every file is checked before it is
used; an update that fails leaves the installed version as it was. To download updates, link the launcher to your
account once on the website when it asks (it shows a code; you approve it where you are signed in).

3. If SSX3Plus.exe is missing
-----------------------------
If your antivirus removed it, or a launcher update was cut off, run launcher\old-<n>\SSX3Plus.exe if that folder
exists (it puts itself back), or start the game directly with game\{ID}\ssx3.exe. Downloading the zip again from the
website and unzipping it over this folder repairs the install. In Windows Security, Protection history names the file
and the detection: please send us both.

4. Uninstall
------------
Delete this folder, %APPDATA%\SSX3 (settings, saves, the sign-in and disc.ini) and %LOCALAPPDATA%\SSX3 (the logs and
the Track Packs). Nothing else is installed: no registry entries, no services, nothing that starts with Windows.

The launcher's own licences are in launcher\licenses\; the game's in game\{ID}\licenses\.
