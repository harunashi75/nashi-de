# Changelog

What changed in each version of Nashi OS. The version number is set in
`CMakeLists.txt`; packages built from git add the number of commits to it
(for example `0.4.0.r348.g23a4150`).

## 0.4.3.2 — 2026-12-27

- Translation catalogs record line numbers again.

## 0.4.3 — 2026-12-27

- Translation catalogs no longer record line numbers, so they only change when a text does.

## 0.4.2 — 2026-12-27

- **Firefox speaks French and Japanese on the ISO.** Its language packs were missing.
- **The installer has more of what the big distributions offer.**
  - It first asks whether to try Nashi OS or install it. Typing "install" in the
    desktop line brings it back.
  - A network step joins a Wi-Fi network; it is skipped with a cable, and the network
    is kept on the installed system.
  - **Manual partitioning**: create, delete or format (ext4) partitions, choose `/`,
    `/home` and the EFI partition. Nothing is written before the final confirmation.
    An existing EFI partition is never formatted; Nashi then takes 1 GB of `/` for its
    own boot partition.
  - The disk is drawn before and after, and what will be erased is named.
  - Connected, it can update the system while installing. If that fails, the
    installation still finishes.
- **The installer's "light version" is gone.** It saved little and lost screen sharing.
  Nashi DE still runs without plasma-workspace on a plain Arch system.
- **LibreOffice replaces the Workshop.** It is on the ISO, with Calme defaults: the menus
  and a single toolbar, no rulers, no sidebar, a dark page at night. "new page letter to
  Paul" and "new table budget" create the file in Documents and open it.
  - Pages and tables made with the Workshop are ordinary `.odt` and `.ods` files: they
    open in LibreOffice.
  - Gone with it: sorting, filtering, counting and exporting a table from the line.
- **An app that opens maximized, or maximizes itself while loading a file, takes its place
  beside the others.** LibreOffice did, and covered the whole screen as if you had asked
  for Focus, or slipped under the line when alone in its space. Meta+↑ still gives Focus.
- **Windows appear directly in their place.** A new window showed up in the centre, then
  jumped. It now stays hidden until it is placed, for 0.4 seconds at most. Opening a file
  in LibreOffice no longer makes the other windows shrink, grow and shrink again.
- The ISO includes the video decoding driver for recent Intel graphics.

## 0.4.1 — 2026-12-25

- **Alt+Tab shows the windows themselves.** The chosen window comes up large in the
  middle, with its title; all the others are live tiles in a column on the right. Tab or
  the arrows move, letting go of Alt opens, and a click on a tile opens it. With many
  windows the tiles get smaller, then the column scrolls.
- **The active window has a thin outline in your accent colour** as soon as two windows
  or more are visible, Nashi's and the others alike. A window on its own, maximized or
  full screen has none.
- **The time stays in sight while you work**, small, in the bottom right corner, with the
  battery on a laptop. The bottom left corner is empty when all is well: "offline" or a
  low battery stay there as long as they last, and what Airi notices (a USB key, a headset,
  a finished download) is now written there for a moment instead of above the line. A
  window that reaches a corner hides it, except for alerts.
- **Weather**: choose Celsius or Fahrenheit in Settings › Appearance. It is asked for
  every quarter of an hour instead of every half hour, and starts from a new connection
  after a failure.

## 0.4.0 — 2026-12-25

- **The weather under the clock, and a sky that follows it.** Choose a city in
  Settings › Appearance: the temperature and a word appear under the date, and the sky
  takes the colours of the hour and of the weather, with a sun or a moon, a few clouds,
  a little rain or snow that fades around the clock. In dark mode the sky stays dark,
  even at noon. The effects can be fainter, or off. The data comes from Open-Meteo.com;
  without a city, nothing is requested and the sky only follows the hour.
- **Automatic theme follows the sun** of that city, light from sunrise to sunset. Without
  a city, the two hours you set still decide. A light or dark choice never changes by itself.
- **Choose what is behind the desktop**: the sky (the new default), the aura, or a picture
  of your own, under a light veil so the clock stays readable. The weather is written on all three.
- **Folders follow time.** In Places, a folder opens on what you use most in it, then
  shows everything else from newest to oldest: today, yesterday, this week, this
  month, then by month and by year. "Often" is read from Nashi's memory (nothing new
  is recorded) and only appears in folders of more than 8 things. In Downloads, a file
  counts from the day it arrived. "by kind" goes back to folders, images and
  documents, and Places remembers it.
