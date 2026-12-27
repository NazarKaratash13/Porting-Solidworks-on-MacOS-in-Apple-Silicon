# WineMac cold-start display test

[saudi2001's report, patch and probe](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8074458001)
describe a race between processes creating and reading the initial display mode. WineMac used to make
the parent registry key visible before writing the display descriptors. Another process could turn
Retina off when it found the parent without a descriptor.

The driver now writes a private volatile tree per process and thread. It publishes only a completed
tree with NtRenameKey. The pinned Wine server refuses to replace an existing key. A losing writer
discards its own tree and opens the winner's. A failed initialization without a published tree is
retried on a later call.

## Reproduce

Use a separate, initialized, idle Wine test prefix for each build. Set WINEPREFIX, WINE and
WINESERVER to absolute paths for that prefix and the matched binaries. Use the same driver for
all processes. Set RetinaMode to Y under HKCU\Software\Wine\Mac Driver and LogPixels to 192
under both HKCU\Control Panel\Desktop and HKCU\Software\Wine\Fonts. For the negative control use
N and 96. Use one stable primary display. Read the host geometry before starting.

Run from this directory in Bash. Replace the final six numbers with the host width, height and
visible rectangle (left, top, right, bottom) in guest pixels. The example uses an 1800 × 1169
point display at 2×, with a 39 point menu bar and a 49 point Dock.

```bash
set -eu
: "${WINEPREFIX:?}" "${WINE:?}" "${WINESERVER:?}"
tmp=$(mktemp -d)
x86_64-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -Werror area.c -o "$tmp/area.exe" -luser32 -lgdi32
"$WINESERVER" -w
for count in 1 3 6; do
    pids=()
    for ((i=0; i<count; i++)); do
        (cd "$tmp" && "$WINE" area.exe) > "$tmp/$count-$i.out" &
        pids+=("$!")
    done
    for pid in "${pids[@]}"; do wait "$pid"; done
    "$WINESERVER" -w
    cat "$tmp/$count-"*.out | python3 check.py "$count" 192 3600 2338 0 78 3600 2240
done
```

The probe samples twice, 250 ms apart. A successful process exit only means data collection
succeeded. The checker verifies each PID, DPI, screen and mode sizes, monitor, rcWork and
SPI_GETWORKAREA. At 96 DPI on the same display use `96 1800 1169 0 39 1800 1120`.

## M4, macOS 27.2.1, Wine 4baf68b

Each cell counts cold starts with correct geometry in every process. No SOLIDWORKS session is required.

| Configuration | v0.11.0 | With the patch |
|---|---:|---:|
| 192 DPI, 1 process | 1/1 | 1/1 |
| 192 DPI, 3 processes | 3/3 | 3/3 |
| 192 DPI, 6 processes | 2/2 | 2/2 |
| 96 DPI, 3 processes | untested | 1/1 |
| Diagnostic 75 ms writer delay, 3 processes | 2/2 | 2/2 |
| Diagnostic 400 ms writer delay with tracing, 3 processes | 0/1 | 1/1 |

For the last two rows only, insert a delay immediately before macdrv_get_monitors in
init_original_display_mode in both local builds. At 400 ms, two readers of the old key
could not find their descriptor and disabled Retina. All six samples reported 1800 × 1169
at 192 DPI. With private trees all six reported 3600 × 2338. This reproduces the race
under controlled timing and does not measure its frequency. No diagnostic delay or tracing
is in the shipped patch.
