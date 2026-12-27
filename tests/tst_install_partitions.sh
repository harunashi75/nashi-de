#!/usr/bin/env bash
# Partitionnement de nashi-install-run à côté d'un autre système, sur des
# fichiers image (sgdisk sait les lire sans root). Rien n'est monté ni
# formaté : seule la table de partitions est vérifiée. Puis le crochet de
# mkinitcpio qui déchiffre la racine, le plan manuel et la mise à jour.
#
#   tst_install_partitions.sh <nashi-install-run>
#
# Sans sgdisk (paquet gptfdisk) : test sauté (code 77).

set -uo pipefail

script=${1:?usage : $0 <nashi-install-run>}
command -v sgdisk >/dev/null || { echo "sgdisk absent : test sauté"; exit 77; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
failures=0

ok() { echo "ok    $1"; }
ko() { echo "ÉCHEC $1"; failures=$((failures + 1)); }

# Une ligne de la table : « numéro début fin code »
table() {
    sgdisk -p "$1" | awk '$1 ~ /^[0-9]+$/ { print $1, $2, $3, $6 }'
}

# Le script, chargé dans un sous-shell, sur l'image $1 en mode $2
place() {
    local image=$1 mode=$2 partition=${3:-} esp=${4:-}
    (
        # shellcheck source=/dev/null
        source "$script"
        trap - EXIT
        config[DISK]=$image
        config[MODE]=$mode
        config[PARTITION]=$partition
        config[ENCRYPT]=0
        # lsblk ne lit pas un fichier image : la partition EFI est donnée
        find_esp() { printf '%s' "$esp"; }
        place_beside "$image" 2>/dev/null
        printf 'boot=%s root=%s esp=%s\n' "$boot_part" "$root_part" "$shared_esp"
    )
}

# Windows : EFI 100 Mio, réservé 16 Mio, Windows 30 Gio, puis 33 Gio libres
windows_disk() {
    # Faite une fois puis copiée : sgdisk attend une seconde à chaque écriture
    local image=$1 model=$work/model.img
    if [[ ! -f $model ]]; then
        truncate -s 64G "$model"
        sgdisk -o \
            -n 1:2048:+100M -t 1:ef00 \
            -n 2:0:+16M -t 2:0c01 \
            -n 3:0:+30G -t 3:0700 \
            "$model" >/dev/null
    fi
    cp --sparse=always "$model" "$image"
}

# 1. Dans l'espace libre, à côté de Windows : XBOOTLDR 1 Gio puis le système
image=$work/windows.img
windows_disk "$image"
end_before=$(sgdisk -E "$image")
out=$(place "$image" free "" "${image}1")
rows=$(table "$image")
if grep -q "^4 .* EA00$" <<<"$rows" && grep -q "^5 .* 8304$" <<<"$rows" \
    && grep -q "^1 .* EF00$" <<<"$rows" && grep -q "^3 .* 0700$" <<<"$rows"; then
    ok "espace libre : Windows gardé, démarrage XBOOTLDR et système ajoutés"
else
    ko "espace libre : table inattendue"; echo "$rows"
fi
read -r _ boot_start boot_end _ < <(grep "^4 " <<<"$rows")
read -r _ root_start root_end _ < <(grep "^5 " <<<"$rows")
if (( (boot_end - boot_start + 1) * 512 == 1024 * 1024 * 1024 && root_start == boot_end + 1 \
    && boot_start % 2048 == 0 )); then
    ok "espace libre : 1 Gio de démarrage, aligné, système juste après"
else
    ko "espace libre : tailles ou alignement ($boot_start-$boot_end, $root_start-$root_end)"
fi
if grep -q "esp=${image}1" <<<"$out" && grep -q "boot=${image}4 root=${image}5" <<<"$out"; then
    ok "espace libre : la partition EFI de Windows est gardée"
else
    ko "espace libre : partitions choisies : $out"
fi
if (( root_end == end_before )); then
    ok "espace libre : le système va jusqu'au bout de l'espace libre"
else
    ko "espace libre : le système s'arrête à $root_end au lieu de $end_before"
fi

# 2. À la place d'une partition Linux de 25 Gio, entre Windows et de l'espace libre
image=$work/replace.img
windows_disk "$image"
sgdisk -n 4:0:+25G -t 4:8300 "$image" >/dev/null
read -r _ old_start old_end _ < <(table "$image" | grep "^4 ")
out=$(place "$image" partition "${image}4" "${image}1")
rows=$(table "$image")
read -r _ boot_start _ _ < <(grep "^4 " <<<"$rows")
read -r _ _ root_end _ < <(grep "^5 " <<<"$rows")
if grep -q "^4 .* EA00$" <<<"$rows" && grep -q "^5 .* 8304$" <<<"$rows" \
    && (( boot_start == old_start && root_end == old_end )); then
    ok "partition remplacée : Nashi prend exactement sa place"
else
    ko "partition remplacée : table inattendue ($old_start-$old_end)"; echo "$rows"
fi
if grep -q "^3 .* 0700$" <<<"$rows"; then
    ok "partition remplacée : Windows n'est pas touché"
else
    ko "partition remplacée : Windows a disparu"
fi

# 3. Un disque GPT de données sans partition EFI : Nashi crée la sienne
image=$work/data.img
truncate -s 64G "$image"
sgdisk -o -n 1:2048:+20G -t 1:8300 "$image" >/dev/null
out=$(place "$image" free "" "")
rows=$(table "$image")
if grep -q "^2 .* EF00$" <<<"$rows" && grep -q "^3 .* 8304$" <<<"$rows" && grep -q "esp= *$" <<<"$out"; then
    ok "sans EFI : une partition EFI est créée pour Nashi"
else
    ko "sans EFI : table inattendue"; echo "$rows"; echo "$out"
fi

# 4. Pas assez de place : rien n'est écrit
image=$work/full.img
windows_disk "$image"
sgdisk -n 4:0:+20G -t 4:8300 "$image" >/dev/null
before=$(table "$image")
out=$(place "$image" free "" "${image}1")
if grep -q "^error nospace" <<<"$out" && [[ $(table "$image") == "$before" ]]; then
    ok "trop peu de place : refusé avant d'écrire"
else
    ko "trop peu de place : $out"
fi

# 5. Partition trop petite à remplacer : refusée aussi, et pas supprimée
image=$work/small.img
windows_disk "$image"
sgdisk -n 4:0:+10G -t 4:8300 "$image" >/dev/null
before=$(table "$image")
out=$(place "$image" partition "${image}4" "${image}1")
if grep -q "^error nospace" <<<"$out" && [[ $(table "$image") == "$before" ]]; then
    ok "partition trop petite : refusée, rien n'est supprimé"
else
    ko "partition trop petite : $out"; table "$image"
fi

# 6. Chiffrement : le crochet qui déchiffre, avant « filesystems »
hooks_after() {
    (
        # shellcheck source=/dev/null
        source "$script"
        trap - EXIT
        HOOKS=("$@")
        eval "$(encrypt_hook_conf)"
        echo "${HOOKS[*]}"
    )
}
got=$(hooks_after base systemd autodetect microcode modconf kms keyboard sd-vconsole block filesystems fsck)
if [[ $got == "base systemd autodetect microcode modconf kms keyboard sd-vconsole block sd-encrypt filesystems fsck" ]]; then
    ok "chiffrement : sd-encrypt avec l'initramfs systemd"
else
    ko "chiffrement (systemd) : $got"
fi
got=$(hooks_after base udev autodetect microcode modconf kms keyboard keymap consolefont block filesystems fsck)
if [[ $got == "base udev autodetect microcode modconf kms keyboard keymap consolefont block encrypt filesystems fsck" ]]; then
    ok "chiffrement : encrypt avec l'initramfs busybox"
else
    ko "chiffrement (busybox) : $got"
fi
got=$(hooks_after base systemd block sd-encrypt filesystems)
if [[ $got == "base systemd block sd-encrypt filesystems" ]]; then
    ok "chiffrement : pas de second crochet s'il y est déjà"
else
    ko "chiffrement (déjà là) : $got"
fi

# 7. Manuel : les partitions choisies une à une, en un seul appel à sgdisk
#    manual <image> CLÉ=valeur…
manual() {
    local image=$1 setting; shift
    (
        # shellcheck source=/dev/null
        source "$script"
        trap - EXIT
        for setting in "${optional[@]}"; do config[$setting]=""; done
        config[DISK]=$image
        config[MODE]=manual
        config[HOME_FORMAT]=0
        for setting in "$@"; do config[${setting%%=*}]=${setting#*=}; done
        home_part=${config[HOME_PARTITION]}
        home_format=${config[HOME_FORMAT]}
        check_manual "$(table "$image" | awk -v image="$image" '{ print image $1 }')"
        place_manual "$image" 2>/dev/null
        printf 'boot=%s root=%s home=%s:%s esp=%s data=%s\n' \
            "$boot_part" "$root_part" "$home_part" "$home_format" "$shared_esp" "${data_parts[*]}"
    )
}

# Disque vide : EFI, système et /home nouveaux
image=$work/blank.img
truncate -s 64G "$image"
out=$(manual "$image" "CREATE=1:954:efi 955:30000:root 30955:20000:home")
rows=$(table "$image")
if grep -q "^1 2048 .* EF00$" <<<"$rows" && grep -q "^2 .* 8302$" <<<"$rows" && grep -q "^3 .* 8304$" <<<"$rows"; then
    ok "manuel, disque vide : EFI, système et /home créés"
else
    ko "manuel, disque vide : $out"; echo "$rows"
fi
read -r _ root_start root_end _ < <(grep " 8304$" <<<"$rows")
if (( root_start == 955 * 2048 && root_end == (955 + 30000) * 2048 - 1 )) && grep -q "home=${image}2:1 esp= " <<<"$out"; then
    ok "manuel, disque vide : places exactes, /home à formater"
else
    ko "manuel, disque vide : système $root_start-$root_end, $out"
fi

# À côté de Windows, avec son EFI et un ancien /home gardé
image=$work/manual.img
windows_disk "$image"
sgdisk -n 4:0:+5G -t 4:8302 "$image" >/dev/null
read -r _ home_start home_end _ < <(table "$image" | grep "^4 ")
free_mib=$(( (home_end + 1) / 2048 ))
out=$(manual "$image" "CREATE=$free_mib:25000:root" "EFI_PARTITION=${image}1" "HOME_PARTITION=${image}4")
rows=$(table "$image")
if grep -q "^1 .* EF00$" <<<"$rows" && grep -q "^3 .* 0700$" <<<"$rows" \
    && grep -q "^4 $home_start $home_end 8302$" <<<"$rows" \
    && grep -q "^5 .* EA00$" <<<"$rows" && grep -q "^6 .* 8304$" <<<"$rows"; then
    ok "manuel, à côté de Windows : rien d'autre n'a bougé, démarrage de 1 Gio ajouté"
else
    ko "manuel, à côté de Windows : $out"; echo "$rows"
fi
if grep -q "home=${image}4:0 esp=${image}1 " <<<"$out"; then
    ok "manuel : /home et l'EFI existants ne sont pas formatés"
else
    ko "manuel : $out"
fi

# Windows supprimé, le système à sa place, une autre partition formatée
image=$work/delete.img
windows_disk "$image"
sgdisk -n 4:0:+5G -t 4:0700 "$image" >/dev/null
read -r _ win_start _ _ < <(table "$image" | grep "^3 ")
out=$(manual "$image" "DELETE=${image}2 ${image}3" "FORMAT=${image}4" "EFI_PARTITION=${image}1" \
    "CREATE=$((win_start / 2048)):30720:root")
rows=$(table "$image")
if [[ $(wc -l <<<"$rows") == 4 ]] && ! grep -Eq "^3 .* 0700$|0C01$" <<<"$rows" \
    && grep -q "^4 .* 8300$" <<<"$rows" && grep -q "data=${image}4$" <<<"$out"; then
    ok "manuel : suppression, formatage et création ensemble"
else
    ko "manuel, suppression : $out"; echo "$rows"
fi

# Une partition existante pour le système : reprise à la même place
image=$work/reuse.img
windows_disk "$image"
read -r _ old_start old_end _ < <(table "$image" | grep "^3 ")
out=$(manual "$image" "ROOT_PARTITION=${image}3" "EFI_PARTITION=${image}1")
rows=$(table "$image")
if grep -q " $old_start .* EA00$" <<<"$rows" && grep -q " $old_end 8304$" <<<"$rows" \
    && ! grep -q " 0700$" <<<"$rows"; then
    ok "manuel : le système prend exactement la place d'une partition"
else
    ko "manuel, partition reprise : $out"; echo "$rows"
fi

# Les plans qui ne tiennent pas : refusés, et la table n'a pas changé
refused() {
    local name=$1 code=$2 before; shift 2
    before=$(table "$image")
    out=$(manual "$image" "$@")
    if grep -q "^error $code" <<<"$out" && [[ $(table "$image") == "$before" ]]; then
        ok "manuel refusé : $name"
    else
        ko "manuel, $name : $out"
    fi
}
image=$work/refused.img
windows_disk "$image"
free_mib=$(( $(table "$image" | awk '$1 == 3 { print $3 + 1 }') / 2048 + 1 ))
refused "sur une partition gardée" partition "CREATE=1000:25000:root" "EFI_PARTITION=${image}1"
refused "au-delà du disque" partition "CREATE=$free_mib:90000:root" "EFI_PARTITION=${image}1"
refused "deux créations qui se chevauchent" partition \
    "CREATE=$free_mib:25000:root $((free_mib + 20000)):5000:home" "EFI_PARTITION=${image}1"
refused "système trop petit" nospace "CREATE=$free_mib:15000:root" "EFI_PARTITION=${image}1"
refused "EFI trop petite" nospace "CREATE=$free_mib:100:efi $((free_mib + 100)):25000:root"
refused "sans système" config "EFI_PARTITION=${image}1"
refused "sans EFI" config "CREATE=$free_mib:25000:root"
refused "deux systèmes" config "CREATE=$free_mib:21000:root" "ROOT_PARTITION=${image}3" "EFI_PARTITION=${image}1"
refused "partition supprimée et gardée" config "CREATE=$free_mib:25000:root" "DELETE=${image}1" "EFI_PARTITION=${image}1"
refused "/home supprimé et gardé" home "CREATE=$free_mib:25000:root" "DELETE=${image}3" \
    "HOME_PARTITION=${image}3" "EFI_PARTITION=${image}1"
refused "partition d'un autre disque" partition "CREATE=$free_mib:25000:root" "DELETE=/dev/autre1" "EFI_PARTITION=${image}1"

# Le fichier de réglages : listes bien formées, et seulement en manuel
settings() {
    printf '%s\n' DISK=/dev/sda HOSTNAME=pc USERNAME=haru 'PASSWORD_HASH=$y$a' LOCALE=fr_CA.UTF-8 \
        KEYMAP_LAYOUT=ca TIMEZONE=UTC AUTOLOGIN=0 "$@" > "$work/settings.conf"
    (
        # shellcheck source=/dev/null
        source "$script"
        trap - EXIT
        read_config "$work/settings.conf" && echo accepted
    )
}
if [[ $(settings MODE=manual "CREATE=1:954:efi 955:30000:root" "DELETE=/dev/sda1 /dev/sda2") == accepted ]]; then
    ok "réglages : plan manuel lu"
else
    ko "réglages : plan manuel refusé : $(settings MODE=manual "CREATE=1:954:efi 955:30000:root")"
fi
for bad in "MODE=manual|CREATE=1:954:swap" "MODE=manual|DELETE=/dev/sda1;reboot" "MODE=disk|DELETE=/dev/sda1" "UPDATE=2|MODE=disk"; do
    if [[ $(settings "${bad%%|*}" "${bad#*|}") == "error config"* ]]; then
        ok "réglages refusés : $bad"
    else
        ko "réglages acceptés à tort : $bad"
    fi
done

# Mise à jour : les clés, puis tout ; un échec prévient sans arrêter
update() {
    local wanted=$1 status=$2
    (
        # shellcheck source=/dev/null
        source "$script"
        trap - EXIT
        config[UPDATE]=$wanted
        in_target() { echo "cible $*"; return "$status"; }
        upgrade_packages() { echo "tout"; }
        sync_kernel() { echo "noyau"; }
        update_system 2>/dev/null
        echo "suite"
    )
}
if [[ $(update 0 0) == suite ]]; then ok "mise à jour : seulement si demandée"; else ko "mise à jour non demandée"; fi
if [[ $(update 1 0) == "step update"*"archlinux-keyring nashi-keyring"*tout*noyau*suite ]]; then
    ok "mise à jour : clés, paquets, noyau"
else
    ko "mise à jour : $(update 1 0)"
fi
if [[ $(update 1 1) == *"warning update"*noyau*suite ]]; then
    ok "mise à jour : un échec n'arrête pas l'installation"
else
    ko "mise à jour en échec : $(update 1 1)"
fi

# 8. Japonais : fcitx5 lancé par KWin, Mozc après la disposition du clavier
input_method() {
    (
        # shellcheck source=/dev/null
        source "$script"
        trap - EXIT
        dry_run=1
        config[INPUT_METHOD]=$1
        config[KEYMAP_LAYOUT]=jp
        config[KEYMAP_VARIANT]=
        configure_input_method haru 0
    ) 2>&1
}
got=$(input_method mozc)
if [[ $got == *"kwriteconfig6 --file /home/haru/.config/kwinrc --group Wayland --key InputMethod /usr/share/applications/org.fcitx.Fcitx5.desktop"* \
      && $got == *"écrire /mnt/nashi-install/home/haru/.config/fcitx5/profile"* ]]; then
    ok "saisie : fcitx5 et Mozc"
else
    ko "saisie : $got"
fi
got=$(input_method "")
if [[ -z $got ]]; then
    ok "saisie : rien hors japonais, chinois, coréen"
else
    ko "saisie sans méthode : $got"
fi

# 9. L'entrée de secours : chaque image qu'une entrée de démarrage charge est
#    bien une image que mkinitcpio fabrique
got=$(
    # shellcheck source=/dev/null
    source "$script"
    trap - EXIT
    eval "$(mkinitcpio_preset)"
    for preset in "${PRESETS[@]}"; do
        image=${preset}_image
        echo "${!image#/boot}"
    done
)
wanted=$(grep -o '}initrd  /initramfs[^"]*\.img' "$script" | sed 's/.* //')
if [[ -n $wanted && $(sort <<<"$got") == $(sort <<<"$wanted") ]]; then
    ok "démarrage : les images des entrées sont fabriquées"
else
    ko "démarrage : entrées « $wanted », images « $got »"
fi

exit $(( failures > 0 ))