- **Fixed: image previews vanished** in a large folder after scrolling down and back up.
- **Each content has its own shape, instead of rows everywhere.**
  - **Notes** are sheets laid on the page: large today, smaller this week, packed
    together after that, with the time written in the margin. Arrows move between
    them, Enter opens, Delete erases.
  - **Places** lays a folder out: subfolders are words, larger when you often go
    there (read from Nashi's memory, nothing new is recorded), images, films, PDFs
    and texts show their face, the rest stays in lines. One click selects a file and
    shows its verbs at the bottom, a double click opens it. "as a list" brings the
    rows back, and Places remembers it. Trash and network folders stay in rows.
  - **Settings** opens on sentences: "The screen turns off after 10 minutes." Click the
    coloured word to change it. Every page is one word away, under its subject.
  - **Places' home** writes your folders as words with what they hold, larger when you
    often go there, and shows each disk or key with a line for the space it uses.
  - **Calendar**: the chosen day is a thread of hours, each event at its time, with a
    line of light for now. The agenda writes today large and the later days smaller,
    says "3 free days" for the gaps, and folds the past days of the month away.
  - **Torrent** gives room to what is coming down, with the time left, and packs what
    has arrived below, latest first, with the day it arrived. The filters are gone.
  - **Store** opens like a magazine: one app in large with its sentence, the others in
    columns. Updates are one sentence whose names open what they are, and one word
    updates everything.
  - **Reader** opens files from a page like a Places folder: PDFs and pictures show
    their face, typing filters, Backspace goes up, Ctrl+click picks several.
  - **Airi** writes the conversation as a page, without bubbles. Past conversations are
    sheets; what you type there searches them, and Enter starts a new one.

- **A window alone on the screen is centred.** Places, Store, Settings, Notes,
  Torrent and the Calendar's agenda put their title and list in one column in the
  middle, instead of leaving it on the left. Side by side, nothing changes.

- **Lists stay where they are.** Deleting, renaming or receiving a file in Places no
  longer scrolls back to the top, and the selection stays on the same files. The
  same goes for the Store, Notes, the Calendar, the Editor's folder tree and tables.

- **New accent colours**: pear (the new default), sakura, yuzu, azure and plum.
  A colour chosen before becomes the closest new one; lilac becomes pear. The
  Editor's keywords now follow the accent too, and warnings are coral so they
  stand apart from pear.

- **Open windows, as small dots under the line.** A dash is the active window, a
  dot an open one, a ring a minimised one. Point at a dot to read its name, click
  to go to the window. From the keyboard: Down on the empty line, then the arrows
  and Enter. In front of a maximised window the line hides, the dots stay.

- **Spaces are back, made as you go.** Meta+Ctrl+Right after the last space opens
  an empty one; leave it empty and it disappears. With Shift, the active window
  comes along. Each space is a group of dots; drag a dot to another group, or past
  the last one, to move its window. "call this space work" gives it a name. Every
  session starts with a single space; if the desktop restarts after a crash, the
  spaces in use stay.

- **A new logo: the pear.** A round nashi lit from within, with Airi's two eyes, a
  stem and a leaf. It is also Airi herself now: in the line, at login, on the lock
  screen, at boot, in the installer and in the welcome. Her fruit takes the accent
  colour.

- **fastfetch shows Nashi OS**, with the pear, in a Nashi session. It now comes with
  the desktop package. A config of your own (`~/.config/fastfetch`) goes first.

- **The Store tells you about updates, and installs them all.** It checks once a
  day and says so in a sentence, at most once a week. "Update everything", in the
  Store or in the line, updates the system and then the apps, with no terminal:
  one password for the system, then the progress. The update runs on its own, so
  closing the Store, logging out or a desktop crash does not cut it, and the
  computer stays awake meanwhile. Stopping is possible while it downloads, and
  changes nothing. At the end the Store says if a restart or a new login is needed.
  When pacman has a real question, nothing is forced and the terminal is offered.
  Settings > Updates now leads to the Store.

- **Notifications can be read as they come.** Their text appears above the line for
  12 seconds, with "view" when there is something to open and "later" to put it
  away. Not in do not disturb. Airi keeps her colour; only her glow warms up.

- On the rest screen, the activities under the line can be clicked again.

- **Terminal: resizing the window keeps the text right.** Long lines that were cut
  join up again when the window grows, even in the history. No more line of stray
  characters, no lost text when it shrinks, and the cursor stays in its place.

- **Settings › About** now says Nashi OS, based on Arch Linux.

## 0.3.14 — 2026-12-24

- **Easier to see and to read.** The lines you act on (switches, sliders, fields,
  the line itself) are now clearly visible. Where a window passes under the line
  or its reply, they get a background. Controls and replies that fade on their
  own stay longer: 5 seconds, or 12 for a list, instead of 2.6 and 6.

- **Text size**: normal, large or very large, for the desktop and every Nashi app
  (Settings > Accessibility). The smallest texts, 10 to 12 px, are also a little
  bigger by default.

- **More works from the keyboard.** Tab on the empty line reaches the rest screen,
  or the top edge when windows are open; Escape comes back. Settings, the welcome
  screen, the installer, Torrent, the Store, Notes, the Calendar, PDF pages and the
  media playlist can be used without a mouse, and the page follows the focus. In
  the Editor, Ctrl+Shift+E goes to the folder panel. In Places, the Menu key shows
  what can be done with the current item. The menus of the login and lock screens
  can be chosen with Enter.

- **The desktop comes back faster after a crash**: about half a second instead of
  a second and a half. The window you were typing in keeps the keyboard; the line
  used to take it.

- **Two more accessibility settings**: increased contrast, and display time
  (normal, long, very long).

- **The rescue boot entry works.** "Nashi OS (secours)" pointed to an initramfs
  that Arch no longer builds. The installer now asks `mkinitcpio` for it. Systems
  installed earlier are not changed.

- **The installer's disk checks are stricter.** In rare cases, the test for a disk
  in use could miss a mounted partition. If the disk cannot be read, the
  installation now stops.

- **Rounded corners are in the package at last.** The effect that rounds
  third-party windows was silently left out of every `[nashi]` package: two build
  dependencies were missing. The build now fails instead.

- **A rebuild for a new KWin reaches installed systems.** The rebuilt packages
  kept the same number, so pacman saw no update. The check every three hours also
  stops rebuilding when nothing changed.

- **Notifications come newest first.** The rest screen showed the oldest unread
  one, and the line listed the six oldest.

- **Notifications are no longer kept without limit** (the latest 100), and their
  titles are no longer written to the session log.

- **The Ubuntu font is now required** by the package, since the desktop asks for
  it by name.

- **Installing from the AUR shows everything it builds.** When an app pulls
  other AUR packages, their recipes are shown before anything is installed.

- **The desktop never waits for Torrent or the Workshop.** It keeps a copy of
  what they show, read again when they say it changed.

- **Two notification settings that did nothing are gone** ("banners" and "Airi
  says them").

## 0.3.12 — 2026-12-24

- **The Store says what you can trust.** Apps from Flathub are marked verified or
  unverified, as Flathub reports it, in the lists, on the sheet and in the line.
  An app from the AUR shows a clear warning first: anyone can publish there and
  Arch does not check it. Nothing from the AUR installs without "install anyway".
  When an app is unverified on Flathub and also in Arch's signed repositories,
  Official Arch is now the recommended source, in the Store and in the line.

- **A new application shows up at once.** The line read the list of applications
  only when the session started, so one installed with `pacman`, `yay` or the
  Store needed a new login. It now follows what is installed and removed.

- **Japanese, Chinese and Korean text is always readable.** `noto-fonts-cjk` is
  now required by the package, so an update brings it to older installs, and
  each language gets its own character shapes (they were always Korean).

- **The Store lets you choose the source.** When an app is on Flathub and in
  Arch, "install" opens its sheet, which lists both and says what each one
  changes. "Arch" is now "Official Arch", not to be mistaken for the AUR.

- **The line's keywords are in Airi's lexicons.** The words that find a quick
  action or a Settings page, and those that open all apps, the background apps or
  the clipboard history, moved from the code to the `words` and `lists` sections
  of each lexicon. A new language brings its own, without code. The line and
  "open the … settings" now share one list of Settings pages: the line also
  finds Desktop, Web, Airi, Startup, Memory and Permissions.

- **The desktop rests when you do.** Airi's light redrew the line at the
  screen's refresh rate, all the time; it now moves the same way with 12 images
  a second. The KWin bridge groups window changes that come close together
  instead of sending the whole list for each one. Side by side in a virtual
  session, idle processor use went from 7.5 to 4.5 % for the desktop and from
  5.3 to 2.4 % for KWin. `tools/measure/measure.sh` measures a running session.

- **Every quick action of the line is in the journal.** Locking, sleeping,
  hibernating, logging out, the theme, Bluetooth or the night light used to skip
  Core when picked from the line. They now go through it, so "what did you do?"
  shows them. Programs outside Nashi need your agreement for them, as before.

- **One list of actions.** Core keeps every request it knows in one place, and a
  test fails when any part of Nashi names one that does not exist. A folder
  such as `/home/me2` is no longer shown as `~2`.

- **Smaller source files.** The largest windows and classes (Places, the
  installer, the line, the Store, the film window, the editor, the terminal) are
  split by role. Along the way, Places shows the archive you are in at the end of
  its trail again, and the editor's "1 to 12" hint is translated.

- **Stricter builds.** Nashi compiles with `-Wall -Wextra -Wshadow`, and CI also
  runs the tests under AddressSanitizer and UndefinedBehaviorSanitizer
  (`-DNASHI_SANITIZE=ON`). KConfig 6.33 is now required.

- **The desktop no longer waits for the Store.** "install krita" used to freeze
  the shell until the Store answered. The line now says it is looking, Airi's
  light keeps moving, and the answer comes when it is ready. A capability of
  Core can now answer later.

- **AUR recipes are read again when they change.** An update stops before
  building anything if the recipe differs from the last one built here: its
  page shows what changes in every file (not only the PKGBUILD) and waits for
  a yes, which is only good for that exact recipe. The first update of a
  package Nashi never built shows the whole recipe.

- **Other programs ask for everything, or almost.** A program that is not part
  of Nashi now needs your agreement for every request to Nashi Core, except a
  short list of harmless ones (volume, brightness, theme, playback, opening an
  app…). Renaming, moving or restoring a file, installing from the AUR,
  undoing, and reading notes or memory used to go through. The question shows
  the exact request, and "always allow" is no longer offered to inline scripts
  (`bash -c`, `python -c`), even if it was given before. The D-Bus signal
  `Responded` no longer carries the text of the answer.

- **The Store only takes orders from Nashi.** Over D-Bus, installing, removing
  and updating are refused to programs other than the desktop and Settings;
  searching stays open to all. An unknown session action is now refused by
  Core instead of ending in a shutdown.

- **The Atelier is called Workshop in English.** Its folder, program
  (`nashi-workshop`) and desktop file (`org.nashi.Workshop`) follow; in French
  it stays « Atelier ». A personal file association made for
  `org.nashi.Atelier.desktop` has to be chosen again.

- **Firefox in Calme.** The session adds a Calme style sheet to your Firefox
  profiles (paper and ink, thin lines, night and day with the system). A
  profile that already has its own `userChrome.css` is left alone.

- **Firefox replaces Nashi Web.** Nashi's own browser is gone. "open youtube"
  and "search … on the web" now open in your default browser, and Settings ›
  Web only keeps the search engine used by the line. The line can no longer
  go back, reload, list or close pages, and web pages no longer hibernate.
  Nashi Web's data (logins, cache) stays in `~/.local/share/Nashi/nashi-web`.

- **The Store.** Software from Flathub first, from Arch for what touches the
  system (Steam), and from the AUR, flagged: its page warns that nobody
  checked it and shows its recipe (PKGBUILD) before anything is built.
  Sets (play, work, create, code) bring the extras the ISO leaves out. The
  line installs, removes and updates ("install krita", "install a browser"
  asks which one, "remove vlc" then "undo", "update my apps"), and
  Settings › Updates lists and updates apps too. Arch and AUR installs go
  through a small root helper that accepts only package names, or packages
  you built yourself.

- **Surfaces hibernate.** "Hibernate the terminal" closes it and keeps what
  it showed (files, folder, web page and scroll, place); "bring the terminal
  back", a click in "my surfaces" or "undo" brings it back as it was. Nashi
  apps and Nashi Web pages can hibernate; a terminal still running a program
  stays open. Hibernated surfaces belong to the current activity and survive
  the end of the session.

- **English is complete, and stays so.** The last 167 untranslated texts
  (Settings, desktop, Atelier, Reader) are in English, and a new test checks
  every catalog: placeholders kept, plural forms right for each language,
  nothing empty or far too long, English complete, fallback to English.

- **Every language from the first screen.** Choosing a language on the
  installer's first page switches the whole live session to it. Chinese,
  Japanese and Korean text displays everywhere (`noto-fonts-cjk`), terminal
  prompt symbols have a fallback font, and installing in Japanese, Chinese
  or Korean sets up typing in that language (fcitx5 with Mozc, pinyin,
  chewing or hangul).

- **Airi's whole vocabulary is per language.** Everything she understood
  only through French and English patterns (activities, notes, the object
  under your eyes, Nashi Spatial, conversation…) is now in the lexicons, so
  a new language covers it with one file. "Open network settings" opens the
  right Settings page in any language. Her answers are one file per
  language too (`voice/<lang>.json`), and Settings › Airi says when the
  Nashi language has no lexicon yet.

- **The trust journal and activities follow the language.** The journal
  now stores who acted and why as identifiers, and each request with its
  original text and language: in another language a line is told again in
  that language ("Turn the volume up", "Open Firefox"), and the original
  sentence comes back with the original language. Activities named by Nashi
  ("Activité du 19 décembre") keep their day and number and are renamed
  with the language. Older files are read as before.

- **Change Nashi's language without logging out.** Settings › Region has a
  "Nashi language" choice, separate from the system language: every open
  Nashi window (desktop, Airi, Settings, the apps) switches at once, dates
  included, and Airi understands and answers in it. Programs from elsewhere
  keep the system language. Nashi Core owns the setting
  (`org.nashi.Core.SetLanguage`, `LanguageChanged`).

- **Airi learns from you, and a language is one file.** When she does not
  understand a sentence she shows everyday actions, in your language, and
  you pick one or say it another way: she remembers it (Settings › Airi
  lists and forgets them) in any language, also in the shell's line. Her
  vocabulary is now a lexicon per language
  (`apps/airi/intents/lexicon/<lang>.json`, French and English complete):
  adding a language needs no code, and a CI check reports each language's
  coverage. "Open {name}" now also finds an application by its original
  name or by the keywords in its `.desktop` file, in any language.

- **Translations by pull request.** A guide for translators
  (`docs/TRANSLATING.md`), and a CI check that fails when a translation
  catalog falls behind the code and lists what is left to translate.

- **Keep your /home.** "More choices…" on the disk step lets you keep an
  existing ext4 or xfs partition as `/home` without formatting it (your
  folder is taken back if the account name matches). The light version
  moved there too.

- **BIOS computers are told right away.** Nashi OS installs in UEFI mode
  only; on a computer started in BIOS mode, the installer now says so on its
  first page, with how to switch, instead of failing after every question.
  NVIDIA cards use the free driver; the NVIDIA driver is left to the user,
  as on Arch Linux.

- **Light install.** A "light version" switch in the installer leaves out
  plasma-workspace (with PowerDevil and the KDE portal). Without PowerDevil,
  Nashi now handles the brightness keys, turns the screen off and suspends
  after inactivity (same settings, Settings › Power) and sets the
  power-profiles-daemon modes. Screen sharing through the KDE portal is not
  available in that version.

- **Encrypted install.** The disk step has an "encrypt the system" switch:
  the root partition becomes LUKS2 and its passphrase, typed twice, is asked
  at every startup. The passphrase reaches the installer through its standard
  input and is never written to the configuration file.

- **Install next to another system.** On a GPT disk, the installer now offers
  the free space (the default when there are 21 GB), one partition to replace,
  or the whole disk. The other system's EFI partition is kept and Windows
  appears in the boot menu by itself; another Linux's GRUB gets an entry.
  Nothing is erased in free-space mode, and a partition too small to hold
  Nashi is refused before anything is written.

- **Paths in the line.** Type `/home/you/Downloads/project`, `~/Documents`, or
  "open downloads/project" and Nashi opens it: a folder in Places, a file in
  its application. Capitals and accents don't matter, and an approximate path
  such as `/home/downloads/project` is found by dropping its first elements.
  "Search report in downloads" or "find pdf in ~/Documents/thesis" search only
  under that folder.

- **Rounded corners for third-party apps.** A C++ KWin effect,
  `nashi-corners`, gives windows without a title bar (Nashi Spatial removes
  them) the same 10 px corners as Nashi's own apps; KWin 6.8 does the
  clipping. Not in full screen or maximized; decorated windows keep their
  decoration's corners. Enabled by the session. Being a C++ plugin, it must
  be rebuilt whenever KWin is updated.

- **Activities put windows back in place.** An activity now keeps each
  window's position and size, and whether it was maximized or minimized.
  When you resume it, each window goes back there as it reopens (a window
  already open is left alone, and a place on a screen that is no longer there
  is ignored). With Nashi Spatial, which arranges windows itself, only
  minimized windows are restored as such.

- **Settings › Memory.** Pause what Nashi remembers, choose how long it keeps
  it (a week, a month, three months, a year) and forget everything, with a
  second click to confirm. The page asks Nashi Core, like the line would.
  Files opened by other apps (GTK, KDE, Firefox…) now count too: Nashi reads
  `recently-used.xbel`, with the time each file was opened, and never picks up
  what was opened while memory was paused.

- **Ephemeral interface declared by apps.** An app now declares its own
  controls over D-Bus (`AppControls` in the kit, `org.nashi.Controls`) with
  the same forms as Core's capabilities (level, switch, choice, list, info);
  the desktop draws them in the middle of the screen and sends each gesture
  back to that app only. The Reader goes first: «lecture» gains the position
  in the film with ±10 s jumps, and a new «page» control moves through the
  open document. Controls only exist while the app has something to show.

- **Settings › Web, and Airi's presence.** A new Web page for Nashi Web: the
  search engine (DuckDuckGo, Qwant, Ecosia, Startpage, Brave, Google; it also
  serves the line), keeping logins or forgetting everything on close, and
  erasing cookies, logins and cache. Settings › Airi gets the presence
  setting: silent says nothing, discreet notices devices, battery, network and
  downloads, chatty also greets, notes the late hour and suggests a break.

- **Calme Horizon.** Airi on the line is a small light with two eyes: she
  floats, blinks, follows the pointer (on the line and on the desktop) and
  grows when you write. A soft glow surrounds her and turns warm when
  something waits. A fine horizon runs under the line, a wide glow rises from
  the bottom and both brighten while you type. At rest the line moves up and
  the recent activities appear under it as dots (click to resume).
- **A sky behind the aura.** Twinkling stars and the occasional shooting star
  (`Sky`, in the kit), alive only at rest: still when windows are open, when
  the machine is idle or with reduced motion. The login, lock, start-up and
  installer screens get the same sky and horizon (`NSky`).
- **Airi notices again.** A Bluetooth device or a USB stick plugged or
  removed, the charger, a low battery, the network lost and back, a finished
  download: the line writes one short sentence above itself, then clears it.
  Nothing in silent or calm mode, nothing in the first six seconds, one
  sentence at most every six seconds.
- **Fixed: windows over the line.** The space the line reserves is now always
  reserved. When every window was minimised it fell to zero, and a window
  restored with Alt+Tab (Firefox, for one) was placed over the line.

- **Atelier: three surfaces, three intentions.** Places finds, the Reader
  shows, the Atelier creates. Pages and tables leave the Reader for their own
  surface (`nashi-atelier`); "new page" and "new table" open it, `.odt` and
  `.ods` files open in it, and the Reader hands them over if it gets one.
  Nothing else changes in how they work.

- **GTK apps and Firefox in Calme.** A GTK theme (Nashi for night, NashiLight
  for day) gives GTK 3 and 4 applications the same paper and ink as the Qt
  style: thin lines, no shadows, soft selection, the main button ringed in
  light. The shell sets it at start and when the theme changes.

- **A simple table, without a spreadsheet app.** "new table" in the
  line opens a sheet in Documents: click and type, Enter goes down, Tab moves
  on, small calculations ("=a1*2", "=somme(a)"), a column title offers sort,
  rename and delete. It saves by itself in LibreOffice's open format (.ods);
  a file coming from elsewhere keeps its original next to it.
- **The open table from the line.** "sort by rarity", "add a column price",
  "how many rare", "filter legendary", "export this to excel" (also PDF and
  CSV, made by LibreOffice next to the table); "undo" takes a sort or a new
  column back.
- **A simple page, without a word processor.** "new page" (or "new letter")
  in the line opens a sheet of paper: a title, text. Select a word to see its
  verbs (title, text, bold, italic, list), or type "#", "##" and "-" at the
  start of a line. It saves by itself as a LibreOffice text file (.odt), named
  after its title; a file coming from elsewhere keeps its original next to it,
  and one with images or tables opens read-only. "export to word" or "export
  to pdf" makes a copy next to it.
- **Documents are no longer opened as archives.** `.ods`, `.odt`, `.docx`,
  `.xlsx` and `.epub` files open in Places instead of showing their insides.

## 0.3.0 — 2026-12-14

The desktop becomes Calme: almost nothing on screen, one line to ask,
activities instead of workspaces, and apps that reopen where you left them.

- **Exactly where you left it.** A PDF reopens at its page, a film or a
  recording of three minutes or more at its position, a text file with the
  same cursor, selection and scroll. Resuming an activity now reopens what the
  Reader, the Editor and Places were showing at that moment, not what they
  were started with, and scrolls web pages back to where they were.
- **More of what you say is understood.** "put the video on pause" and "play
  the video" are now two requests (and no longer one toggle), "open the
  folder projects" looks for that folder, "launch … via steam" keeps the name
  of the game, and "lance-moi …" works in French.
- **Discovering the line.** While it is empty, a pale example shows what can
  be asked, and changes from time to time.
- **Calendar imports `.ics` files**, repeating events included (one year back,
  two years ahead). Importing the same file again updates it.
- **Thumbnails in Places** for images.
- **Easier to read.** Pale text has more contrast day and night, the answer
  above the line is plain text without a label, window titles no longer repeat
  the large title of the page, and "menu" stays at the right edge.
- **Permissions say what they cover.** Settings and the documentation now
  state that they apply to requests made to Nashi Core and are not a sandbox.
- **Installer:** translated languages come first in the list, and entries
  without a readable name are left out.
- **Privacy:** the activities file can only be read by you.
- **Background apps** can be quit from their list.
- **The earlier desktop is gone from the source tree.** The `old/` folder
  (dock, launcher, Pulse, top panel, the former apps), mentioned in the entries
  below, is now only in the Git history.
- **The machine, complete.** What Nashi Monitor showed now lives in the
  line. "cpu" or "the machine" opens the overview of the mockup (one word,
  then processor, memory, GPU, disks, network, the hungriest program and
  the temperature), and each of its lines opens its detail: "processor"
  (model, cores, frequency, temperature, load, uptime), "memory" (used,
  available, cached, swap), "gpu" (card, video memory, temperature, power,
  fan, frequency, for drivers that report their activity, like AMD),
  "disk activity" (each disk: reading, writing, free space), "traffic"
  (each Ethernet or Wi-Fi link, and the address) and "processes" (the
  programs that weigh the most; a click stops one). Everything is measured
  only while one of these controls is shown. Sensitive actions in an
  ephemeral control, like stopping a program or "close" on the hungriest
  one, now ask "once more to confirm" instead of doing nothing.

- **Calme, the installer.** One question at a time on the paper, with
  Nashi Aura breathing behind and Airi's light at the top (she closes her
  eyes while you type a password). Steps are words at the top; lists are
  words with a lilac dot before the chosen one and an underlined line to
  search; the account fields are underlined lines with pale names; "back",
  "next" and "hold to erase and install" are words, the last one drawing a
  red line while held. During the installation only a thin line of light
  and a few pale words remain while the aura works; no more cards, chips,
  speech bubble or confetti. Nashi Aura moves into the kit so the shell
  and the installer share it.
- **A Calme logo.** Nashi's logo is now the word itself: "nashi" in thin
  letters, the dot of the i being Airi's light in the accent colour, with a
  faint halo. It follows light and dark mode. It replaces the dark violet
  disc in Settings › About (where it is now the title) and the "NASHI"
  letters under Airi on the boot screen.
- **Nashi Aura.** The rest screen's background now breathes: a few soft
  veils of light in the accent colour, painted tiny and enlarged so they
  stay gentle. At rest it breathes slowly; an ephemeral control makes it
  fade behind; with a window open on the screen it becomes almost
  invisible; while you write in the line the light rises toward it, and
  while Airi works light ripples leave the line; a notification is a small
  pulse where it is written. From 22:00 to 6:00 its colours deepen and it
  slows down, and after ten minutes without touching the computer the
  ambient life comes back little by little. It follows the accent colour
  and light mode, and stands still when animations are turned off. The
  last pieces of Nashi Flow (its star field) move to `old/`. Needs
  `kidletime`.
- **Calme, the Terminal's menus.** The "menu" word and the right-click open
  the same quiet panel: what it is about in small pale type ("this
  terminal", "the selection"), then lowercase verbs, pale until hovered,
  sliding a little into ink. No hover fill and no divider lines, only
  space between groups; the zoom row is "size − 100 % +" in words. The
  right-click lists only the verbs that apply (no greyed "copy" without a
  selection).
- **Calme, Places' last dialogs.** "Open with", "Properties" and the
  transfer conflict lose their bold text and veiled cards: pale labels on
  the paper, the file name in light type, the newer copy in lilac instead
  of bold, applications as words with a lilac dot before the chosen one,
  and the conflict's answers as lowercase verbs ("rename", "replace",
  "skip", "cancel").
- **Calme, Places' disk and key sheets.** The disk sheet has no cards any
  more: the name in light type, its details as pale labels, volumes drawn as
  thin outlines with the used part as a soft veil and the chosen one in lilac,
  the occupancy as a thin line, and the volume's actions as words ("open",
  "mount", "format…"). The write and format sheets lose their cards and icon
  tile too, with pale section labels and lowercase verbs ("write to the key…",
  "format the key…").
