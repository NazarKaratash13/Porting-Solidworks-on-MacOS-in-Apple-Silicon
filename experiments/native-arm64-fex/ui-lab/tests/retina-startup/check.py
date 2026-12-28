"""Validate one cold start of area.exe on one stable primary display."""
import argparse
import sys
from collections import defaultdict


def check(lines, count, dpi, width, height, work):
    samples = defaultdict(list)
    for line in lines:
        fields = line.split()
        if len(fields) != 20 or fields[0] != "sample":
            raise ValueError(f"Unexpected probe output: {line!r}")
        index, pid, *geometry = map(int, fields[1:])
        samples[pid].append(index)
        # Compare with the host, not just between APIs. All three can agree at half scale.
        if geometry[:9] != [dpi, width, height, width, height, 0, 0, width, height]:
            raise ValueError(f"Wrong DPI, screen, mode or monitor: {line}")
        area, spi = geometry[9:13], geometry[13:]
        # The Dock can move by one logical point as the probe starts.
        if area != spi or any(abs(a - b) > dpi // 96 for a, b in zip(area, work)):
            raise ValueError(f"Wrong work area: {line}")
    if len(samples) != count or any(sorted(pair) != [0, 1] for pair in samples.values()):
        raise ValueError(f"Expected two samples from each of {count} processes, got {dict(samples)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("count", type=int, choices=(1, 3, 6))
    parser.add_argument("dpi", type=int, choices=(96, 192))
    parser.add_argument("width", type=int)
    parser.add_argument("height", type=int)
    parser.add_argument("work", nargs=4, type=int, metavar="coordinate")
    args = parser.parse_args()
    check(sys.stdin, **vars(args))
    print(f"PASS: {args.count} processes at {args.dpi} DPI")
