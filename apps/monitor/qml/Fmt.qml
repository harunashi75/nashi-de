pragma Singleton

import QtQuick

// Formatage des mesures, dans la langue du système
QtObject {
    readonly property var locale: Qt.locale()

    function number(value, decimals) {
        return value.toLocaleString(locale, "f", decimals)
    }

    function size(bytes) {
        const units = [qsTr("o"), qsTr("Kio"), qsTr("Mio"), qsTr("Gio"), qsTr("Tio")]
        let unit = 0
        while (bytes >= 1024 && unit < units.length - 1) {
            bytes /= 1024
            ++unit
        }
        return number(bytes, unit < 2 || bytes >= 100 ? 0 : 1) + " " + units[unit]
    }

    function rate(bytesPerSecond) {
        return size(bytesPerSecond) + "/s"
    }

    // Débits réseau : en bits par seconde, comme les opérateurs
    function bitRate(bytesPerSecond) {
        const units = ["b/s", "Kb/s", "Mb/s", "Gb/s"]
        let value = bytesPerSecond * 8
        let unit = 0
        while (value >= 1000 && unit < units.length - 1) {
            value /= 1000
            ++unit
        }
        return number(value, unit === 0 || value >= 100 ? 0 : 1) + " " + units[unit]
    }

    // « 50 % » en français, « 50% » en anglais ; entier sans decimals
    function percent(value, decimals) {
        return qsTr("%1 %").arg(decimals === undefined ? Math.round(value) : number(value, decimals))
    }

    function frequency(mhz) {
        return mhz >= 1000 ? number(mhz / 1000, 2) + " GHz" : Math.round(mhz) + " MHz"
    }

    function temperature(celsius) {
        return Math.round(celsius) + " °C"
    }

    function duration(seconds) {
        const days = Math.floor(seconds / 86400)
        const rest = Math.floor(seconds % 86400)
        const pad = value => (value < 10 ? "0" : "") + value
        const time = pad(Math.floor(rest / 3600)) + ":" + pad(Math.floor(rest % 3600 / 60))
            + ":" + pad(rest % 60)
        return days > 0 ? qsTr("%1 j %2").arg(days).arg(time) : time
    }

    // Plus grand nombre « rond » (1, 2, 5, 10…) au moins égal à la valeur
    function niceMax(value) {
        if (value <= 0)
            return 1
        const power = Math.pow(10, Math.floor(Math.log10(value)))
        const mantissa = value / power
        return (mantissa <= 1 ? 1 : mantissa <= 2 ? 2 : mantissa <= 5 ? 5 : 10) * power
    }
}
