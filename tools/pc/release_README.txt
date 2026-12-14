SSX3+ - online alpha {VERSION}: the game's guide
==============================================
Version {ID}: the game shows it as "{LABEL}" in the bottom-right corner of every screen.

1. What this is
---------------
SSX3+: a private test of SSX 3 running natively on Windows, with online races for up to six people on our own
server. It is an early build: expect bugs, and please tell us about them (section 11). This release is for you only:
please do not share it or post it anywhere. It contains no game data, and it never copies any.

2. What you need
----------------
- Windows 10 or 11 (64-bit) and a graphics card with DirectX 11.
- A controller (Xbox, PlayStation or Switch) or the keyboard.
- A Discord account (for signing in).
- Your own SSX 3 disc for North America (USA, NTSC-U), as an uncompressed .iso file (section 3). Other regions, and
  compressed images (.chd, .cso, .gz, .7z, .zip), are not accepted.
- No ports to open: the game only talks to the alpha's server.

3. Making the .iso from your own disc
-------------------------------------
Put your SSX 3 disc in a DVD drive and save it as an image file with a disc-imaging program (for example ImgBurn's
"Create image file from disc" mode, saving as .iso). The file is about 3 GB. If you already have a compressed image
for an emulator, make an uncompressed .iso from it with the tool that compressed it (chdman for a .chd, maxcso for a
.cso). Keep the .iso anywhere; a path with plain letters is best (C:\Games\SSX3.iso, for example).

4. Install
----------
Since 0.8.0 the SSX3+ Launcher installs and updates SSX 3: this folder is game\<version>\ inside the launcher's
folder, and SSX3Plus.exe there starts the game (the launcher's README.txt, beside SSX3Plus.exe, says how to install
it and how to move from 0.7.x). ssx3.exe in this folder also runs on its own. The programs are not signed, so Windows
SmartScreen may say "Windows protected your PC": click "More info", then "Run anyway".

5. First run: pick your .iso
----------------------------
The first start asks for your disc image: click OK, then choose your .iso. The check takes a few seconds, then it says
"Disc OK". The game reads its data from the .iso at every start; nothing is copied. The path is kept in
%APPDATA%\SSX3\disc.ini: delete that file to choose another image. If the image is refused, the message says why:
not a PS2 DVD image, another region's disc, another revision of the game (please send us the sha1 it shows), a
compressed image, or an incomplete file.

6. Controls
-----------
                       Controller (by position)         Keyboard
  Turn                 left stick / D-pad               A D W S / arrow keys
  Jump (menus: OK)     south button (Xbox A, PS Cross)  K, Space
  Boost / tweak        west button (Xbox X, PS Square)  J
  Hand plant           east button (Xbox B, PS Circle)  L
  Back (menus)         north button (Xbox Y, PS Tri.)   I, Esc, Backspace
  Grab / punch         shoulder buttons                 U / O
  Grab board           triggers                         Y / P
  Board press          right stick                      F H T G
  Pause                Start                            Enter
  Reset                Back / Share                     Tab
The game's Controller Settings (in Options) set what each button does; Graphics Options are there too.

7. Sign in
----------
On the main menu choose Online, then "Sign in with Discord". Your browser opens the alpha's page; Discord asks you to
share your user name with it (nothing else). The first time, enter the invite code you got from us. Back in the game,
pick a rider name (3 to 12 characters). Next time the game signs you in by itself.

8. Play
-------
- Quick Match: Race, or Slopestyle / Big Air as a Jam (everyone at once) or a Showoff (one against one). AI riders
  fill the empty places after 60 seconds.
- Lobbies: create one and post its code in the testers' channel, or join one with a code.
- Alpha nights: we announce times in the channel, so that enough people are on at once.
- The Riders menu sets which riders you like to play (1-6) and their looks.

