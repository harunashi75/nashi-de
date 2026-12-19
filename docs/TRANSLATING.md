# Translating Nashi

Nashi is written in **French**: the text you see in the code is the French
original. Every other language is a translation catalog kept in this
repository, and translations arrive as pull requests, like code. No account
on an outside translation service is needed.

## Where the text is

| What | Files |
|---|---|
| The desktop (shell, line, controls) | `i18n/nashi-desktop_<lang>.ts` |
| Shared components | `kit/i18n/nashi-kit_<lang>.ts` |
| Each app (Settings, Places, Reader…) | `apps/<app>/i18n/nashi-<app>_<lang>.ts` |
| What Airi understands | `apps/airi/intents/lexicon/<lang>.json` (see "Teaching Airi a language") |
| What Airi says | the same `.ts` catalogs as the interface (her answers go through `tr()`) |

The `.ts` files are Qt translation catalogs (XML). The `_fr.ts` catalogs
only hold French plural forms: there is nothing to translate in them.

## Translating an existing language

1. Open a catalog in **Qt Linguist** (`/usr/lib/qt6/bin/linguist`, from the
   `qt6-tools` package), or in any editor that understands `.ts` files.
2. Translate the entries marked as unfinished. Linguist shows where each
   one is used; the comments in the code often say what a sentence is for.
3. Mark them as done, save, and open a pull request with the `.ts` files.

To see what is left in every catalog:

    tools/i18n/check-catalogs.sh build

## Adding a language

1. Add its code to `I18N_TRANSLATED_LANGUAGES` in the top `CMakeLists.txt`
   (for example `en es`).
2. Create the catalogs:

       cmake -S . -B build
       cmake --build build --target update_translations

   Each app gets a new `nashi-<app>_<lang>.ts` with every entry unfinished.
3. Translate them, starting with the installer (`apps/install`), the desktop
   and Settings: they are what a new user sees first.
4. Open a pull request. Please ask a native speaker to read it over: machine
   translation alone is not accepted.

Once built, the language shows up by itself in Settings › Region › "Nashi
language" (it is listed because `nashi-kit_<lang>.qm` exists). That choice is
separate from the system `LANG`: Nashi windows switch at once, without
logging out, and everything else keeps the system language. To try a
catalog, pick it there and watch the open windows change.

Airi's own words are translated in the same catalogs. What she
*understands* is a separate small file, described next.

## Teaching Airi a language

Airi has no language model: she recognizes phrases. For a new language she
needs one JSON file, no code:

    apps/airi/intents/lexicon/<lang>.json

    { "language": "ja",
      "phrases": {
        "volume.up":   ["音量を上げて", "もっと大きく"],
        "wifi.off":    ["Wi-Fiを切って"],
        "volume":      ["音量を{number}にして"],
        "app.open":    ["{value}を開いて"] } }

- Each **key** is an action of the system (`volume.up`, `wifi.off`, `session.lock`…).
  Keys are the same in every language; do not rename them.
- Under each key, list **every way you would say it**: short, long,
  polite, slangy, "it's too quiet" for `volume.up`. The more, the better.
- `{value}` stands for the rest of the sentence (an app, a search…) and
  `{number}` for a number. Use them exactly where the French file does.
- A phrase is matched as a whole, ignoring capitals and accents. Words
  are not split, so languages written without spaces work too.
- Names of apps are **not** needed: "open {value}" finds an application by
  its name in the menu language, by its original name, or by the keywords
  of its `.desktop` file, which already carry the translations of its
  authors. Settings panels (sound, display, Bluetooth…) have their own
  keys (`panel.sound`…): write how you ask for them.

The French file (`fr.json`) is the reference: every action there should be
covered. To see what a language is missing:

    tools/i18n/check-lexicon.py

It lists the missing actions, and fails on malformed files (unknown action,
wrong `{value}`). The CI runs it and shows the coverage of each language.
Start with the actions that matter most and add the rest over time: a
partly covered language works, and Airi asks about whatever she does not
understand.

### What if a sentence is not in the file?

Airi says she did not understand, shows the list of everyday actions in the
interface language, and the user picks one, or says it another way. She
remembers the sentence in a personal file (`learned.json`) and understands it
next time, even if the language has no lexicon at all. The user can see and
remove these in Settings › Airi.

## Rules

- Keep the placeholders: `%1`, `%2`, `%n` must stay in the translation,
  in any order the sentence needs.
- Keep the tone: Nashi speaks simply, in short sentences, and Airi uses the
  familiar "you" (*tu* in French).
- Don't translate names: Nashi, Airi, Calme, Atelier, Lieux.
- Text that doesn't fit, or a sentence that can't be translated without
  its context: say so in the pull request rather than shortening it.

## For developers

After adding, changing or removing any text in the code (`tr()`, `qsTr()`),
update the catalogs and commit the `.ts` files with your change:

    cmake --build build --target update_translations

The CI runs `tools/i18n/check-catalogs.sh`: it fails when a catalog is out of
date with the code, and lists what is left to translate in the job summary
(without failing).
