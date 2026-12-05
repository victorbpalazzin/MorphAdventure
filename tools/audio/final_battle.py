"""Sons originais do confronto final. Execute com Python e NumPy."""
from pathlib import Path
import json
import wave
import numpy as np

SR = 44100
RELEASE = 35 / 60
BEAM_DURATION = 85 / 60
TAU = 2 * np.pi


def timeline(seconds):
    return np.arange(round(seconds * SR)) / SR


def ramp(t, start, end):
    x = np.clip((t - start) / (end - start), 0, 1)
    return x * x * (3 - 2 * x)


def breeze(t, seed, low, high):
    noise = np.random.default_rng(seed).standard_normal(t.size)
    bins = np.fft.rfftfreq(t.size, 1 / SR)
    band = np.exp(-0.5 * np.log2(np.maximum(bins, 1) / low) ** 2)
    band *= np.exp(-(bins / high) ** 2)
    filtered = np.fft.irfft(np.fft.rfft(noise) * band, t.size)
    return filtered / np.std(filtered)


def chime(t, start, hz, duration):
    age = t - start
    ring = ramp(age, 0, .009) * np.exp(-np.maximum(age, 0) / duration)
    return ring * (np.sin(TAU * hz * age) + .3 * np.sin(TAU * hz * 2.01 * age)
                   + .14 * np.sin(TAU * hz * 3.97 * age))


def beam():
    t = timeline(BEAM_DURATION)
    scoop = ramp(t, 0, RELEASE)
    travel = ramp(t, RELEASE - .05, RELEASE + .16)
    body = .11 * breeze(t, 11, 260, 6900) * (.18 + .36 * scoop + .46 * travel)
    chord = (196, 293.66, 392, 493.88, 587.33, 783.99)
    for i, hz in enumerate(chord):
        body += .055 * np.sin(TAU * hz * t + .3 * np.sin(TAU * (1.9 + .2 * i) * t)) * (
            .4 * scoop + .6 * travel)
        body += .08 * chime(t, .08 + .077 * i, hz * 2, .16)
        body += .07 * chime(t, .87 + .055 * i, hz * 4, .10)
    return body * ramp(t, 0, .035) * (1 - ramp(t, 1.06, BEAM_DURATION - .002)), -5


def boss_hurt():
    t = timeline(.78)
    water = breeze(t, 55, 420, 7600)
    pulse = ramp(t, 0, .018) * np.exp(-t / .17)
    body = (.30 * np.sin(TAU * 98 * t) + .23 * water) * pulse
    for i, hz in enumerate((392, 587.33, 783.99, 987.77, 1174.66, 1567.98)):
        body += .125 * chime(t, i * .018, hz, .19)
        body += .038 * chime(t, .27 + i * .027, hz * 2, .114)
    return body * (1 - ramp(t, .55, .777)), -7


def boss_roar():
    t = timeline(2.18)
    rng = np.random.default_rng(206)
    contour = ramp(t, 0, .38) * (1 - ramp(t, .67, 1.40))
    rough = rng.uniform(-1, 1, t.size)
    rate = 45 + 25 * ramp(t, .1, .37) - 32 * ramp(t, .51, 1.38)
    rate += 5 * np.sin(TAU * 6.3 * t) + 2.5 * rough
    phase = TAU * np.cumsum(rate) / SR
    throat = np.zeros(t.size)
    for partial in range(1, 26):
        hz = rate * partial
        resonance = (.45 * np.exp(-((hz - 180) / 145) ** 2)
                     + .62 * np.exp(-((hz - 660) / 200) ** 2)
                     + .32 * np.exp(-((hz - 1310) / 400) ** 2))
        throat += resonance * np.sin(phase * partial + rng.uniform(-np.pi, np.pi)) / partial ** .65
    gravel = breeze(t, 193, 420, 2700)
    whisper = breeze(t, 36, 2600, 7100)
    wail_phase = TAU * np.cumsum(440 + 165 * contour + 17 * np.sin(TAU * 4.7 * t)) / SR
    voice = np.tanh((2.3 * throat + .47 * gravel) * (1 + .2 * np.sin(TAU * 23 * t)))
    dry = (voice + .13 * np.sin(wail_phase) + .14 * whisper + .29 * np.sin(phase * .5)) * contour
    echo = dry.copy()
    for delay, gain in ((.091, .25), (.162, .18), (.26, .12), (.397, .086), (.549, .056), (.71, .03)):
        offset = round(delay * SR)
        echo[offset:] += gain * dry[:-offset]
    return echo * (1 - ramp(t, 1.75, 2.177)), -4


def main():
    assets = Path(__file__).resolve().parents[2] / "assets/audio"
    manifest = assets / "manifest.json"
    data = json.loads(manifest.read_text(encoding="utf-8"))
    for make in (beam, boss_hurt, boss_roar):
        signal, peak = make()
        signal *= 10 ** (peak / 20) / np.max(np.abs(signal))
        pcm = np.rint(signal * 32767).astype("<i2")
        name = make.__name__ + ".wav"
        with wave.open(str(assets / "sfx" / name), "wb") as output:
            output.setparams((1, 2, SR, 0, "NONE", "not compressed"))
            output.writeframes(pcm.tobytes())
        data["sfx"][make.__name__] = {
            "file": name, "seconds": round(signal.size / SR, 6), "sample_peak_dbfs": peak,
            "rms_dbfs": round(20 * np.log10(np.sqrt(np.mean(signal ** 2))), 2),
            "sr": SR, "channels": 1
        }
    manifest.write_text(json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
