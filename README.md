# Nashi OS

[![CI](https://github.com/harunashi75/nashi-de/actions/workflows/ci.yml/badge.svg)](https://github.com/harunashi75/nashi-de/actions/workflows/ci.yml)

A desktop environment and a small suite of apps for Linux, built on Qt 6,
KDE Frameworks 6 and KWin. It runs on Wayland **without the Plasma desktop**,
and comes with a live ISO and an installer for Arch Linux.

Nashi is a personal project: one person, one test laptop. It works and it is
used every day, but expect rough edges. Open an issue if you hit one.

![The Nashi desktop](docs/screenshots/desktop.png)

## What is in it

**Nashi DE**, the desktop:

- an **ask bar** to open apps, search files, calculate or just ask ("volume 30",
  "page 3", "remind me…"), or a classic dock and launcher if you prefer;
- a slim top panel (or a classic top bar) and **Pulse**, one panel for sliders,
  switches, battery, updates, tray icons and the session;
- named workspaces, notifications, clipboard history, an Alt+Tab switcher and
  touchpad gestures;
- a lock screen with a "while you were away" summary, a login screen (on top of
  `greetd`) and a boot splash.

KWin scripts bridge the shell to the compositor.

**Apps**, all written for Nashi (no KDE or GNOME app is wrapped):

| App | What it does |
|---|---|
| Files | Browse files, trash, USB keys, SMB and SFTP shares |
| Terminal | Tabs, built on libvterm |
| Settings | Appearance, displays, network, Bluetooth, sound, printers, accounts, updates |
| Calendar, Calculator, Notes | Everyday tools |
| Photos, PDF, Media | Viewers and player |
| Editor | A code editor with a project panel |
| Archive | Open, extract and create archives |
| Disks, USB | Mount, format and partition disks; write an ISO to a key |
| Monitor | Processor, memory and processes |
| Torrent | Download magnet links and torrent files |
| Airi | A local assistant behind the ask bar, in English and French; no language model, nothing sent online |
| Shot | Screenshots of the screen, a window or an area |
| Install | Installs Nashi OS on a disk, from the live key |

Nashi is translated to English and French; the language follows the system.

<p>
  <img src="docs/screenshots/launcher.png" width="49%" alt="Launcher">
  <img src="docs/screenshots/calendar.png" width="49%" alt="Calendar">
</p>
<p>
  <img src="docs/screenshots/files.png" width="49%" alt="Files">
  <img src="docs/screenshots/terminal.png" width="49%" alt="Terminal">
</p>
<p>
  <img src="docs/screenshots/settings.png" width="49%" alt="Settings">
  <img src="docs/screenshots/installer.png" width="49%" alt="Installer">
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
use the Install app that opens on its own. In its current form the installer:

- erases a **whole disk** (no dual boot yet) and uses ext4 with systemd-boot;
- copies the live system, so it works offline;
- asks for the language, keyboard, time zone, disk and your account.

Everything the installer does is previewed in the final summary before
anything is written. Secure Boot must be off.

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

Run the tests with `ctest --test-dir build`. They run without a display.

## Layout

| Folder | Content |
|---|---|
| `src/`, `ui/` | The desktop shell (C++ and QML) |
| `kit/` | NashiKit: the shared QML controls, theme and translation loader |
| `apps/` | One folder per app |
| `kwin/`, `session/` | KWin scripts, session start and supervisor |
| `style/`, `data/` | Qt style, icon theme, colors, lock screen, boot splash |
| `packaging/` | PKGBUILD, the live ISO profile and the build script |
| `tests/` | Qt Test suites |
| `i18n/` and `apps/*/i18n/` | Translation catalogs |

## Status and plans

[ROADMAP.md](ROADMAP.md) (in French) is the working list: what is left to do
and to test on real hardware, then what is done. Next up: testing the new ISO
on real hardware, signing the packages, accessibility, and measuring startup
and memory.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). The default fonts are Ubuntu and
Ubuntu Mono (Ubuntu Font Licence 1.0), and the cursors are Bibata Modern
Classic.