- **Calme, the Reader's side panels.** The PDF side is two words ("pages",
  "contents") with the pages small on the paper, the current one's number
  in lilac, separated from the page by a thin line. The film panel is dark
  paper with words instead of pills, a lilac dot before the chosen track,
  pale line icons without bubbles, and the playing item in ink.
- **Calme, the Terminal's settings.** No cards and no filled buttons: pale
  section words, fields and choices as underlined lines, switches as a thin
  line with a sliding dot (like everywhere else), and "save", "cancel",
  "defaults" as words. The "processes still running" question uses words
  too.
- **Calme, the last corners of Settings.** Light, dark and automatic are
  three words, each after a small dot of its paper; accents are small dots
  with a thin ring and their name. The profile sits on the paper with a
  light name and "change the photo" as a word; no card remains in any page.
  Shortcut keys are plain pale text, the recorder is an underlined line,
  errors are one sentence in red with "got it", screens in Display are
  outlines.
- **Apps in Calme, step 6: Settings.** The constellations are gone. The
  home is "Settings" in large light letters, one sentence, then the pages
  as rows under pale section words: the name on the left, what it sets in
  pale on the right. Typing filters, Enter opens the first, Escape comes
  back. A page starts with its trail ("Settings › Sound") and one sentence;
  its rows sit straight on the paper, separated by a thin line, without
  icon tiles or cards. The version moved into the home's sentence.
