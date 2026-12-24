#!/bin/sh
# Analyse des scripts shell du dépôt. SHELLCHECK désigne un autre shellcheck.
#
#   tools/lint/shellcheck.sh

set -eu
cd "$(dirname "$0")/../.."
check=${SHELLCHECK:-shellcheck}

"$check" -S warning \
    apps/install/nashi-install-run packaging/build-iso.sh packaging/built-against.sh \
    data/plymouth/nashi-boot-splash tools/i18n/check-catalogs.sh tools/measure/measure.sh \
    tools/test/*.sh tools/lint/*.sh session/startnashi.in \
    session/nashi-session-run.in apps/greeter/nashi-greeter-session.in \
    packaging/iso/airootfs/usr/local/bin/*
# Un PKGBUILD est du bash sans « #! », et makepkg lit ses variables
"$check" -S warning -s bash -e SC2034,SC2154,SC2164 packaging/arch/PKGBUILD
# Les tests lisent des variables du script qu'ils chargent
"$check" -S warning -e SC2034,SC2154 tests/*.sh
