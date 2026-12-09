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
// ou null
function parse(text) {
    // Le nom garde ses majuscules et ses accents
    const space = text.trim().match(/^(?:nouvel espace|nouveau espace|new space)(?:\s+(.+))?$/i)
    if (space)
        return { kind: "newspace", value: (space[1] ?? "").trim().slice(0, 24) }
    const words = simplify(text).replace(/\s*%$/, "")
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
