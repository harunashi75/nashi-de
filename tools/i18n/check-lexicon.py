#!/usr/bin/env python3
"""Lexiques d'Airi (apps/airi/intents/lexicon/<langue>.json) et ses voix
(apps/airi/voice/<langue>.json) : ce que chaque langue couvre par rapport
au français, la référence.

    tools/i18n/check-lexicon.py

Échoue si un lexique est mal formé : JSON illisible, action inconnue du
français, trou ({value}, {number}) qui ne correspond pas à celui du
français. Affiche, sans échouer, les actions qu'une langue n'a pas encore.
Dans GitHub Actions, le tableau va aussi dans le résumé de la tâche.
"""
import json
import os
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
folder = root / "apps/airi/intents/lexicon"
reference = "fr"
holes = re.compile(r"\{[a-z]+\}")
known_holes = {"{value}", "{number}"}


def load(path):
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        phrases = data["phrases"]
        assert isinstance(phrases, dict)
        return phrases
    except (OSError, ValueError, KeyError, AssertionError) as error:
        print(f"ERREUR {path.name} : illisible ({error})")
        return None


def sections(path):
    """Les mots de la ligne : ceux qui trouvent une action, et ses listes."""
    data = json.loads(path.read_text(encoding="utf-8"))
    return {name: data.get(name, {}) for name in ("words", "lists")}


def holes_of(phrases):
    """Les trous qu'une action attend : l'union de ceux de ses phrases."""
    return {key: {h for p in value for h in holes.findall(p)} for key, value in phrases.items()}


lexicons = {}
failed = False
for path in sorted(folder.glob("*.json")):
    phrases = load(path)
    if phrases is None:
        failed = True
        continue
    lexicons[path.stem] = phrases

if reference not in lexicons:
    sys.exit(f"Le lexique de référence ({reference}.json) manque ou est illisible.")

ref = lexicons[reference]
ref_line = sections(folder / f"{reference}.json")
ref_holes = holes_of(ref)
rows = []
for language, phrases in lexicons.items():
    problems = []
    for key, value in phrases.items():
        if key not in ref:
            problems.append(f"action inconnue du français : {key}")
            continue
        if not isinstance(value, list) or not all(isinstance(p, str) and p.strip() for p in value):
            problems.append(f"{key} : une liste de phrases non vides est attendue")
            continue
        unknown = {h for p in value for h in holes.findall(p)} - known_holes
        if unknown:
            problems.append(f"{key} : trou inconnu {sorted(unknown)}")
        for phrase in value:
            found = set(holes.findall(phrase))
            if ref_holes[key] and found != ref_holes[key]:
                problems.append(f"{key} : « {phrase} » doit contenir {sorted(ref_holes[key])}")
            if not ref_holes[key] and found:
                problems.append(f"{key} : « {phrase} » ne devrait pas avoir de trou")
    line = sections(folder / f"{language}.json")
    for name, entries in line.items():
        for key, value in entries.items():
            if key not in ref_line[name]:
                problems.append(f"{name} : clé inconnue du français : {key}")
            elif not isinstance(value, list) or not all(isinstance(p, str) and p.strip() for p in value):
                problems.append(f"{name}.{key} : une liste de mots non vides est attendue")
    for message in problems:
        print(f"ERREUR {language}.json : {message}")
        failed = True
    covered = sum(1 for key in ref if phrases.get(key))
    missing = [key for key in ref if not phrases.get(key)]
    missing += [f"{name}.{key}" for name, entries in ref_line.items() for key in entries if not line[name].get(key)]
    count = sum(len(v) for v in phrases.values() if isinstance(v, list))
    rows.append((language, covered, len(ref), count, missing))

table = ["| Langue | Actions couvertes | Phrases |", "|---|---:|---:|"]
for language, covered, total, count, missing in rows:
    table.append(f"| `{language}` | {covered}/{total} ({100 * covered // total} %) | {count} |")
print("\n".join(table))
for language, covered, total, count, missing in rows:
    if missing and language != reference:
        print(f"\n{language} : il manque {', '.join(missing)}")

# Ses voix : { situation: { registre: [phrases] } }. Une situation absente
# se dit en anglais ; une situation ou un registre inconnus du français,
# ou un trou autre que {user}, {name}, {topic}, sont des erreurs.
voice_folder = root / "apps/airi/voice"
voice_holes = {"{user}", "{name}", "{topic}"}
voices = {}
for path in sorted(voice_folder.glob("*.json")):
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
        assert isinstance(data, dict)
        voices[path.stem] = data
    except (OSError, ValueError, AssertionError) as error:
        print(f"ERREUR voix {path.name} : illisible ({error})")
        failed = True
voice_table = ["| Langue | Situations | Phrases |", "|---|---:|---:|"]
if reference in voices:
    ref_voice = voices[reference]
    registers = {r for situation in ref_voice.values() for r in situation}
    for language, voice in voices.items():
        count = 0
        for situation, by_register in voice.items():
            if situation not in ref_voice:
                print(f"ERREUR voix {language}.json : situation inconnue du français : {situation}")
                failed = True
                continue
            if not isinstance(by_register, dict):
                print(f"ERREUR voix {language}.json : {situation} : registres attendus")
                failed = True
                continue
            for register, phrases in by_register.items():
                if register not in registers:
                    print(f"ERREUR voix {language}.json : {situation} : registre inconnu {register}")
                    failed = True
                if not isinstance(phrases, list) or not all(isinstance(p, str) and p.strip() for p in phrases):
                    print(f"ERREUR voix {language}.json : {situation}.{register} : phrases non vides attendues")
                    failed = True
                    continue
                count += len(phrases)
                for phrase in phrases:
                    unknown = set(holes.findall(phrase)) - voice_holes
                    if unknown:
                        print(f"ERREUR voix {language}.json : « {phrase} » : trou inconnu {sorted(unknown)}")
                        failed = True
        covered = sum(1 for situation in ref_voice if situation in voice)
        voice_table.append(f"| `{language}` | {covered}/{len(ref_voice)} | {count} |")
    print("\n" + "\n".join(voice_table))
else:
    print(f"La voix de référence ({reference}.json) manque.")
    failed = True

summary = os.environ.get("GITHUB_STEP_SUMMARY")
if summary:
    with open(summary, "a", encoding="utf-8") as out:
        out.write("### Lexiques d'Airi\n" + "\n".join(table) + "\n")
        out.write("\n### Voix d'Airi\n" + "\n".join(voice_table) + "\n")

sys.exit(1 if failed else 0)
