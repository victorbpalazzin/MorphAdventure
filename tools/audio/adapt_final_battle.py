"""Adapta as referências fornecidas para os eventos da batalha final.

Requer Python, NumPy e FFmpeg. Os arquivos-fonte podem ficar fora do repositório.
Os cortes abaixo foram marcados nas duas referências fornecidas para o jogo.
"""
import argparse
import json
from pathlib import Path
import subprocess
import wave

import numpy as np

from final_battle import BEAM_DURATION, RELEASE, SR, ramp, timeline

ROAR_DURATION = 126 / 60


def ffmpeg_audio(binary, input_args, filters, data=None):
    cmd = [binary, "-hide_banner", "-v", "error", *input_args, "-map", "0:a:0",
           "-af", filters, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"]
    result = subprocess.run(cmd, input=data, stdout=subprocess.PIPE, check=True)
    samples = np.frombuffer(result.stdout, dtype="<f4").astype(np.float64)
    if not samples.size or not np.isfinite(samples).all():
        raise ValueError("A decodificação não produziu áudio válido.")
    return samples


def clean(binary, path, low, high, noise_floor):
    filters = (f"highpass=f={low},lowpass=f={high},"
               f"afftdn=nr=6:nf={noise_floor}:gs=5")
    return ffmpeg_audio(binary, ["-i", str(path)], filters)


def select(signal, start, stop):
    first, last = round(start * SR), round(stop * SR)
    if last > signal.size:
        raise ValueError(f"A referência termina antes do corte de {stop:.2f} s.")
    return signal[first:last]


def timed(binary, signal, seconds):
    length = round(seconds * SR)
    speed = np.sqrt(signal.size / length)
    # Two stages keep each tempo factor close to 1 and preserve the source pitch.
    filters = f"atempo={speed:.8f},atempo={speed:.8f}"
    audio = ffmpeg_audio(binary, ["-f", "f32le", "-ar", str(SR), "-ac", "1",
                                  "-i", "pipe:0"], filters, signal.astype("<f4").tobytes())
    if audio.size < length:
        # Fade the final partial analysis window before exact-duration padding.
        t = np.arange(audio.size) / SR
        audio *= 1 - ramp(t, t[-1] - .022, t[-1])
    return np.pad(audio, (0, max(0, length - audio.size)))[:length]


def beam(binary, source):
    t = timeline(BEAM_DURATION)
    overlap = .026
    split = round((RELEASE - overlap) * SR)
    # Stretch past the join so the tempo filter's final window stays out of the crossfade.
    prep = timed(binary, select(source, .88, 1.19), RELEASE+.065)[:round(RELEASE*SR)]
    flight = timed(binary, select(source, 1.144, 2.385), (t.size - split) / SR)
    age = np.arange(flight.size) / SR
    signal = np.zeros(t.size)
    signal[:prep.size] = prep * (.32 + .45 * ramp(t[:prep.size], .03, RELEASE))
    signal[:prep.size] *= 1 - ramp(t[:prep.size], RELEASE-overlap, RELEASE)
    signal[split:] += flight * ramp(age, 0, overlap)
    return signal * ramp(t, 0, .026) * (1-ramp(t, 1.10, BEAM_DURATION-.002))


def impact(source):
    # The reference's terminal thump begins about 3.00 seconds into the recording.
    signal = select(source, 2.992, 3.552)
    t = np.arange(signal.size) / SR
    return signal * ramp(t, 0, .006) * (1-ramp(t, .37, .558))


def roar(binary, source):
    signal = timed(binary, select(source, 1.42, 6.44), ROAR_DURATION)
    t = timeline(ROAR_DURATION)
    return signal * ramp(t, 0, .022) * (1-ramp(t, 1.81, ROAR_DURATION-.003))


def write_clip(target, signal, peak_db, source):
    peak = np.max(np.abs(signal))
    if peak < 1e-5:
        raise ValueError(f"Efeito sem sinal audível: {target.name}")
    signal = signal * (10**(peak_db/20) / peak)
    pcm = np.rint(signal * 32767).astype("<i2")
    with wave.open(str(target), "wb") as output:
        output.setparams((1, 2, SR, 0, "NONE", "not compressed"))
        output.writeframes(pcm.tobytes())
    return {"file": target.name, "seconds": round(signal.size/SR, 6),
            "sample_peak_dbfs": peak_db, "rms_dbfs": round(20*np.log10(np.sqrt(np.mean(signal**2))), 2),
            "sr": SR, "channels": 1, "source": source}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("beam_source", type=Path)
    parser.add_argument("roar_source", type=Path)
    parser.add_argument("--ffmpeg", default="ffmpeg")
    args = parser.parse_args()
    assets = Path(__file__).resolve().parents[2] / "assets/audio"
    manifest = assets / "manifest.json"
    metadata = json.loads(manifest.read_text(encoding="utf-8"))
    ray = clean(args.ffmpeg, args.beam_source, 152, 8300, -48)
    voice = clean(args.ffmpeg, args.roar_source, 54, 7500, -47)
    for name, signal, peak, source in (
        ("beam", beam(args.ffmpeg, ray), -4.5, args.beam_source),
        ("boss_hurt", impact(ray), -6.5, args.beam_source),
        ("boss_roar", roar(args.ffmpeg, voice), -4.0, args.roar_source),
    ):
        metadata["sfx"][name] = write_clip(assets/"sfx"/f"{name}.wav", signal, peak, source.name)
    manifest.write_text(json.dumps(metadata, ensure_ascii=False, indent=2, sort_keys=True) + "\n",
                        encoding="utf-8")


if __name__ == "__main__":
    main()
