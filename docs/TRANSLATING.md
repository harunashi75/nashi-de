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
| What Airi says | `apps/airi/voice/<lang>.json` (see "Airi's voice"), and the `.ts` catalogs for the rest |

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
  keys (`panel.sound`…): write how you ask for them. A Settings page by
  name ("open network settings") is `settings.page`; the page names are in
  the desktop catalog, their keywords in `words` below.
- A key with a colon carries a fixed value: `capture:region` is "take a
  screenshot of an area", `control:micro` shows the microphone control.
  `table.filter:` (nothing after the colon) is the same action without a
  value ("remove the filter"). When a request is said both with and without
  a `{value}`, put the phrases without it under the `key:` form, as the
  French file does.
- When two phrases could match, the one that recognizes more words around
  `{value}` wins ("open the {value} settings" over "open {value}").
- `talk.crisis` phrases are found anywhere in a sentence, so Airi answers
  with care even inside a longer message. Please write them carefully.

Two other sections of the same file serve the line itself:

    "words": { "lock": ["sperren", "Bildschirm"] },
    "lists": { "clipboard": ["Zwischenablage"] }

- `words` are single words that find a quick action or a Settings page as you
  type, besides its title. Any word you would type for it. A Settings page
  is `settings:<page>` (`settings:sound`), and its words also serve "open
  the … settings".
- `lists` are whole texts that open a list: all apps (`apps`), background apps
  (`tray`), the clipboard history (`clipboard`).

The French file (`fr.json`) is the reference: every action there should be
covered. To see what a language is missing:

    tools/i18n/check-lexicon.py

It lists the missing actions, and fails on malformed files (unknown action,
wrong `{value}`). The CI runs it and shows the coverage of each language.
Start with the actions that matter most and add the rest over time: a
partly covered language works, and Airi asks about whatever she does not
understand.

### Airi's voice

Her answers have their own file per language:

    apps/airi/voice/<lang>.json

    { "greet": { "base": ["Hi, {user}!"], "warm": ["Hi, {user}! Good to see you."] },
      "thanks": { "base": ["You're welcome."] } }

Each situation (`greet`, `thanks`, `sad`…) has registers (`base`, `warm`,
`playful`, `calm`…) and as many phrases as you like in each: she picks one,
never the same twice in a row. `{user}` is the user's first name, `{name}`
hers, `{topic}` something they talked about. Write naturally rather than
word for word: the number of phrases does not have to match French. A
situation you have not written yet is said in English. `check-lexicon.py`
also checks these files.

### What if a sentence is not in the file?

Airi says she did not understand, shows the list of everyday actions in the
interface language, and the user picks one, or says it another way. She
remembers the sentence in a personal file (`learned.json`) and understands it
next time, even if the language has no lexicon at all. The user can see and
remove these in Settings › Airi, which also says when the Nashi language has
no lexicon yet.

## Rules

- Keep the placeholders: `%1`, `%2`, `%n` must stay in the translation,
  in any order the sentence needs.
- Keep the tone: Nashi speaks simply, in short sentences, and Airi uses the
  familiar "you" (*tu* in French).
- Don't translate names: Nashi, Airi, Calme.
- Text that doesn't fit, or a sentence that can't be translated without
  its context: say so in the pull request rather than shortening it.

## For developers

After adding, changing or removing any text in the code (`tr()`, `qsTr()`),
update the catalogs and commit the `.ts` files with your change:

    cmake --build build --target update_translations

The CI runs `tools/i18n/check-catalogs.sh`: it fails when a catalog is out of
date with the code, and lists what is left to translate in the job summary
(without failing).

`tests/tst_translations` (run by `ctest` and the CI) checks every catalog:
the same `%1` as the French text, the right number of plural forms for the
language, no empty text, no text more than three times longer than the
original. English must stay complete: a new French text needs its English
translation in the same commit.
