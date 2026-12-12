"""
Assemble the gameplay video from frames the game saved itself, plus a matching soundtrack.

  1. Record (the game saves each frame to Saved/Frames; it reads its own render, never the screen):
       UnrealEditor.exe Purgatory.uproject -game -windowed -ResX=1920 -ResY=1080 -ForceRes
                        -UseFixedTimeStep -FPS=30 -PurgCinematic -PurgCapture
  2. python Scripts/make_video.py <Saved/Frames> <Saved/Logs/Purgatory.log> <out.mp4>

The game logs every sound it plays (PURGATORY_SOUND <name> <gain> <frame>), so the same WAVs from
Audio/ are mixed in on the same frames, including the looping ambience with its fade-in and
fade-out. The video fades out at the end and is encoded as H.264 + AAC at 30 fps.

Needs numpy and imageio-ffmpeg (for its bundled ffmpeg).
"""
import os
import subprocess
import sys
import wave

import imageio_ffmpeg
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RATE = 48000
FPS = 30


def load_wav(name):
    with wave.open(os.path.join(ROOT, "Audio", f"A_{name}.wav")) as w:
        rate, ch, n = w.getframerate(), w.getnchannels(), w.getnframes()
        data = np.frombuffer(w.readframes(n), dtype=np.int16).astype(np.float32) / 32768.0
    data = data.reshape(-1, ch)
    if ch == 1:
        data = np.repeat(data, 2, axis=1)
    if rate != RATE:
        x = np.linspace(0, len(data) - 1, int(len(data) * RATE / rate))
        data = np.stack([np.interp(x, np.arange(len(data)), data[:, c]) for c in range(2)], axis=1)
    return data


def main():
    frames_dir, log, out = sys.argv[1:4]
    frame_count = len([f for f in os.listdir(frames_dir) if f.startswith("f") and f.endswith(".png")])

    events = []
    with open(log, encoding="utf-8", errors="replace") as f:
        for line in f:
            if "PURGATORY_SOUND" in line:
                name, value, frame = line.split("PURGATORY_SOUND", 1)[1].split()[:3]
                if int(frame) >= 0:
                    events.append((int(frame) / FPS, name, float(value)))

    duration = frame_count / FPS
    total = int((duration + 0.5) * RATE)
    idx = np.arange(total)
    mix = np.zeros((total, 2), dtype=np.float32)
    amb = load_wav("Ambience")
    amb_env = np.zeros(total, dtype=np.float32)
    starts = []
    sounds = {}
    for t, name, value in events:
        i = int(t * RATE)
        if name == "Ambience":
            # Each level restarts the ambience loop with a 4 s fade-in.
            starts.append(i)
            amb_env = np.where(idx >= i, np.clip((idx - i) / (4.0 * RATE), 0.0, 1.0) * value, amb_env)
        elif name == "AmbienceFadeOut":
            amb_env = np.where(idx >= i, amb_env * np.clip(1.0 - (idx - i) / (value * RATE), 0.0, 1.0), amb_env)
        else:
            clip = sounds.setdefault(name, load_wav(name)) * value
            end = min(total, i + len(clip))
            if end > i:
                mix[i:end] += clip[: end - i]
    for a, b in zip(starts, starts[1:] + [total]):
        reps = int(np.ceil((b - a) / len(amb)))
        mix[a:b] += np.tile(amb, (reps, 1))[: b - a] * amb_env[a:b, None]

    fade = int(1.5 * RATE)
    end_i = int(duration * RATE)
    mix[end_i - fade:end_i] *= np.linspace(1.0, 0.0, fade)[:, None]
    mix[end_i:] = 0.0
    mix = np.tanh(mix * 1.1) / np.tanh(1.1)

    wav_path = os.path.splitext(out)[0] + "_mix.wav"
    with wave.open(wav_path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes((np.clip(mix, -1, 1) * 32767).astype(np.int16).tobytes())

    subprocess.run([
        imageio_ffmpeg.get_ffmpeg_exe(), "-v", "error", "-y",
        "-framerate", str(FPS), "-i", os.path.join(frames_dir, "f%05d.png"), "-i", wav_path,
        "-t", f"{duration:.3f}", "-map", "0:v", "-map", "1:a",
        "-vf", f"fade=t=out:st={duration - 1.5:.3f}:d=1.5",
        "-c:v", "libx264", "-preset", "slow", "-crf", "17", "-pix_fmt", "yuv420p",
        "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", out,
    ], check=True)
    os.remove(wav_path)
    print(f"wrote {out}: {duration:.1f} s from {frame_count} frames, {len(events)} sound events")


if __name__ == "__main__":
    main()
