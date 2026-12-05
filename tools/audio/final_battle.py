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
    charge = ramp(t, .03, RELEASE)
    flight = t - RELEASE
    release = ramp(flight, 0, .021)
    fade = 1 - ramp(flight, .45, BEAM_DURATION - RELEASE - .002)
    notes = (659.25, 739.99, 830.61, 987.77, 1108.73, 1318.51)
    # The charging notes feed a denser, continuously voiced chord at release.
    swell = np.zeros(t.size)
    stream = np.zeros(t.size)
    for i, hz in enumerate(notes):
        swell += .068 * chime(t, .044 + i * .077, hz, .13)
        bend = .83 + .17 * ramp(flight, 0, .145)
        drift = 1 + .0035 * np.sin(TAU * (5.4 + i * .94) * flight + i)
        phase = TAU * np.cumsum(hz * bend * drift) / SR + 1.82 * i
        wave = np.sin(phase) + .28 * np.sin(phase * 2.002) + .10 * np.sin(phase * 2.997)
        pulse = .70 + .20 * np.sin(TAU * (7.6 + i * .44) * flight + i * 1.1)
        stream += wave * pulse * (.11 if i < 3 else .08)
        stream += .076 * chime(flight, .012 + i * .014, hz * 1.997, .089)
        swell += .036 * chime(flight, .43 + i * .042, notes[-1-i] * 2, .115)
    wind = breeze(t, 11, 1270, 4200)
    swell += charge * .031 * wind
    attack = .11 * wind * np.exp(-np.maximum(flight, 0)/.085)
    body = swell * (.35 + .65 * charge) + release * (stream + attack)
    return body * fade * ramp(t, 0, .025), -4


def boss_hurt():
    t = timeline(.78)
    air = breeze(t, 55, 1490, 4600)
    impulse = ramp(t, 0, .009) * np.exp(-t / .081)
    body = .18 * air * impulse
    # The first three tuned resonances strike together, then branch into echoes.
    for i, hz in enumerate((523.25, 783.99, 1046.50, 1318.51, 1567.98, 2093)):
        body += (.23 if i < 3 else .14) * chime(t, max(0, i-2)*.011, hz, .16)
        body += .056 * chime(t, .165 + i*.037, hz*1.5, .092)
    return body * (1 - ramp(t, .50, .777)), -5


def vocal_tract(phase, pitch, vowels, width, brightness):
    signal = np.zeros(phase.size)
    for partial in range(1, 41):
        hz = pitch * partial
        # A voiced source drives resonances as the mouth opens and closes.
        formants = sum(strength * np.exp(-.5 * ((hz-center)/band)**2)
                       for center, band, strength in vowels)
        source = (np.sin(np.pi * partial * width) / (np.pi * partial * width)) ** 2
        source = np.sqrt(source + .045)
        signal += (formants + .23 * np.exp(-hz/220)) * source * np.sin(
            partial * (phase - .82) + .11 * partial**.77) / partial**brightness
    return signal


def boss_roar():
    t = timeline(2.18)
    jaw = ramp(t, .09, .40) * (1 - ramp(t, .78, 1.23))
    pitch = 63 + 35*ramp(t, .018, .15) - 32*ramp(t, .33, .93) - 16*ramp(t, 1.03, 1.50)
    pitch += 2.8*np.sin(TAU*6.4*t) + 1.18*np.sin(TAU*29.3*t + .7*np.sin(TAU*3.7*t))
    phase = TAU * np.cumsum(pitch) / SR
    f1 = 305 + 430 * jaw
    f2 = 820 + 391 * jaw
    mouth = ((f1, 118, 1.24), (f2, 174, .75), (2070 + 180*jaw, 295, .23))
    voiced = vocal_tract(phase, pitch, mouth, .27-.065*jaw, .37)
    # Alternating vocal pulses and a low, detuned throat resonance make the growl.
    lower_pitch = pitch * .498 + 1.8*np.sin(TAU*4.4*t+.34)
    lower_phase = TAU * np.cumsum(lower_pitch) / SR
    throat = vocal_tract(lower_phase, lower_pitch,
                         ((155+83*jaw, 92, .68), (f1*.86, 144, .48)), .36, .45)
    attack = ramp(t, .003, .061)
    sustain = 1 + .075*np.sin(TAU*11.8*t) + .05*np.sin(TAU*17.7*t+.6)
    open_voice = attack * (1 - ramp(t, .75, 1.23))
    closing = attack * (1 - ramp(t, .97, 1.52))
    voice = np.tanh((.92*voiced*open_voice*sustain + .49*throat*closing) * 1.26)
    # A quiet voiced overtone follows the creature, rather than a hiss over it.
    ghost = .055*np.sin(7*phase+1.2*np.sin(TAU*2.4*t))*open_voice*jaw
    dry = voice + ghost
    # Dense, dark reflections of the actual voice form the cavern tail.
    rng = np.random.default_rng(41)
    frequencies = np.fft.rfftfreq(t.size, 1 / SR)
    dark = np.fft.irfft(np.fft.rfft(dry) / (1 + (frequencies/1020)**2), t.size)
    wet = dry.copy()
    for i in range(26):
        delay = .059 + i*.0185 + rng.uniform(0,.012)
        offset = round(delay * SR)
        wet[offset:] += dark[:-offset] * (.118 * np.exp(-delay/.28)) * (1 if i%3 else -.47)
    return wet * (1 - ramp(t, 1.78, 2.178)), -4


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
