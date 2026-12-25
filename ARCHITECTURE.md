# Architecture

How Nashi OS is put together, and where to look. This describes what the code
does today; ideas for later are in [ROADMAP.md](ROADMAP.md).

## The idea in one line

**Airi understands, Core validates and executes, Calme presents.**

- **Airi** turns a sentence into a *request* ("volume.set" 30). It has no
  language model: rules, dictionaries and typo tolerance.
- **Nashi Core** is the only thing that acts. A request runs only if a
  registered *capability* handles it. No sentence is ever run as a command.
- **Calme** is the shell: it shows the answer, asks for confirmation, draws
  temporary controls. It decides nothing.

In other words, Airi is Nashi's assistant (the part that understands) and Core
is its action engine (the part that does). Airi has no power of her own over
the system: remove her and the line, apps and programs still reach Core;
remove Core and she can understand but nothing happens.

The same action goes through the same code whether it comes from the line,
Airi, an app or another program.

## Airi's phases

Airi was rebuilt from a Python and Electron chatbot into a native assistant,
following a plan in six phases. Whatever the phase, she works locally, offline and
without any language model.

| Phase | Content | Where it stands |
|---|---|---|
| 1. Native foundations | C++ and QML instead of Python and Electron; memory and personality carried over | done |
| 2. Native understanding | intent and action engines, French and English, context, several requests in one | done |
| 3. System integration | D-Bus service, Settings, pacman package | done |
| 4. Voice | local recognition and speech, microphone that can be turned off | to build (R44) |
| 5. Validation | T01 to T09: intents, system commands, languages, ambiguity, safety, RAM and CPU, old data, real install, no network and no model | to do (R47) |
| 6. Optional model | `llama.cpp` and models installed separately, loaded on demand; never required | to build (R45) |

## Processes

| Process | What it is | Where |
|---|---|---|
| `nashi-desktop` | The shell (Calme), Nashi Core, Nashi Spatial and the KWin bridge, in one process | `src/`, `ui/` |
| `nashi-airi` | Airi as a D-Bus service (`org.nashi.Airi`) | `apps/airi/` |
| surfaces and apps | One process each: Places, Reader, Workshop, Editor, Terminal, Settings… | `apps/` |
| KWin | The compositor, with a Nashi script and a transition effect | `kwin/` |
| session supervisor | Starts the shell and restarts it if it stops | `session/` |
| greeter | The login screen, on greetd | `apps/greeter/`, `session/login/` |

Nashi runs on KWin and Wayland **without the Plasma desktop**.

## Layers

```
 you ─ the line · voice · a surface · a shortcut · an app
        │
   Airi (intent engine)      sentence → request
        │
   Nashi Core                request → capability → action
        │                    permissions · confirmation · journal · undo
   capabilities              system · desktop · machine · devices · web · settings
        │
   Calme (ui/)               answers · confirmations · ephemeral controls
```

### Nashi Core — `src/core/`

- `nashicore` receives a request, finds the capability that handles it
  (`capability.h`), asks for a yes when it is *sensitive* (shutting down,
  closing apps), runs it, remembers it for "undo" and announces the result.
- A **capability** is a plain struct: the request kinds it handles, which of
  them are sensitive, a `run` function (or `runLater`, for what waits on
  another program: the desktop never blocks), and optionally how to answer in the
  line and which temporary controls it can show. Modules register theirs; nothing
  else executes.
- `coreservice` publishes Core on D-Bus (`org.nashi.Core`) for Airi
  and other programs. Nashi's own components are *trusted* and ask their own
  questions; any other program goes through `permissions`: except for a short
  list of harmless requests (`Permissions::harmless`), the user answers in the
  desktop, once or "always" (`permissionstore`, also editable in
  Settings › Permissions). Conversation calls (`Ask`, `Answer`, `Resolve`) are
  refused to them.
