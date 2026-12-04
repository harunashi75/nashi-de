#!/bin/sh
set -eu

supervisor=$1
scratch=$(mktemp -d)
supervisor_pid=
trap 'if [ -n "$supervisor_pid" ]; then kill -TERM "$supervisor_pid" 2>/dev/null || true; wait "$supervisor_pid" 2>/dev/null || true; fi; rm -rf "$scratch"' EXIT

export NASHI_TEST_SESSION="$scratch"
export XDG_RUNTIME_DIR="$scratch"
export XDG_CONFIG_HOME="$scratch/config"
export XDG_CONFIG_DIRS="$scratch/config"
export XDG_CACHE_HOME="$scratch/cache"
export XDG_DATA_HOME="$scratch/data"
export DBUS_SESSION_BUS_ADDRESS=unix:path=/dev/null
export QT_QPA_PLATFORM=offscreen
export QT_FORCE_STDERR_LOGGING=1 QT_LOGGING_RULES=default.warning=true
export NASHI_SKIP_HELPERS=1
unset NASHI_SKIP_AUTOSTART

mkdir -p "$XDG_CONFIG_HOME/autostart"
cat > "$XDG_CONFIG_HOME/autostart/nashi-test.desktop" <<CONF
[Desktop Entry]
Type=Application
Name=Test Nashi autostart
Exec=/bin/sh $scratch/autostart
OnlyShowIn=Nashi;
CONF
cat > "$scratch/autostart" <<'SH'
#!/bin/sh
echo started >> "$NASHI_TEST_SESSION/autostart-runs"
SH

cat > "$scratch/fake-shell" <<'SH'
#!/bin/sh
set -eu
touch "$NASHI_SESSION_READY_FILE"
echo "$$" >> "$NASHI_TEST_SESSION/shell-pids"

if [ ! -e "$NASHI_TEST_SESSION/crashed" ]; then
    touch "$NASHI_TEST_SESSION/crashed"
    kill -KILL "$$"
fi
if [ ! -e "$NASHI_TEST_SESSION/exited" ]; then
    touch "$NASHI_TEST_SESSION/exited"
    exit 0
fi
while [ ! -e "$NASHI_TEST_SESSION/logout" ]; do
    sleep 0.05
done
exit 42
SH
chmod +x "$scratch/fake-shell"

"$supervisor" "$scratch/fake-shell" > "$scratch/supervisor.log" 2>&1 &
supervisor_pid=$!
for attempt in $(seq 1 120); do
    if [ -f "$scratch/shell-pids" ] && [ "$(wc -l < "$scratch/shell-pids")" -eq 3 ]; then
        break
    fi
    if ! kill -0 "$supervisor_pid" 2>/dev/null; then
        cat "$scratch/supervisor.log"
        exit 1
    fi
    sleep 0.05
done

test "$(sort -u "$scratch/shell-pids" | wc -l)" -eq 3
grep -q 'relance dans 1000 ms' "$scratch/supervisor.log"
grep -q 'relance dans 2000 ms' "$scratch/supervisor.log"
kill -0 "$(tail -n 1 "$scratch/shell-pids")"
touch "$scratch/logout"
wait "$supervisor_pid"
supervisor_pid=
test "$(wc -l < "$scratch/shell-pids")" -eq 3
test "$(wc -l < "$scratch/autostart-runs")" -eq 1
