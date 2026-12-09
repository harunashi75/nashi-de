.pragma library

// Demandes avec une valeur, comprises par la barre : « volume 30 »,
// « luminosité 60 », « accent menthe ». Des règles simples, sans IA.

const accents = {
    lilas: "lilac", lavande: "lilac", lilac: "lilac",
    menthe: "mint", mint: "mint",
    rose: "rose",
    ciel: "sky", sky: "sky",
    soleil: "sun", sun: "sun"
}

// Minuscules sans accents
function simplify(text) {
    return text.toLowerCase().normalize("NFD").replace(/[̀-ͯ]/g, "").trim()
}

// { kind: "volume" | "brightness", value: 0-100 }, { kind: "accent",
// value: nom de palette }, { kind: "newspace", value: nom (peut être vide) },
// { kind: "pdfpage", value: numéro }, { kind: "pdfsearch", value: mot },
// { kind: "extract", value: début du nom de l'archive },
// { kind: "capture", value: "screen" | "region" | "window" },
// { kind: "playpause" | "cinema" | "subtitles" | "time" | "agenda" |
// "system" | "wifi" }, ou null
function parse(text) {
    // Le nom garde ses majuscules et ses accents
    const space = text.trim().match(/^(?:nouvel espace|nouveau espace|new space)(?:\s+(.+))?$/i)
    if (space)
        return { kind: "newspace", value: (space[1] ?? "").trim().slice(0, 24) }
    const words = simplify(text).replace(/\s*%$/, "")
    const found = parseKeyword(text, words)
    if (found)
        return Object.assign({ value: "" }, found)
    let match = words.match(/^(?:volume|son|sound)\s+(?:a\s+|to\s+)?(\d{1,3})$/)
    if (match)
        return { kind: "volume", value: Math.min(100, Number(match[1])) }
    match = words.match(/^(?:luminosite|brightness)\s+(?:a\s+|to\s+)?(\d{1,3})$/)
    if (match)
        return { kind: "brightness", value: Math.max(5, Math.min(100, Number(match[1]))) }
    match = words.match(/^accent\s+([a-z]+)$/)
    if (match && accents.hasOwnProperty(match[1]))
        return { kind: "accent", value: accents[match[1]] }
    return null
}

// Demandes sans valeur numérique : un mot, ou un verbe et son complément
function parseKeyword(text, words) {
    let match = words.match(/^page\s*(\d{1,5})$/)
    if (match)
        return { kind: "pdfpage", value: Number(match[1]) }
    // Le mot cherché garde ses majuscules et ses accents
    match = text.trim().match(/^(?:cherche[rz]?|search(?: for)?)\s+(?:[«"“]\s*)?(.+?)(?:\s*[»"”])?\s+(?:dans|in)\s+(?:le|la|mon|ma|ce|cette|the|my|this)?\s*(?:rapport|pdf|document)s?$/i)
    if (match)
        return { kind: "pdfsearch", value: match[1].trim() }
    match = words.match(/^(?:extrais|extraire|extract|decompresse|decompresser)\s+(.+)$/)
    if (match)
        return { kind: "extract", value: match[1].trim() }
    match = words.match(/^(?:capture|capturer|screenshot|screen ?shot)(?:\s+(.+))?$/)
    if (match) {
        const what = match[1] ?? ""
        return { kind: "capture", value: /zone|region|area/.test(what) ? "region"
            : /fenetre|window/.test(what) ? "window" : "screen" }
    }
    if (/^(?:plein ecran|cinema|fullscreen|full screen)$/.test(words))
        return { kind: "cinema" }
    if (/^(?:sous-?titres?|subtitles?)$/.test(words))
        return { kind: "subtitles" }
    if (/^(?:pause|play|lecture|reprends?|reprendre|resume|reprends? la (?:musique|lecture)|mets? (?:la |en )?pause)$/.test(words))
        return { kind: "playpause" }
    if (/^(?:heure|date|quelle heure|quel jour|quelle date|time|what time)\b/.test(words))
        return { kind: "time" }
    if (/^(?:agenda|aujourd.?hui|rendez-?vous|today|schedule)$/.test(words))
        return { kind: "agenda" }
    if (/^(?:cpu|lent|lente|ram|memoire|memory|processus|process|slow)$/.test(words))
        return { kind: "system" }
    if (/^(?:wi-?fi|reseau|reseaux|internet|network)$/.test(words))
        return { kind: "wifi" }
    return null
}
