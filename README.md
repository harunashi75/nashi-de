# Nashi OS

[![CI](https://github.com/harunashi75/nashi-de/actions/workflows/ci.yml/badge.svg)](https://github.com/harunashi75/nashi-de/actions/workflows/ci.yml)

A desktop environment and a small suite of apps for Linux, built on Qt 6,
KDE Frameworks 6 and KWin. It runs on Wayland **without the Plasma desktop**,
and comes with a live ISO and an installer for Arch Linux.

Nashi is a personal project: one person, one test laptop. It works and it is
used every day, but expect rough edges. Open an issue if you hit one.

Current version: **0.4.3.2** — see [CHANGELOG.md](CHANGELOG.md).

![The Nashi desktop at rest: the time, the date and the next appointment](docs/screenshots/desktop.png)

## What is in it

**Nashi DE**, the desktop, is **Calme**: a minimalist desktop where almost
nothing is on screen.

- **At rest**, the time, the date and one line for what matters now (a
  notification, or the next appointment);
- **at work**, your windows, and the time small in the bottom corner. Touch the top edge with the pointer to see
  the time, what is waiting and the state of the computer;
- **one line to ask**, always there: open apps, search files, calculate or just
  ask: "volume 30", "agenda", "page 3", "note: buy coffee", "close everything
  except Firefox". "apps" lists the applications, "notifications" what is
  waiting, "background" the apps in the background, "clipboard" what was
  copied. "open the folder projects", "open my projects folder in the
  terminal", "pause the video" work too, and while the line is empty a pale
  example shows what else can be asked. "undo" takes back the last change, and
  anything sensitive (shutting down, closing apps) asks first;
- **Airi**, a small local assistant in English and French, is a light in that
  line: it breathes, grows when you write and turns warm when something is
  waiting. No language model and nothing sent online;
- **activities instead of workspaces**: "new activity Thesis" starts one, and
  what you open belongs to it. "put away" closes its windows and keeps them;
  "resume activity Thesis" (or just typing "thes") brings everything back:
  Nashi apps with what they were showing (files, the folder in Places), the
  terminal in its folder, other apps relaunched. The rest screen offers to pick up where you left off,
  even after a session ended in the middle;
- **exactly where you left it**: a PDF reopens at its page, a film or a
  recording of three minutes or more at its position, a text file in the
  Editor with the same cursor, selection and scroll, whether or not an
  activity is involved. These places stay in a small file only you can read;
- **a memory of your work**: "what was I doing tuesday afternoon", "my day
  yesterday", "find again the pdf from tuesday". Nashi remembers activities,
  files and folders opened in its apps, web pages, other apps and downloads,
  with when; each line reopens what it shows. Never window titles,
  notification text or what you type; it stays on the computer, is erased
  after 90 days, pauses with "don't remember anything" and forgets with
  "forget the last hour";
- **objects and verbs**: "this" is what you have in front of you — the file
  open in the window you just used, else what you just
  downloaded or copied. Typing "this" shows it and only the verbs that fit:
  "compress this", "send this to lea@example.com", "print this", "rename this
  to budget" (the extension stays), "move this to Documents", "where is this",
  "note this", "trash this" (after a yes). Renaming, moving and the trash undo
  with "undo";
- **a trust journal**: "what did you do?" opens what was done for you
  today — when, by whom (Airi, another program, or Core refusing it) and
  why ("you asked for it", "you allowed it"), each line undoable when it
  can be. "what did you do yesterday" goes back; it stays on the computer
  and forgets after 30 days. What you adjust yourself is not in it;
- **a control only while you need it**, generated rather than drawn: each
  part of the system declares what it can adjust — a level, a switch, a
  choice, a list — and the desktop draws it in the middle of the screen, then
  lets it fade. "sound" gives the volume, the output and the microphone;
  "bluetooth" the switch and the devices; "wifi" the networks; "theme" night,
  day or by the hour and the accent colour; "notifications", "night light",
  "player" likewise. Volume, brightness and microphone keys open theirs;
  dragging a level is undone at once with "undo";
- **Nashi Spatial** (on by default, can be turned off in Settings › Windows): windows become
  surfaces that the desktop lays out on its own — one in focus, several side by
  side, the rest asleep — without title bars, and you can ask for a layout in
  the line ("put the terminal on the right"). "Hibernate the terminal" closes
  it and keeps what it showed; "bring the terminal back" reopens it as it was
  (Nashi apps);
- **Airi, calm and alive, around the desktop**: a small breathing light with
  two eyes wakes up with the boot screen, greets you at login (on top of
  `greetd`), sleeps on the lock screen above the time and the "while you were
  away" summary, sulks at a wrong password and smiles when you get in, then
  goes down to become the light of the line. The first-launch welcome is four
  of her sentences;
- an Alt+Tab switcher and touchpad gestures.

**Airi and Core, in short.** Airi is Nashi's assistant: she is the part that
listens. She reads what you write or say ("lower the volume, I'm on a call"),
works out what you mean and turns it into a precise request. She is a small
local assistant built on rules and dictionaries, not a language model, and she
sends nothing online. **Nashi Core** is the engine that acts: it checks the
request, asks you first when it is sensitive, does it, and writes it in the
journal. Airi never touches the system herself; everything she wants done goes
through Core, exactly like a request from the line or from another program. So
you can read Airi as the understanding and Core as the doing, and neither is
useful without the other.

Under the line, **Nashi Core** knows what the system can do: the line, Airi and
other programs ask it over D-Bus (`org.nashi.Core`). Except for harmless requests
such as the volume, a program that asks for something gets a prompt on the
desktop (deny, allow once, always allow), and the answers are kept in Settings › Permissions.

These permissions cover requests made to Nashi Core. They are not a sandbox: a
program running in your session has your rights, so it can act without asking
Nashi (power off with `systemctl`, stop your programs, read your files, or edit
the file where the permissions are kept). Only install programs you trust.

KWin scripts and a KWin effect bridge the shell to the compositor.

<p>
  <img src="docs/screenshots/askbar.png" width="49%" alt="The line answering &quot;volume 30&quot;">
  <img src="docs/screenshots/ephemeral.png" width="49%" alt="The theme control, shown only while it is needed">
</p>

**Apps**, all written for Nashi (no KDE or GNOME app is wrapped), in the same
calm style as the desktop: a large title, one sentence that says where you are,
then rows; their verbs show on hover.

| App | What it does |
|---|---|
| Places | Files, archives, USB keys and disks in one app: browse and filter by typing, trash, SMB and SFTP shares; enter an archive like a folder, compress and extract; mount, eject, check, format and partition disks; write an ISO to a key; folders sized by how often you go there, images and documents shown by their face, or a plain list |
| Terminal | Tabs, built on libvterm |
| Settings | Appearance, displays, network, Bluetooth, sound, printers, accounts, permissions, updates |
| Reader | Photos, PDF, films and music in one app: it shows, it doesn't create |
| Calendar, Notes | Everyday tools, also reachable from the line ("note: buy coffee", "agenda"); Calendar imports `.ics` files |
| Editor | A code editor with a project panel |
| Torrent | Download magnet links and torrent files |
| Store | Software from Flathub, Arch and, flagged as unchecked, the AUR; install, remove and update from its window or from the line ("install krita", "update my apps") |
| Airi | A local assistant behind the line, in English and French; no language model, nothing sent online |
| Install | Installs Nashi OS on a disk, from the live key, with Airi as a guide |

Web pages open in your default browser: the line understands "open youtube" or
"search Qt 6 on the web", and the session gives Firefox a matching Calme style
(a profile that has its own `userChrome.css` is left alone).

Documents, spreadsheets and presentations open in LibreOffice, with Calme defaults:
the menus and a single toolbar, no rulers, no sidebar, the desktop's colors by day and
by night. "new page letter to Paul" or "new table budget" in the line creates the file
in Documents and opens it. Anything you change in LibreOffice's own settings wins.

Some tools no longer need a window and live in the line:

- **calculations**: "12 × 4.5", Enter copies the result;
- **the machine**, which replaces the system monitor: "cpu" or "the machine"
  give one word for the whole computer, then a line per resource, each
  opening its detail: "processor", "memory", "gpu", "disk activity",
  "traffic" and "processes", where a click stops a program after a
  confirmation. Measured only while it is shown;
- **screenshots**: "capture", or the Print keys; the image is copied and kept
  in Pictures.

Nashi is translated to English and French; the language follows the system.
To translate it into your language, or to teach Airi to understand it, see
[docs/TRANSLATING.md](docs/TRANSLATING.md). When Airi does not understand a
sentence she asks what you meant and remembers it, in any language.

<p>
  <img src="docs/screenshots/places.png" width="49%" alt="Places">
  <img src="docs/screenshots/terminal.png" width="49%" alt="Terminal">
</p>
<p>
  <img src="docs/screenshots/settings.png" width="49%" alt="Settings">
  <img src="docs/screenshots/calendar.png" width="49%" alt="Calendar">
</p>
<p>
  <img src="docs/screenshots/reader.png" width="49%" alt="Reader">
</p>
<p>
  <img src="docs/screenshots/notes.png" width="49%" alt="Notes">
  <img src="docs/screenshots/editor.png" width="49%" alt="Editor">
</p>

## Try it

### Live ISO and installer

There is no download yet. Build the ISO on an Arch Linux machine with
[`archiso`](https://wiki.archlinux.org/title/Archiso) installed:

    packaging/build-iso.sh

It builds the `nashi-de-git`, `nashi-install-git` and `nashi-greeter-git`
packages, a local pacman repository `[nashi]`, then the ISO in `packaging/out/iso`. It asks for
`sudo` for the last step.

Write the ISO to a USB key, boot the computer from it in **UEFI** mode, and
use the Install app that opens on its own, or pick "try it first" there and
come back later by typing "install" in the desktop line. The installer:

- installs on a **whole disk**, or **next to another system** on a GPT disk: in
  its free space or in place of one partition. Windows (or another Linux) stays
  in the systemd-boot menu. Shrinking a partition is not offered: shrink
  Windows from its Disk Management first;
- uses ext4 with systemd-boot, optionally encrypted with LUKS2 (a passphrase
  asked at every startup);
- also has **manual partitioning**: create, delete or format (ext4) partitions
  and choose `/`, `/home` and the EFI partition. An existing EFI partition is
  never formatted, and an existing ext4/xfs `/home` only if you ask. No resizing;
- draws the disk before and after, so you see what is kept and what is erased;
- copies the live system, so it works offline. Connected (cable or Wi-Fi), it
  can also update the system while installing, and keeps the Wi-Fi network;
- asks for the language, keyboard, network, disk, time zone and your account.

Everything the installer does is previewed in the final summary before
anything is written. Secure Boot must be off.

**UEFI only.** The live key also starts on BIOS computers, so you can try
Nashi OS there, but the installer says on its first page that it needs a
UEFI start, and how to get one.

**NVIDIA cards** work with the free driver (nouveau, in the kernel and
Mesa). The NVIDIA driver is not set up by Nashi OS: as on Arch Linux, install
it yourself following the
[Arch wiki](https://wiki.archlinux.org/title/NVIDIA).

<img src="docs/screenshots/installer.png" width="60%" alt="Installer">

### On an existing Arch system

The packages are signed. First add the Nashi key to pacman's keyring:

    curl -LO https://github.com/harunashi75/nashi-de/releases/download/repo/nashi.gpg
    sudo pacman-key --add nashi.gpg
    sudo pacman-key --lsign-key C828025101EF1FD32D3DEDDC7F540ACFCAA9238C

Then add the `[nashi]` repository at the end of `/etc/pacman.conf`:

    [nashi]
    SigLevel = Required DatabaseRequired
    Server = https://github.com/harunashi75/nashi-de/releases/download/repo

Then run `sudo pacman -Syu nashi-de-git` and pick **Nashi DE** in the session
list of your login screen. Later updates come with `sudo pacman -Syu`.

To also use the Nashi login screen in place of your current one:

    sudo pacman -S nashi-greeter-git
    sudo systemctl enable --force nashi-login

KWallet is unlocked at login when `kwallet-pam` is installed and the wallet
has the same password as the account (not with automatic login).

The packages are built, signed and published by GitHub Actions on every
push to `main`. The `nashi-keyring` package keeps the key up to date
(`packaging/keyring`).

### From source

The full list of dependencies, required and optional, is in
[DEPENDANCES.md](DEPENDANCES.md) (in French). On Arch:

    cmake -S . -B build
    cmake --build build -j
    sudo cmake --install build

Then choose **Nashi DE** at the login screen. [session/README.md](session/README.md)
lists what gets installed and where.

Run the tests with `ctest --test-dir build`. They run without a display,
including the interface tests of the ask bar (`tests/askbar`).

The version number lives in one place, `project()` in `CMakeLists.txt`; the
packages add the number of commits to it (`0.4.0.r348.g…`).

## Layout

| Folder | Content |
|---|---|
| `src/`, `ui/` | The desktop shell (C++ and QML) |
| `kit/` | NashiKit: the shared QML controls, theme and translation loader |
| `apps/` | One folder per app |
| `libs/` | Libraries with no app of their own (`archive`, `disks`, `usb`, `monitor`), used by Places, the desktop and the line |
| `kwin/`, `session/` | KWin scripts and effect, session start and supervisor |
| `style/`, `data/` | Qt style, icon theme, colors, lock screen, boot splash |
| `packaging/` | PKGBUILD, the live ISO profile and the build script |
| `tests/` | Qt Test and Qt Quick Test suites |
| `i18n/` and `apps/*/i18n/` | Translation catalogs |

## How it is built

[ARCHITECTURE.md](ARCHITECTURE.md) explains how the pieces fit: Airi understands, Core
validates and executes, Calme presents; where each part lives in the code.

## Security

[SECURITY.md](SECURITY.md) says what Nashi protects, what it does not (permissions are
not a sandbox), and how to report a problem.

## Status and plans

[ROADMAP.md](ROADMAP.md) lists what is left to build and to try on real hardware, and
[AMELIORATIONS.md](AMELIORATIONS.md) what exists but does not work well enough yet
(both in French). [CHANGELOG.md](CHANGELOG.md) lists what changed in each version.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). The default fonts are Ubuntu and
Ubuntu Mono (Ubuntu Font Licence 1.0), and the cursors are Bibata Modern
Classic.