9. Track Packs: the courses of SSX Tricky and SSX (2000)
---------------------------------------------------------
New in 0.7.0. If you also own SSX Tricky or the first SSX, the game turns their courses into SSX 3 courses on your
PC, from your own discs: 11 from SSX Tricky, 9 from SSX (2000). Ride them under Track Packs, the row below Peak 1 on
the Select Peak screen: Race, Slopestyle and Free Ride.
- The discs: SSX Tricky for North America (SLUS-20326) as an .iso; SSX (2000) for North America (SLUS-20095) as a
  .bin with its .cue, or an .iso. Make them as in section 3 (SSX (2000) is a CD: save it as .bin and .cue). Other
  regions and compressed images are not accepted.
- Easiest: put the images in your SSX 3 .iso's folder, or in a folder inside it. Track Packs then finds them by
  itself: open the Tricky or SSX 2000 tab and press X on "Add from disc". Otherwise press X on "Choose disc..." and
  pick the image.
- Converting takes a few minutes and needs about 400 MB (Tricky) or 210 MB (SSX 2000) of disk. The menus keep
  working meanwhile; X on the "Adding 3/11" row cancels, and the courses already done stay. They appear in the list
  as soon as they are done, with no restart.
- The courses stay on your PC, in %LOCALAPPDATA%\SSX3\TrackPacks. They are never uploaded, and please never share
  them: they are made from your disc. The images' paths are kept in %APPDATA%\SSX3\disc.ini.
- After a game update a pack may show "Update courses": press X and it converts again from the same image. If you
  moved the image, the game asks for it again.
- "Remove courses" (press X twice) deletes a pack's courses from your PC. Your disc images stay.
- If a course fails, the message names it and the converter's log (in %LOCALAPPDATA%\SSX3\TrackPacks): attach that
  log to your bug report.

10. Known issues
----------------
- Other players' shadows, effects, trails and name tags can jitter, and their tricks start a little late.
- Rider shadows, the screen tint, fog and lens flares are not drawn yet.
- The lobby screen is laid out for wide screens; at 4:3 it is cramped.
- Your rider name cannot be changed in Profile yet.
- If a race's server crashes, its riders get no result for that race.

11. Reporting bugs and crashes
------------------------------
Post in the testers' channel, with: the version ("{LABEL}", in the bottom-right corner of every screen), the time,
the mode and course, what happened, the race id from the results screen if there was one, and a clip if you have
one. Screenshots and clips are welcome: keep the corner in them. Never post files from your disc or the game's folder.
If the game says "Update needed", your version is not the one the server takes: close the game and start the
launcher again (or its Settings > Updates > Check now); it downloads the new version. Your settings, saves and
sign-in stay in %APPDATA%\SSX3.
Every run writes its log to %LOCALAPPDATA%\SSX3\logs (paste that in Explorer's address bar; the newest 5 runs are
kept, one ssx3-<date>-<time>.log each). Your Windows user name and the .iso's path are removed from it. Attach the
run's log to a bug report.
If the game crashes, it writes a crash report in %LOCALAPPDATA%\SSX3\crashes (beside ssx3.exe when it was not
started by the launcher): ssx3.crash-<date>-<time>.txt, text only (the build, the error, the call stack and the last
200 lines of the log, with your Windows user name and the .iso's path removed). Post it in the testers' channel. The memory dump beside it (the .dmp) stays on your PC unless we ask you
for it.

12. What is stored about you
----------------------------
On the alpha's server: your Discord id and user name (as seen at sign-in), your rider name, Riders list and looks, the
invite you used, race results, network addresses in the logs for 14 days, and the crash texts you chose to send, for
30 days. Never your email, real name, password or payment details. Ask us in the channel to delete your account.
On your PC: the game's logs (%LOCALAPPDATA%\SSX3\logs, the newest 5 runs) and the Track Packs you converted
(%LOCALAPPDATA%\SSX3\TrackPacks); nothing is sent unless you post it.

13. Uninstall
-------------
Delete the launcher's folder (the one with SSX3Plus.exe; this game folder is inside it), %APPDATA%\SSX3 (settings,
saves, the sign-in and disc.ini) and %LOCALAPPDATA%\SSX3 (the logs and the Track Packs).