- **Apps in Calme, step 6: Terminal.** No icon, no card, no status row, no
  key hints. At the top, in the middle, one pale line says where the shell
  is and what it is doing ("~ · bash · ready", "working"); "menu" on the
  right, and the window's words only when the pointer is at the top. The
  output sits straight on the paper. Tabs, when there are several, are
  words with a thin underline; search and "say what you want to do" are
  underlined lines, and a proposed command offers two words, "run" and
  "no". "Clear the display" moved to the menu and the right-click.
- **Apps in Calme, step 6: Calendar.** No boxes, no buttons. The month in
  large light letters, with pale "‹ today ›" beside it; one sentence for
  today; the views (month, week, agenda) as words. The grid is numbers on
  the paper: today in lilac, the chosen day under a soft veil, events as
  short lines with a dot of their colour. The chosen day sits beside the
  grid as plain text, its events one line each, with "add" to plan one.
- **Apps in Calme, step 6: Torrent.** The side panel and the buttons are
  gone. "Transfers" in large light letters, one sentence with the speeds and
  the folder, an underlined line to paste a magnet link, the filters as four
  words. Each transfer is a row: its name, its state in pale on the right,
  and a thin lilac line under it for the progress. Hovering gives its verbs:
  pause, resume, open the folder, remove.
