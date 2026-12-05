"""Reanalyse Drive's C++ output without modifying any earlier results."""
import csv
import hashlib
import json
import math
from pathlib import Path
import sys

import numpy as np

ROOT = Path(__file__).resolve().parent
DRIVE = ROOT.parent.parent / "Lab2" / "Drive"
SOURCE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DRIVE / "build/render.f32"
CHECK = DRIVE / "runs/20261204T182704Z/quality.csv"
N, RATE = 16384, 48000
FREQ = np.fft.rfftfreq(N, 1 / RATE)
BAND = (FREQ >= 20) & (FREQ <= 20000)
assert np.flatnonzero(BAND)[[0, -1]].tolist() == [7, 6826]

def relative(data, reference):
    return 20 * math.log10(max(1e-15, np.linalg.norm(data) / reference))

def analyse(data):
    raw = np.frombuffer(data, dtype="<f4")
    assert raw.size == 4 * 4 * 3 * 2 * N and np.isfinite(raw).all()
    x = raw.reshape(4, 4, 3, N // 128, 2, 128).transpose(0, 1, 2, 4, 3, 5)
    x = x.reshape(4, 4, 3, 2, N)
    rows = []
    for m, model in enumerate(("linear", "tanh", "rational", "cubicRC")):
        for d, k in enumerate((1, 2, 4, 8)):
            for j, tone in enumerate((769, 3121, 5443)):
                s = np.abs(np.fft.rfft(x[m,d,j,0].astype(np.float64))) * (2/N)
                fund = s[tone]
                assert fund > 0
                # One-sided RMS power ratio. DC and all base-rate legal
                # harmonics are excluded, the Nyquist bin is unpaired.
                s[::tone] = 0
                s[-1] /= math.sqrt(2)
                full = relative(s, fund)
                band = relative(s[BAND], fund)
                assert band <= full + 1e-8
                rows.append(dict(model=model, factor=k, tone_bin=tone,
                    tone_hz=FREQ[tone], full_0_24k_dbc=round(full, 5),
                    band_20_20k_dbc=round(band, 5),
                    peak_full_hz=FREQ[np.argmax(s)],
                    peak_band_hz=FREQ[BAND][np.argmax(s[BAND])]))
    return rows

if __name__ == "__main__":
    data = SOURCE.read_bytes()
    rows = analyse(data)
    with CHECK.open(encoding="utf-8-sig", newline="") as f:
        original = list(csv.DictReader(f))
    assert len(rows) == len(original) == 48
    lookup = {(r["model"], int(r["factor"]), float(r["tone_hz"])): r for r in original}
    assert len(lookup) == len(rows)
    for row in rows:
        old = lookup[(row["model"], row["factor"], row["tone_hz"])]
        assert abs(row["full_0_24k_dbc"] - float(old["nonharmonic_dbc"])) <= 0.00051
    with (ROOT / "summary.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=rows[0])
        w.writeheader()
        w.writerows(rows)
    info = dict(sample_rate=RATE, samples=N, band_bins_inclusive=[7,6826],
                numpy=np.__version__, verified_against_lab2=len(rows),
                source_sha256=hashlib.sha256(data).hexdigest(),
                source_format="Drive render.f32 stereo, used left channel only")
    (ROOT / "meta.json").write_text(json.dumps(info, indent=2)+"\n", encoding="utf-8")
    print("Verified all 48 full-band values against Lab2. Wrote summary.csv.")