- `journal` records what Nashi did, who asked and why, with undo when
  possible. `activities` keeps what you work on; spaces are apart (KWin script `nashi-bridge`). `memory` is the 90-day record of
  what you worked on. `objects` resolves "this" and its verbs. All of it stays
  on the computer, in files only you can read.

### Capabilities

Each module registers its capabilities in Core at startup (`src/main.cpp`):

| Module | About |
|---|---|
| `src/core/system*.cpp` | the system: session, apps and windows, bulk actions, and the controls (sound, display, power, Bluetooth, network…) |
| `src/core/settingscapabilities` | settings, shown as ephemeral controls |
| `src/desktopcapabilities` | agenda, notes, PDF, calculator, tables and pages, photos |
| `src/machinecapabilities` | the machine (CPU, memory) and its busy processes |
| `src/devicecapabilities` | disks, keys, torrents |
| `src/core/webcapabilities` | sites and searches, in the default browser |

Every kind of request is listed once, in `src/core/actionregistry.cpp`, with
its journal text and whether another program may do it without asking.
`tst_actionregistry` fails when the code, a rule or a lexicon names one that is
not there.

Adding a verb means adding it to the registry and to a capability, a pattern to the
dictionaries in `apps/airi/intents/{fr,en}.json`, and a test.

### Airi — `apps/airi/`

- `intents/` is the intent engine, a small static library (`nashi-intents`):
  normalisation, regular expressions and synonyms read from the dictionaries,
  tolerance to typos. The line uses it directly; the Airi service uses the same
  code.
- `airiservice` exposes it on D-Bus. Only the desktop may hand it a sentence,
  otherwise another program could make it answer "yes" for the user.
- A local language model, if one comes, would sit *behind* this engine as an
  optional fallback. Nothing depends on it.

### Calme — `ui/`

QML. `Calme.qml` holds the shell's language (a font, durations, the line);
the colours come from the kit. `AskBar.qml` is the line (`AiriLight.qml` its
light, `AskActions.qml` the quick actions, `AskLists.qml` the background apps,
clipboard and notifications, `AskRow.qml` one answer), `EphemeralWindow.qml`
draws the temporary controls from the few forms a capability declares
(`src/core/controls.h`: level, switch, choice, list, info), `RestScreen.qml` is
the screen at rest, `PermissionPrompt.qml` and `JournalWindow.qml` show
permissions and the journal. Apps declare controls too: `AppControls` (kit)
publishes them as JSON on D-Bus (`org.nashi.Controls.*`), `AppControlsClient`
reads them, and the `desktop.appcontrols` capability turns each gesture into
a request carrying the app's instance, so it can only reach the app that
declared it.

### Nashi Spatial and the KWin bridge — `src/spatial/`, `kwin/`