- **Apps in Calme, step 6: Notes.** No cards, no buttons. "Notes" in large
  light letters, one sentence ("3 notes"), then one row per note: its title,
  the start of its text very pale, and on the right when it changed and how
  many words. Hovering a row gives its verbs, open and delete; typing filters,
  Enter opens the first. Deleting from the list asks nothing and can be
  undone for a few seconds (Ctrl+Z or "undo"). An open note is written
  straight into the trail ("Notes › Trip to Tokyo") above a plain reading
  column, with its state and word count in one line. Export and delete are
  under "menu".
- **Apps in Calme, step 6: the Editor.** No tabs, no side panel, no status
  bar: the text sits alone on the paper. At the top, in the middle, one line
  says "budget.py · its folder · saved" (or "modified", "never saved", and
  how many files are open); touching it lists the open files and those of
  the folder (Ctrl+P). Line numbers stay hidden until the pointer is over
  the text, except the current line's, and the current line carries a light
  veil across its whole width. Keywords are lilac, strings warm, comments
  pale and slanted. Right-click names the line ("line 12") then gives its
  verbs: copy the line, comment, paste. Find and replace is a line at the
  bottom; the line, column and language show in a corner under the pointer.
  The folder alongside is still there, under "menu" or Ctrl+B, now plain
  names without icons.
