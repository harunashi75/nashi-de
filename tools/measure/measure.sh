#!/bin/bash
# Mesure la session Nashi en cours : démarrage, mémoire, processeur au repos,
# batterie. Ne fait que lire (/proc, /sys, systemd-analyze).
#
#   tools/measure/measure.sh [secondes]    (30 par défaut)
#
# Ne touche à rien pendant la mesure : elle dit ce que coûte un bureau au repos.
# Les résultats notés : docs/MESURES.md
set -u
export LC_ALL=C

seconds=${1:-30}
case $seconds in
    ''|*[!0-9]*|0) echo "Usage : $0 [secondes]" >&2; exit 2 ;;
esac

ticks=$(getconf CLK_TCK)
mine() { pgrep -u "$(id -u)" "$@"; }

shell=$(mine -o -x nashi-desktop)
if [ -z "$shell" ]; then
    echo "Pas de session Nashi en cours (nashi-desktop introuvable)." >&2
    exit 1
fi

# Le bureau, KWin et ce que la session démarre avec eux. Les noms du noyau
# s'arrêtent à 15 caractères.
pids=()
for name in kwin_wayland Xwayland nashi-desktop nashi-session-s nashi-places nashi-airi \
            org_kde_powerde polkit-kde-auth xembedsniproxy kglobalacceld; do
    for pid in $(mine -x "$name"); do pids+=("$pid"); done
done

# Champs de /proc/<pid>/stat après le nom : 12 et 13 = temps processeur,
# 20 = départ, en tics depuis le démarrage de la machine
stat_fields() { local s; s=$(cat "/proc/$1/stat" 2>/dev/null) || return 1; echo "${s##*) }"; }
cpu_ticks() { stat_fields "$1" | awk '{ print $12 + $13 }'; }
started() { stat_fields "$1" | awk -v hz="$ticks" '{ printf "%.2f", $20 / hz }'; }
# Réveils de tous les fils d'exécution
wakeups() { cat /proc/"$1"/task/*/status 2>/dev/null | awk '/^voluntary/ { n += $2 } END { print n + 0 }'; }

echo "== Démarrage"
systemd-analyze 2>/dev/null | head -1
kwin=$(mine -o -x kwin_wayland)
ready=$(ls -t "${XDG_RUNTIME_DIR:-/nonexistent}"/nashi-session-*/shell-ready 2>/dev/null | head -1)
if [ -n "$kwin" ]; then
    awk -v k="$(started "$kwin")" -v d="$(started "$shell")" \
        'BEGIN { printf "KWin -> nashi-desktop lancé : %.2f s\n", d - k }'
    if [ -n "$ready" ]; then
        # btime est arrondi à la seconde : l'heure de départ se calcule
        # depuis l'heure et la durée de marche actuelles
        awk -v now="$(date +%s.%N)" -v up="$(cut -d' ' -f1 /proc/uptime)" \
            -v k="$(started "$kwin")" -v r="$(stat -c %.Y "$ready")" \
            'BEGIN { printf "KWin -> bureau prêt : %.2f s\n", r - (now - up + k) }'
    fi
fi

declare -A cpu wake
for pid in "${pids[@]}"; do cpu[$pid]=$(cpu_ticks "$pid"); wake[$pid]=$(wakeups "$pid"); done
sleep "$seconds"

echo
echo "== Au repos, sur $seconds s (100 % = un cœur ; PSS : mémoire, sans compter deux fois le partagé)"
printf '%-18s %8s %11s %9s %9s\n' processus cpu réveils/s PSS RSS
total=0
for pid in "${pids[@]}"; do
    now=$(cpu_ticks "$pid"); [ -n "$now" ] || continue
    # KWin protège sa mémoire : seul son RSS se lit
    pss=$(awk '/^Pss:/ { printf "%d", $2 / 1024 }' "/proc/$pid/smaps_rollup" 2>/dev/null)
    rss=$(awk '/^VmRSS/ { printf "%d", $2 / 1024 }' "/proc/$pid/status")
    total=$((total + ${pss:-$rss}))
    awk -v n="$(cat "/proc/$pid/comm")" -v c=$((now - ${cpu[$pid]})) -v hz="$ticks" -v s="$seconds" \
        -v w=$(($(wakeups "$pid") - ${wake[$pid]})) -v p="${pss:-?}" -v r="$rss" \
        'BEGIN { printf "%-18s %6.1f %% %9.0f %6s Mo %6s Mo\n", n, 100 * c / hz / s, w / s, p, r }'
done
echo "Total : $total Mo (PSS, ou RSS quand le PSS ne se lit pas)"

echo
echo "== Batterie"
found=
for battery in /sys/class/power_supply/*; do
    [ "$(cat "$battery/type" 2>/dev/null)" = Battery ] || continue
    # Les batteries de souris et de casque ont la portée « Device »
    [ "$(cat "$battery/scope" 2>/dev/null)" = Device ] && continue
    found=1
    power=$(cat "$battery/power_now" 2>/dev/null)
    if [ -z "$power" ]; then
        power=$(awk -v a="$(cat "$battery/current_now" 2>/dev/null)" -v v="$(cat "$battery/voltage_now" 2>/dev/null)" \
            'BEGIN { printf "%d", a * v / 1e6 }')
    fi
    awk -v n="${battery##*/}" -v s="$(cat "$battery/status")" -v c="$(cat "$battery/capacity")" -v p="$power" \
        'BEGIN { printf "%s : %s, %s %%, %.1f W\n", n, s, c, p / 1e6 }'
    [ "$(cat "$battery/status")" = Discharging ] || echo "  (débranche le secteur pour mesurer la consommation)"
done
[ -n "$found" ] || echo "Pas de batterie sur cette machine."