`kwin/nashi-bridge` is a script inside KWin that sends the windows to the
desktop (`org.nashi.Desktop`, `/KWinBridge`, only KWin may call it) and places
them when asked. `spatiallogic` decides the layout without talking to KWin;
`spatialcontroller` connects it to the bridge. `kwin/effects/nashi-morph` is
the surface transition, loaded only with Spatial. `kwin/effects/nashi-corners`
is a C++ effect that gives third-party windows without a title bar Nashi's
rounded corners (KWin's own `Window::setBorderRadius` does the clipping) and
outlines the active window in the accent when several are visible; it is
built against the installed KWin and must be rebuilt when KWin changes.

Hibernation (phase 4) lives in `src/core/activities.cpp`, next to what an
activity keeps: a hibernated surface is an activity item marked `hibernated`
(what it showed and where), its window is closed, and waking it relaunches
it the way resuming an activity does. Only Nashi apps alone in their process
can hibernate; a terminal with a running program cannot.

## The kit — `kit/`

`NashiKit` is a static QML module every app and the shell link. It holds the
palette and metrics (`Theme.qml`), the shared components (`N*.qml`: window,
button, text field, dialog, file dialog, menus…, and `NCorner`/`NVerbs` used by
the surfaces), the file browser, the translations loader, `aura` (Airi's light),
`sky` (the desktop's sky, drawn from `sun.h` and `src/weather`),
and two small services. Every text size goes through `Theme.scaled()` (or
`Theme.fontBody` and the like), which follows the text size setting; anything
clickable that is not a button carries an `NPress`, which makes it work from the
keyboard too:

- `openfiles`: an app says what it shows; the shell reads it to resume
  activities.
- `positions`: where you were in a PDF, a film, a text file.

`style/` is a Qt style plugin so third-party Qt apps match Calme; `kit/gtktheme`
does the same for GTK 3 and 4 and Firefox.

## Surfaces and apps — `apps/`

Three surfaces answer three intentions, and share the kit and Core:

| Surface | Intention | |
|---|---|---|
| Places (`apps/places`) | find | files, folders, archives, disks, keys |
| Reader (`apps/reader`) | consult | PDF, images, films, music |
| Workshop (`apps/workshop`) | create | pages (`.odt`) and tables (`.ods`) |

They are reached from the line, activities and recent files. The Reader hands any `.odt` or
`.ods` to the Workshop. The Workshop publishes the table or page you touched last
(`org.nashi.Table`) so the line can sort, filter or export it.

Other apps: Editor, Terminal (its own, without Konsole), Settings, Notes,
Calendar, Shot, Torrent, Install.

Settings, the largest, has one folder per domain (`network/`, `display/`,
`input/`…), each holding its pages and the C++ behind them. A domain uses only its
own files and `common/`; `home/` lists the pages. A new page goes in its domain,
in `apps/settings/CMakeLists.txt`, in `home/Main.qml` and in
`src/core/settingspages.h`, which the line reads (`tst_core` compares the two).

Libraries with no app of their own live in `libs/`: `archive`, `disks`, `usb`
and `monitor`, used by Places, the desktop and the line.

Each app has its own `CMakeLists.txt`, its translations in `i18n/` and a
`.desktop` file. Logic that can be tested without a screen lives in plain C++
classes (`placelogic`, `linewords`, `tabledocument`…), the QML only draws.

## Session — `session/`

`startnashi` and `nashi-session-run` prepare the environment; the supervisor
starts the shell and restarts it if it stops. A Wayland session
entry makes "Nashi DE" appear in greetd's list.

## Tests — `tests/`

`cmake --build build && ctest --test-dir build`. Most tests are logic tests
(Qt Test). Core's permissions run on a private D-Bus; the line is tested in
QML with fake desktop objects (`tests/askbar/`). Tests must never touch the real
session's configuration, shortcuts or notifications.

To look for memory errors, build apart with
`cmake -S . -B build-asan -DNASHI_SANITIZE=ON` and run the same tests; CI does it
on every push, with warnings as errors (`-DNASHI_WERROR=ON`).

`tools/lint/` holds the static checks, run by CI without holding back publication:
`shellcheck.sh`, `cppcheck.sh` and `qml.sh` (qmllint, which needs a built tree and
only fails on a kind of remark not already known to be noise).

## Rules the code follows

- **One implementation per action**, behind a capability.
- **Nothing runs from free text.** Only a registered capability executes.
- **No model required.** Simple requests never load one.
- **Private by default.** Nothing leaves the computer; activity data is local,
  readable only by you, and expires.
- **Sensitive actions ask first**, and what Nashi did for you is in the journal.
- **Complexity appears when needed.** Surfaces appear on demand; no permanent
  toolbar.

## Known limits

- Core runs inside `nashi-desktop`, by choice: the line queries it at every
  keystroke. If the shell crashes, so does Core; the supervisor brings both back
  in about half a second and windows stay open. Unread notifications, the undo
  list and the request in progress are lost.
- The intent engine is rule-based: a sentence nobody wrote a rule for is not
  understood.
- Nashi is a personal project tested on one laptop and one desktop PC.
