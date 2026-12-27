#!/usr/bin/env bash
# saudi2001's cold-start helper, from PR #36 (issuecomment-8074458001).
# Source this file in a fresh test directory containing area.exe.
area_group() {
    count=$1
    label=$2
    "$WINESERVER" -w || return 1
    i=0
    while [ "$i" -lt "$count" ]; do
        i=$((i+1))
        "$WINE" ./area.exe > "$label-$i.out" &
    done
    wait
    "$WINESERVER" -w || return 1
    cat "$label"-*.out
}
