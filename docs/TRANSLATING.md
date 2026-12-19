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
| What Airi understands and says (French and English only, see below) | `apps/airi/intents/`, `apps/airi/voice/` |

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

Airi is not open to new languages yet: it understands and speaks only
French and English, and uses English with any other interface language.
Adding a language to Airi needs code first (roadmap B5.6); the interface
can be translated without waiting for it.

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
