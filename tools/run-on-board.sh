#!/bin/sh
set -u
cd /home/root/ttm || exit 1
if pidof ttm >/dev/null 2>&1; then
    echo 'TTM is already running. Close that session first.' >&2
    exit 1
fi
resume_pids=''
for pid in $(pidof QDesktop 2>/dev/null || true); do
    state=$(awk '{print $3}' /proc/$pid/stat)
    if [ "$state" != T ] && [ "$state" != t ]; then
        kill -STOP "$pid" || exit 1
        resume_pids="$resume_pids $pid"
    fi
done
restore_desktop() {
    for pid in $resume_pids; do kill -CONT "$pid" 2>/dev/null || true; done
}
trap restore_desktop EXIT
trap 'exit 130' INT TERM
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
export QT_QPA_FONTDIR=/usr/share/fonts/ttf
mkdir -p evidence
./ttm --board --stdio "$@"
exit $?