- **Apps in Calme, step 6: the Web.** The floating buttons over the page are
  gone. At the top, in the middle, a pale line says where you are
  ("youtube.com · the title"); touch it, or press Ctrl+L, and it becomes the
  address, which you replace with an address, a site name or a search. A
  thin lilac line shows loading. Right-click names what you touched ("this
  link", the selected sentence, "this image", the site) then gives its verbs:
  open, open beside, copy the link; copy, search; copy or save the image;
  back, reload, copy the address. Ctrl+F finds in the page from a line at the
  bottom. A pale "downloading" appears at the top right while a download
  runs. Back, forward, zoom and full screen are under "menu".
- **Apps in Calme, step 5: Places.** Files, Archive, Disks and USB Key are now
  one app, Places. Your folders, archives, keys and disks are all places: a
  large trail of where you are, one sentence, then rows with the name on the
  left and what it is on the right ("a page · yesterday", "a key · 14 GB
  free"). Hovering a row swaps that for its verbs: read, rename, compress,
  throw away; enter, extract here; eject, write an image, format;
  partitions…. Right-click gives the same verbs and a few more. Typing
  filters the place you are in, Backspace goes up. You walk into an archive
  like a folder; compressing and extracting show a thin line under the row.
  Throwing away goes to the trash without a question, and Ctrl+Z brings it
  back. Split panes, the grid and thumbnails are gone; "open beside" opens a
  second window.
- **Apps in Calme, step 4, the Reader's surfaces.** No toolbars any more. A
  page sits alone on the paper; its place ("47 / 212 · scroll, or say
  'page 80'") shows in a corner only when the pointer is over it, and search
  appears only with Ctrl+F. Selecting a sentence puts its verbs next to it:
  copy, quote (with the file and page), find. An image is alone too, with
  "12 / 48 · name · ← →" in the corner, a pale arrow on each edge, and its
  verbs on a click: rotate, actual size, full screen. A film shows nothing
  until the pointer moves; then its title and time, a thin line with a dot,
  and a few words (− 10 s, pause, + 10 s, subtitles, sound). The rest is
  under "menu".
- **Apps in Calme, step 4: one Reader.** PDF, Photos and Media are now a
  single app, the Reader. Open a page, an image or a film, from Files, the
  line or a drop, and the Reader picks the right surface for it: a page in
  its own window, the images of a folder together, films joining the
  playback already open. Opened with nothing (or with something it cannot
  read), it shows one sentence and "open…". The old launchers and icons are
  kept in `old/`.
- **Apps in Calme, step 3: three apps disappear into the line.** The
  Calculator and the Monitor are no longer apps. The line already calculates
  ("12 × 4,5", Enter copies); "cpu", "memory", "the machine" or "slow" show a
  short-lived control: one word for the whole ("calm", "busy"), the
  processor, the memory, the hungriest program with "close" (after a yes) and
  the temperature, measured only while it is shown. Screenshots never open a
  window any more: "capture", "capture area", "capture window" and the Print
  keys copy the image and keep it in Pictures, and Airi says so.
- **Apps in Calme, step 2: switching and other apps' windows.** Alt+Tab is
  now "Switch": the screen dims and the open windows are a short list of
  words in the middle (the thing on the left, its app on the right, pale),
  without thumbnails or icons; Tab moves on, releasing Alt opens. Windows of
  other apps (KDE, Qt) get the Calme decoration: a thin bar with the title
  centred and three pale strokes instead of round buttons, corners of 10.
  The Nashi colour schemes and the Qt style follow Calme: paper and ink,
  selections as a soft veil rather than a block of colour, menus as pale
  words without separators, the main button outlined with light, sliders
  and progress bars as a thin line.
- **Apps in Calme, step 1: paper and ink everywhere.** Every Nashi app now
  shares the look of the Calme desktop: plain paper, ink text, thin lines and
  one light (Airi's accent). The window shows only its title, centred and
  quiet; "minimize · maximize · close" appear as words when the pointer
  reaches the top, and the menu button is the word "menu". Buttons are words,
  the main one underlined with light; fields, switches, sliders, lists and
  menus are a line and a dot. The Orbit scenes, the starry sky behind the
  windows and the "Classic view" switch are gone (kept in `old/`): each app
  opens straight on its own view, and Settings opens on the list of all
  settings. The Terminal takes the same colours, without stars.
- **Calme, a minimalist desktop** (step 1, the shell). At rest the screen shows
  the time, the date and one line for what matters now. At work it shows only
  your windows: the top edge reveals the time, what is waiting and the state
  of the computer when the pointer touches it. One thing is always there: a
  thin line to ask, with Airi as a small light that breathes, grows when you
  write and turns warm when something is waiting. Answers are plain lines of
  text; a setting shows a single control for as long as you need it, then
  fades. Notifications no longer pop up. "apps" lists the applications,
  "notifications" what is waiting, "background" the apps in the background and
  their menus, "clipboard" what was copied; a protected Wi-Fi asks for its
  password in the line.
- **Memory and timeline** (Calme, step 3). Nashi remembers what you worked on
  and when: activities, files and folders opened in its apps, Nashi Web pages,
  other apps, finished downloads. Ask the line "what was I doing tuesday
  afternoon", "my day yesterday", "find again the pdf from tuesday"; each line
  reopens its file, page, app or activity. Nothing else is kept (no window
  titles, notification text or typing), the file is private to you and
  entries older than 90 days are erased. "don't remember anything" pauses it
  (the top edge says so), "resume memory" turns it back on, "forget the last
  hour / today / everything" erases after a yes.
- **Trust journal** (Calme, step 6). Every action Nashi takes for you is
  written down: the time, who did it (Airi for what you asked in the line,
  another program by its name, Core when it refused) and why ("you asked for
  it", "nothing sensitive: without asking you", "you allowed it", "you hadn't
  allowed anything"). "what did you do?", "journal", "what did you do
  yesterday" open it full screen, as in the mockup; "undo" on a line (or
  Enter) undoes that very action, and "undo" in the line strikes out the
  last one. Only what changes something is written, once even when one
  request makes another; your own gestures in a control are not. It stays on
  the computer, readable by you only, and forgets after 30 days.
- **Ephemeral interface** (Calme, step 5). Settings no longer have panels or
  lists of rows: each capability of Nashi Core declares what it can adjust
  (a level, a switch, a choice, a list, a text with actions) and the desktop
  draws it in the middle of the screen for as long as you need it. "sound"
  shows the volume, the output and the microphone together; "bluetooth" its
  switch and the devices (pair, connect); "wifi" its switch and the networks
  (a protected one asks for its password in the line); "theme" night, day or
  by the hour and the accent colour; "notifications" do not disturb and how
  they are announced; "night light", "microphone" and "player" (what is
  playing, previous, pause, next) too. A setting changed by a request shows
  its control; volume, brightness and microphone keys open theirs. It fades
  after a moment (longer for a list), stays while the pointer is on it, and
  works with the keyboard when opened from the line. Dragging a level applies
  live and "undo" brings back the value from before the gesture. New
  requests: "turn on the night light", "mute the mic".
- **Objects and verbs** (Calme, step 4). In the line, "this" (« ça ») is what
  you have in front of you: the file open in the last window you used (Nashi
  apps, the terminal's folder), the Nashi Web page, else a download from the
  last 15 minutes or the last copied text. Typing "this" shows it and only the
  verbs that fit it: compress, send (by email, with an optional address),
  print, copy the path or address, rename (keeping the extension), move to a
  folder ("move this to Documents"), show in its folder, make a note, search
  the web for a text, move to the trash after a yes. Rename, move and trash
  undo with "undo". Each row keeps the thing it was shown for, so it cannot
  change between the question and the yes.
- **Login, lock, boot and welcome in Calme**, with a calm, living Airi: a
  breathing light with two eyes that blinks, follows the pointer, looks down
  at the line while you type, sulks at a wrong password and smiles when you
  get in. The login screen keeps only her, a greeting and the password line;
  account, session, network, accessibility and power (hold to confirm) sit in
  the corners. The lock screen shows her asleep above the time and the "while
  you were away" summary; a key wakes her and the line. The boot screen
  (Plymouth) closes a thin ring around her, and asks for the disk passphrase
  in the same line; at shutdown she closes her eyes. After login she goes down
  to become the light of the line. The welcome tour is four sentences: day or
  night, her colour, the line. The login and lock background options are
  gone from Settings.
- **Activities replace workspaces** (Calme, step 2). An activity is what you
  are working on: "new activity Thesis" starts one and what you open belongs
  to it; it is kept as you work. "put away" closes its windows and remembers
  them; "resume activity Thesis", or typing the start of its name, brings them
  back: Nashi apps with their arguments (the open file, the terminal's
  folder), Nashi Web pages, other apps from their desktop file. "activities"
  lists them; "rename activity to …" and "forget activity …" (which asks
  first) complete it. The rest screen offers to resume the last one, also
  after a session that ended in the middle, and the top edge shows the
  current one. "new space" and "go to space" are gone.
- **Removed**: the dock, the launcher, Pulse, the top panel, workspaces and
  automatic workspaces, Airi's robot, the desktop menu and the Nashi Flow
  wallpaper. They are kept, unbuilt, in `old/`.
- **The desktop is the present moment in orbit**: the time is the star in the
  middle; the window to resume, the music, downloads, notifications and the
  next appointment circle around it, and an appointment comes closer to the
  time as it approaches. With nothing going on, only the time remains.
- **Workspaces are little planets** in the top panel, with their name under
  them when they have one.
- **The desktop right-click menu opens as a constellation** under the pointer.
- **Volume, brightness and microphone keys** raise a horizon at the bottom of
  the screen, with Airi listening and stars that move with the sound (the
  traditional panel keeps the classic pill).
- **Background app menus in Pulse** unfold under the app as a constellation,
  instead of opening in a corner like a panel menu.
- **Pulse is a little universe**: Airi and the battery in the middle, quick
  settings as planets that come closer when on, volume and brightness as arcs
  you drag, notifications as satellites, reminders as moons, and the session as
  a black hole. A line at the bottom understands what you say, like the Ask
  bar.
- **The installer and the welcome tour** draw Airi's constellation instead of
  the energy ring; in the installer it follows the real progress.
- **Loading screens in the Nashi universe**: no more progress bar. At boot a
  single light bursts into stars and Airi wakes up while her constellation
  draws itself; an encrypted disk's passphrase becomes that constellation.
  After login you come out of hyperspace and the desktop settles into orbit.
  At shutdown the sky falls into a black hole. The boot screen is also
  available in English.
- **Login and lock screens in the Nashi universe**: stars that move away from
  the pointer, Airi in the middle, and no password box: each character becomes
  a star orbiting around her. A wrong password makes them burst; the right one
  sends you through hyperspace to the desktop. Accounts are planets, sessions
  are moons, and power is a black hole where you hold the action you want.
- **Nashi Flow is now a universe**: stars that move away from the pointer and
  come back, constellations around it, depth, a nebula in the accent colour, a
  black hole when you hold the click on the desktop, and notifications that
  cross the sky as comets. In Settings, the sky can follow the time of day.
  The plain colours and gradient wallpapers are gone: Nashi Flow or your own
  picture (an old choice becomes Nashi Flow).
- **Orbit in the apps**: each app now opens on a scene you touch instead of
  menus and lists, with a line to say what you want. Files are stars, notes
  are thoughts, programs are living cells, transfers are comets, disks are
  planets and a disk image is a seed you plant in the USB stick. "Vue
  classique" in the title bar brings back the previous view.
- **The terminal suggests commands**: say what you want to do in the line at
  the bottom; nothing runs until you accept it.
- **PDF page thumbnails** now show their own page instead of the first one.
- **Every Nashi app under the same sky**: the starry background, moons for
  switches, star trails for sliders, outlined bubbles for buttons and see-through
  panels, in all the apps, the installer and the terminal.
- **Orbit, a new home for Settings**: no menus or switches. Airi sits in the
  middle of six living objects (light, sound, links, energy, mood, space) that
  you shape by hand. Say how you feel and the desktop adapts, and go back in
  time instead of undoing. The other pages are drawn as constellations over the
  same starry sky, with moons for switches and bubbles for short choices.
- **A new welcome screen**: Airi asks about mood, wallpaper and desktop
  layout, drawn as little screens you can tap, and ends in her ring of energy
  with phrases to try in the Ask bar.
- **A new installer, with Airi as your guide**: one question at a time over
  Nashi Flow, a disk erase that needs a held button, and Airi in her ring of
  energy while the system is copied.
- **Airi's tricks**: type / in the Ask bar to make her dance, party, spin,
  jump, hide, flip a coin or roll a die.
- **Nashi Flow follows the accent colour**, animated or still.
- **Disks and USB drives in the Ask bar**: free space, the list of disks, and
  safe ejection, with a notification once the drive can be removed.
- **Calculator in the Ask bar and for Airi**: sums can be written in words
  ("what is 12 times 4", "15% of 80").
- **Torrent in the Ask bar**: follow the transfers, pause and resume them.
- **New loading screen, the same from boot to desktop**: Airi, thinking, in
  the middle of her breath, a large ring of living energy. It shows while the
  computer starts and stops (live USB key included), then while the desktop
  loads after login. The second one can be turned off in Settings › Startup.
- **Vision is the default**, on the live system and after installing: dark
  theme, Vision panel, ask bar, Airi and Nashi Spatial are all on. The classic
  top bar, the dock and plain windows stay one click away in Settings.
- **Settings in the ask bar**: type "bluetooth", "appearance", "colours",
  "sound", "display", "notifications" or "settings" and change things without
  opening Settings. Bluetooth devices can be connected and paired from there.
- **Airi says the notifications** in a speech bubble (can be turned off in
  Settings › Airi, which brings the pills back).
- **Airi keeps you company**: she greets you, notices the charger, the
  network, Bluetooth devices and finished downloads, nods to music and offers
  shortcuts when clicked. Settings › Airi › Presence: silent, discreet, chatty.
- **Nashi Files**: the sidebar is now a column of round icon buttons; names
  show on hover.

## 0.2.0 — 2026-12-12

The desktop moves to the "Nashi Vision" design, and starts to understand what
you ask it.

### Desktop

- New look everywhere: a night-blue palette for the shell, the apps, the title
  bars, the Qt style and the icons, with an animated "night" background.
- **Ask bar**: open apps, search, calculate, or ask in plain words. The answer
  shows up in the bar. It can be used instead of the dock, or next to it.
- **Pulse** replaces the quick settings: switches, volume, the apps running in
  the background, updates and the session in one place.
- A slim top panel, as an alternative to the classic top bar.
- Named workspaces, tabs at the top, and automatic workspaces that group apps
  by kind ("Work", "Web"…).
- New shortcuts to close, maximize and send a window to a workspace.
- Volume, brightness and microphone popups in the new style.
- Notifications as pills; their action buttons now work, and clicking a
  notification opens the app that sent it.
- Login and lock screens redone, with a "while you were away" summary on the
  lock screen; a matching boot and shutdown splash.

### Assistant and system

- **Airi** rewritten in C++ and Qt 6 (`nashi-airi`): a local intent engine in
  English and French, actions on the system, reminders, a bit of
  conversation, and a small robot next to the ask bar. No language model, and
  nothing is sent online.
- **Nashi Core** (`org.nashi.Core` on D-Bus): one registry of what the system
  can do, used by the ask bar, Airi and other programs. It asks before
  sensitive actions, remembers the context ("make it louder"), can undo the
  last change and chain several actions in one request. Notes, events and
  recent photos can be created and found from the bar.
- **Permissions**: when another program asks Core for something sensitive, the
  desktop asks you (deny, allow once, always allow). Answers are listed in
  Settings › Permissions.

### Nashi Spatial (off by default)

- Phase 1: windows become surfaces arranged by the desktop — Focus,
  Coexistence (side by side) and Dormant.
- Phase 2: surfaces without title bars, with a small controls pill.
- Phase 3: the ask bar and Airi can move, enlarge, put to sleep and bring back
  surfaces.
- Turn it on in Settings › Windows or with Meta+Shift+E.

### Apps

- **Nashi Web**: web pages without address bar or tabs, opened from the ask
  bar. Logins are kept between sessions, login popups stay attached to their
  page, and downloads are notified.
- **Nashi Torrent**: magnet links and torrent files.
- Media: full screen, new controls.
- Terminal, Media and Files: big source files split into smaller parts (no
  visible change).

### Packaging

- The `[nashi]` pacman repository is signed; the `nashi-keyring` package
  installs the key.
- One package with the whole desktop; personal folders created at first login.
- The installer enables `[multilib]` by default.
- Package versions now follow the project version
  (`0.2.0.r<commits>.g<hash>`).
- Interface tests for the ask bar (Qt Quick Test), run in CI with the rest.

## 0.1.0 — 2026-12-07

First usable version.

- Nashi DE on KWin: dock and launcher, top bar, quick settings, notifications,
  clipboard history, Alt+Tab switcher, touchpad gestures, lock screen.
- Own apps built on a shared kit: Files, Terminal (without Konsole), Editor,
  Notes, Calculator, Screenshot, Settings, Calendar, Photos, Media, PDF,
  Archive, Disks, System Monitor, USB key writer.
- English and French translations; dates and numbers follow the locale.
- Keyboard and screen reader support in the kit, the launcher and the
  notifications.
- Live ISO with `nashi-install`, Wi-Fi, Bluetooth and audio output choice.
- `[nashi]` pacman repository published by GitHub Actions; CI build and tests
  on every push.
