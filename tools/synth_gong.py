# Eigener, synthetisch erzeugter Zweiklang-Gong (Sinus mit weichem Anschlag und exponentiellem Ausklingen).
import sys, wave, numpy as np
SR = 22050

def tone(freq, dur, tau, harm=0.0, attack=0.008):
    t = np.arange(int(dur * SR)) / SR
    y = np.sin(2 * np.pi * freq * t)
    if harm:
        y += harm * np.sin(2 * np.pi * 2 * freq * t) * np.exp(-t / (tau * 0.4))
        y += harm * 0.4 * np.sin(2 * np.pi * 3 * freq * t) * np.exp(-t / (tau * 0.25))
    env = np.exp(-t / tau) * np.minimum(1.0, t / attack)
    return y * env

def gong(f1, f2, gap, tau, total, harm=0.0, level2=0.85):
    n = int(total * SR)
    out = np.zeros(n)
    a = tone(f1, total, tau, harm)
    out += a[:n]
    b = tone(f2, total - gap, tau * 1.2, harm) * level2
    s = int(gap * SR)
    out[s:s + len(b)] += b[:n - s]
    # sanft auf Null ausblenden
    fade = int(0.3 * SR)
    out[-fade:] *= np.linspace(1, 0, fade)
    out /= np.abs(out).max()
    return out * 0.89  # -1 dBFS

def save(path, y):
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((y * 32767).astype("<i2").tobytes())

d = sys.argv[1]
variants = [
    ("31_zweiklang_sinus_wie_bisher.wav", dict(f1=784.0, f2=622.3, gap=1.05, tau=0.9, total=3.5)),
    ("32_zweiklang_sinus_kurz.wav",       dict(f1=784.0, f2=622.3, gap=0.70, tau=0.7, total=2.6)),
    ("33_zweiklang_sinus_tiefer.wav",     dict(f1=659.3, f2=523.3, gap=1.00, tau=0.9, total=3.4)),
    ("34_zweiklang_glockig.wav",          dict(f1=784.0, f2=622.3, gap=1.00, tau=0.9, total=3.4, harm=0.25)),
    ("35_einzelton_sinus.wav",            None),
]
for name, p in variants:
    if p is None:
        y = tone(784.0, 2.2, 0.8)
        fade = int(0.3 * SR); y[-fade:] *= np.linspace(1, 0, fade); y = y / np.abs(y).max() * 0.89
    else:
        y = gong(**p)
    save(d + "/" + name, y)
    print(name, "%.1f s" % (len(y) / SR))
