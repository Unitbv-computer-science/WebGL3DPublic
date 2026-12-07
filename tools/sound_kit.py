"""Sunetele proiectelor, sintetizate din cod (fara fisiere descarcate, fara licente de verificat).

    python tools/sound_kit.py                # toate proiectele
    python tools/sound_kit.py p10_tren       # doar unul

Scrie WAV mono pe 16 biti, 22 050 Hz, in proiecte/<proiect>/assets/sunete/. Sunetele "bucla" (motor, vant,
ploaie) se repeta fara cusatura: zgomotul e filtrat in domeniul frecventei (FFT), deci e periodic prin
constructie, iar tonurile au un numar intreg de perioade in lungimea buclei.
Doar numpy. Fiecare functie primeste un generator aleator (rng), ca rezultatul sa fie mereu acelasi.
"""

import os
import sys
import wave

import numpy as np

RATE = 22050
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "proiecte")


# ---------------------------------------------------------------------------------------------
# Primitive

def t_axis(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def shaped_noise(rng, seconds, low, high, tilt=0.0):
    """Zgomot cu spectrul intre low si high (Hz), periodic pe durata data; tilt < 0 = mai mult bas."""
    n = int(seconds * RATE)
    spectrum = rng.normal(size=n // 2 + 1) + 1j * rng.normal(size=n // 2 + 1)
    f = np.fft.rfftfreq(n, 1.0 / RATE)
    band = 1.0 / (1.0 + (low / np.maximum(f, 1.0)) ** 4) / (1.0 + (f / high) ** 4)
    band *= np.maximum(f, 20.0) ** tilt
    x = np.fft.irfft(spectrum * band, n)
    return x / (np.abs(x).max() + 1e-9)


def lowpass(x, cutoff):
    """Filtru trece-jos (in frecventa, cu completare cu zerouri: fara efect de bucla)."""
    n = len(x) * 2
    spectrum = np.fft.rfft(x, n)
    f = np.fft.rfftfreq(n, 1.0 / RATE)
    return np.fft.irfft(spectrum / (1.0 + (f / cutoff) ** 4), n)[: len(x)]


def periodic_lfo(seconds, cycles, phase=0.0):
    """Modulatie lenta cu un numar intreg de cicluri pe bucla (0..1)."""
    t = t_axis(seconds)
    return 0.5 + 0.5 * np.sin(2 * np.pi * cycles * t / seconds + phase)


def tone(seconds, freq, harmonics=(1.0,), loop=True):
    """Ton cu armonice; in bucla frecventa e rotunjita la un numar intreg de perioade."""
    t = t_axis(seconds)
    if loop:
        freq = round(freq * seconds) / seconds
    x = sum(a * np.sin(2 * np.pi * freq * (k + 1) * t) for k, a in enumerate(harmonics))
    return x


def envelope(seconds, attack, decay_rate):
    t = t_axis(seconds)
    return np.minimum(t / max(attack, 1e-4), 1.0) * np.exp(-t * decay_rate)


def normalize(x, peak=0.8):
    return x / (np.abs(x).max() + 1e-9) * peak


def place(target, sound, at):
    """Aduna 'sound' in 'target' incepand cu secunda 'at' (cu infasurare circulara, pentru bucle)."""
    i = int(at * RATE) % len(target)
    end = i + len(sound)
    if end <= len(target):
        target[i:end] += sound
    else:
        k = len(target) - i
        target[i:] += sound[:k]
        target[: len(sound) - k] += sound[k:]


def write_wav(path, x):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    data = (np.clip(x, -1.0, 1.0) * 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


# ---------------------------------------------------------------------------------------------
# Sunete (bucle si efecte), refolosite de proiecte

def wind(rng, seconds=8.0):
    x = shaped_noise(rng, seconds, 80, 900, tilt=-0.4)
    gust = 0.45 + 0.55 * periodic_lfo(seconds, 2) * periodic_lfo(seconds, 3, 1.3)
    return normalize(x * gust, 0.6)


def rain(rng, seconds=6.0):
    x = shaped_noise(rng, seconds, 1500, 9000) * 0.35
    for _ in range(int(seconds * 60)):  # picaturi
        d = envelope(0.03, 0.001, 180) * rng.normal(size=int(0.03 * RATE))
        place(x, lowpass(d, rng.uniform(2000, 6000)) * rng.uniform(0.2, 0.8), rng.uniform(0, seconds))
    return normalize(x, 0.55)


def sea(rng, seconds=10.0):
    x = shaped_noise(rng, seconds, 60, 1600, tilt=-0.6)
    swell = 0.3 + 0.7 * periodic_lfo(seconds, 2) ** 2
    return normalize(x * swell, 0.6)


def room_tone(rng, seconds=6.0):
    return normalize(shaped_noise(rng, seconds, 40, 400, tilt=-0.5) + 0.15 * tone(seconds, 50, (1.0, 0.3)), 0.35)


def engine(rng, seconds=2.0, freq=40.0, harmonics=(1.0, 0.7, 0.5, 0.35, 0.25, 0.15), rough=0.25):
    """Motor cu ardere interna: armonice ale frecventei de aprindere + zgomot. Pitch-ul se schimba la redare."""
    x = tone(seconds, freq, harmonics)
    x = np.tanh(1.6 * x)
    x += rough * shaped_noise(rng, seconds, 100, 3000) * (0.6 + 0.4 * np.abs(tone(seconds, freq)))
    return normalize(x, 0.7)


def jet(rng, seconds=4.0):
    x = shaped_noise(rng, seconds, 200, 5000, tilt=-0.3) + 0.25 * tone(seconds, 1800, (1.0, 0.4))
    return normalize(x, 0.65)


def rotor(rng, seconds=2.0, rate=5.0):
    """Elicopter: batai (pale) pe un zgomot grav."""
    x = shaped_noise(rng, seconds, 40, 500, tilt=-0.4) * 0.3
    beats = int(round(rate * seconds))
    for i in range(beats):
        b = envelope(0.12, 0.004, 35) * shaped_noise(rng, 0.12, 50, 400)[: int(0.12 * RATE)]
        place(x, b, i * seconds / beats)
    return normalize(x, 0.75)


def hum(rng, seconds=2.0, freq=100.0):
    return normalize(tone(seconds, freq, (1.0, 0.5, 0.2, 0.1)) + 0.1 * shaped_noise(rng, seconds, 200, 2000), 0.5)


def clack_loop(rng, seconds=1.2, hits=(0.0, 0.12, 0.6, 0.72)):
    """Rotile pe sine (sau senilele): lovituri scurte la intervale fixe."""
    x = shaped_noise(rng, seconds, 60, 400) * 0.15
    for h in hits:
        b = envelope(0.08, 0.002, 60) * shaped_noise(rng, 0.08, 150, 2500)[: int(0.08 * RATE)]
        place(x, b, h)
    return normalize(x, 0.7)


def birds(rng, seconds=10.0):
    x = shaped_noise(rng, seconds, 300, 3000) * 0.04
    for _ in range(int(seconds * 1.2)):
        start = rng.uniform(0, seconds)
        n = rng.integers(2, 6)
        f0 = rng.uniform(2500, 4500)
        for k in range(n):
            d = 0.07 + rng.uniform(0, 0.05)
            t = t_axis(d)
            f = f0 * (1 + 0.25 * np.sin(np.pi * t / d)) * rng.uniform(0.9, 1.1)
            chirp = np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.sin(np.pi * t / d) ** 2
            place(x, chirp * 0.25, start + k * (d + 0.03))
    return normalize(x, 0.5)


def bubbles(rng, seconds=4.0, count=40):
    x = shaped_noise(rng, seconds, 80, 600) * 0.15
    for _ in range(count):
        d = rng.uniform(0.04, 0.09)
        t = t_axis(d)
        f = rng.uniform(400, 1100) * (1 + 3 * t / d)
        b = np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.exp(-t * 40)
        place(x, b * rng.uniform(0.2, 0.6), rng.uniform(0, seconds))
    return normalize(x, 0.55)


def crowd(rng, seconds=8.0):
    """Ambianta de oras: trafic indepartat + murmur."""
    x = shaped_noise(rng, seconds, 60, 800, tilt=-0.5) * (0.6 + 0.4 * periodic_lfo(seconds, 3))
    x += 0.3 * shaped_noise(rng, seconds, 250, 1800) * (0.5 + 0.5 * periodic_lfo(seconds, 5, 0.7))
    return normalize(x, 0.45)


def explosion(rng, seconds=2.5):
    x = shaped_noise(rng, seconds, 30, 3000, tilt=-0.5)[: int(seconds * RATE)]
    x = x * envelope(seconds, 0.005, 2.2)
    x += 0.6 * tone(seconds, 45, (1.0,), loop=False) * envelope(seconds, 0.01, 4.0)
    return normalize(lowpass(x, 1800), 0.9)


def thunder(rng, seconds=5.0):
    """Tunetul: un bubuit jos care se rostogoleste (mai multe pulsuri de zgomot filtrat)."""
    x = np.zeros(int(seconds * RATE))
    for k in range(6):
        d = 0.8 + rng.random() * 1.6
        burst = shaped_noise(rng, d, 25, 400, tilt=-0.8)[: int(d * RATE)] * envelope(d, 0.05 + rng.random() * 0.2, 2.5)
        place(x, burst * (1.0 - k * 0.12), k * (0.25 + rng.random() * 0.4))
    return normalize(lowpass(x, 700), 0.95)


def cannon(rng):
    x = explosion(rng, 1.8)
    crack = envelope(0.05, 0.0005, 80) * rng.normal(size=int(0.05 * RATE))
    place(x, crack * 0.8, 0.0)
    return normalize(x, 0.95)


def laser(rng, seconds=0.35, f0=1800.0, f1=300.0):
    t = t_axis(seconds)
    f = f0 * (f1 / f0) ** (t / seconds)
    x = np.sign(np.sin(2 * np.pi * np.cumsum(f) / RATE)) * 0.5 + np.sin(2 * np.pi * np.cumsum(f * 1.5) / RATE) * 0.5
    return normalize(lowpass(x * envelope(seconds, 0.003, 9), 5000), 0.55)


def sweep(rng, seconds=2.0, f0=80.0, f1=1600.0):
    t = t_axis(seconds)
    f = f0 * (f1 / f0) ** (t / seconds)
    x = np.sin(2 * np.pi * np.cumsum(f) / RATE) + 0.4 * shaped_noise(rng, seconds, 300, 6000)[: len(t)]
    return normalize(x * np.sin(np.pi * t / seconds), 0.6)


def bell(rng, freq=440.0, seconds=3.0):
    """Clopot: partiale inarmonice (raporturile unui clopot de biserica), fiecare cu stingerea ei."""
    t = t_axis(seconds)
    ratios = (0.5, 1.0, 1.183, 1.506, 2.0, 2.514, 2.662, 3.011)
    x = sum(np.sin(2 * np.pi * freq * r * t) * np.exp(-t * (1.2 + 1.5 * r)) / (1 + i * 0.4) for i, r in enumerate(ratios))
    return normalize(x * np.minimum(t / 0.004, 1), 0.7)


def chime(rng):
    """Semnalul de anunt (aeroport, gara, ghid audio): trei note."""
    x = np.zeros(int(1.6 * RATE))
    for i, f in enumerate((659.3, 523.3, 392.0)):
        t = t_axis(1.0)
        n = (np.sin(2 * np.pi * f * t) + 0.3 * np.sin(2 * np.pi * 2 * f * t)) * np.exp(-t * 4) * np.minimum(t / 0.01, 1)
        place(x, n, i * 0.3)
    return normalize(x, 0.6)


def horn(rng, seconds=1.2, freqs=(311.0, 370.0)):
    t = t_axis(seconds)
    x = sum(np.tanh(3 * np.sin(2 * np.pi * f * t)) for f in freqs)
    env = np.minimum(t / 0.03, 1) * np.minimum((seconds - t) / 0.08, 1)
    return normalize(lowpass(x * env, 2500), 0.7)


def ping(rng):
    """Sonar: sinus de 1,2 kHz cu un ecou."""
    t = t_axis(2.5)
    x = np.sin(2 * np.pi * 1200 * t) * np.exp(-t * 3.5) * np.minimum(t / 0.005, 1)
    echo = np.zeros_like(x)
    place(echo, x[: int(1.2 * RATE)] * 0.35, 0.9)
    return normalize(x + echo, 0.6)


def click(rng):
    t = t_axis(0.05)
    return normalize(np.sin(2 * np.pi * 1600 * t) * np.exp(-t * 120), 0.5)


def footstep(rng):
    x = shaped_noise(rng, 0.25, 60, 1200)[: int(0.25 * RATE)] * envelope(0.25, 0.003, 30)
    return normalize(x, 0.6)


def squeal(rng, seconds=1.5):
    t = t_axis(seconds)
    f = 2400 + 150 * np.sin(2 * np.pi * 7 * t)
    x = np.sin(2 * np.pi * np.cumsum(f) / RATE) + 0.4 * shaped_noise(rng, seconds, 1500, 6000)[: len(t)]
    return normalize(x * np.minimum(t / 0.05, 1) * np.minimum((seconds - t) / 0.3, 1), 0.45)


def thump(rng):
    t = t_axis(0.4)
    x = np.sin(2 * np.pi * 70 * t) * np.exp(-t * 12) + 0.3 * rng.normal(size=len(t)) * np.exp(-t * 40)
    return normalize(lowpass(x, 800), 0.8)


def splash(rng):
    x = shaped_noise(rng, 1.2, 300, 6000)[: int(1.2 * RATE)] * envelope(1.2, 0.01, 4)
    return normalize(x, 0.6)


def plop(rng):
    t = t_axis(0.15)
    f = 300 * (1 + 4 * t / 0.15)
    return normalize(np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.exp(-t * 25), 0.5)


def crash(rng):
    """Impact metalic (coliziunea): zgomot + partiale metalice."""
    x = explosion(rng, 2.0) * 0.6
    t = t_axis(2.0)
    for f in (180, 263, 397, 611):
        x += 0.2 * np.sin(2 * np.pi * f * t) * np.exp(-t * 2.5)
    return normalize(x, 0.9)


def sparkle(rng):
    x = np.zeros(int(0.8 * RATE))
    for i in range(6):
        t = t_axis(0.3)
        f = 2000 * 2 ** (i / 5)
        place(x, np.sin(2 * np.pi * f * t) * np.exp(-t * 18) * 0.5, i * 0.07)
    return normalize(x, 0.5)


def tune(rng, seconds=8.0):
    """O melodie simpla, vesela, in bucla , pentru oraselul pastel."""
    notes = (0, 2, 4, 7, 9, 7, 4, 2, 0, 4, 7, 12, 9, 7, 4, 2)
    x = np.zeros(int(seconds * RATE))
    step = seconds / len(notes)
    for i, n in enumerate(notes):
        f = 523.25 * 2 ** (n / 12)
        t = t_axis(step * 1.5)
        v = (np.sin(2 * np.pi * f * t) + 0.25 * np.sin(2 * np.pi * 2 * f * t)) * np.exp(-t * 6) * np.minimum(t / 0.01, 1)
        place(x, v * 0.5, i * step)
        if i % 4 == 0:
            place(x, np.sin(2 * np.pi * f / 4 * t) * np.exp(-t * 3) * 0.3, i * step)
    return normalize(x, 0.4)


def church_reverb(x, seconds=3.5, rng=None, loop=True):
    """Reverberatia unei biserici: convolutie (FFT, circulara pentru bucle) cu zgomot care se stinge in ~3,5 s."""
    rng = rng or np.random.default_rng(3)
    n = int(seconds * RATE)
    t = np.arange(n) / RATE
    ir = rng.standard_normal(n) * np.exp(-t * 6.9 / seconds)
    ir = lowpass(ir, 3500)[:n]
    ir[0] = 6.0
    size = len(x) if loop else len(x) + n
    y = np.fft.irfft(np.fft.rfft(x, size) * np.fft.rfft(ir, size), size)
    return normalize(y, np.abs(x).max())


def organ_chorale(rng, seconds=16.0):
    """Un coral simplu (compus aici: I-IV-V-I, patru voci) cu timbrul unei orgi (tuburi labiale) si reverberatie."""
    chords = [(0, 4, 7, 12), (5, 9, 12, 17), (7, 11, 14, 19), (0, 4, 7, 16), (9, 12, 16, 21), (5, 9, 12, 17), (7, 11, 14, 17),
              (0, 4, 7, 12)]
    x = np.zeros(int(seconds * RATE))
    step = seconds / len(chords)
    base = 130.81  # do mic
    for i, chord in enumerate(chords):
        t = t_axis(step)
        env = np.minimum(t / 0.06, 1) * np.minimum((step - t) / 0.08, 1)
        for k, n in enumerate(chord):
            f = base * 2 ** (n / 12) * (0.5 if k == 0 else 1.0)
            v = sum(a * np.sin(2 * np.pi * f * h * t + h) for h, a in ((1, 1.0), (2, 0.5), (3, 0.3), (4, 0.18), (6, 0.08), (8, 0.05)))
            v *= 1 + 0.02 * np.sin(2 * np.pi * 5.5 * t)
            place(x, v * env * (1.2 if k == 0 else 0.7), i * step)
    return normalize(church_reverb(x, 3.0, rng), 0.7)


def crickets(rng, seconds=8.0):
    """Greieri: tril de ~4,5 kHz, in pachete de 3-4 ciripituri, cativa greieri cu ritmuri diferite."""
    x = np.zeros(int(seconds * RATE))
    for k in range(4):
        f = rng.uniform(4200, 4900)
        period = rng.uniform(0.6, 1.1)
        t0 = rng.uniform(0, period)
        while t0 < seconds:
            for c in range(rng.integers(3, 5)):
                n = int(0.03 * RATE)
                t = np.arange(n) / RATE
                chirp = np.sin(2 * np.pi * f * t) * np.sin(np.pi * t / 0.03) ** 2 * rng.uniform(0.3, 0.6) / (1 + k * 0.6)
                place(x, chirp, t0 + c * 0.05)
            t0 += period * rng.uniform(0.9, 1.1)
    return normalize(x, 0.35)


# ---------------------------------------------------------------------------------------------
# Ce sunete are fiecare proiect (numele fisierului -> functia)

def car_door(rng, close=True):
    """Usa de masina: zavorul (click metalic) si bufnitura (mai puternica la inchidere)."""
    x = np.zeros(int(0.7 * RATE))
    t = t_axis(0.08)
    latch = np.sin(2 * np.pi * 2300 * t) * np.exp(-t * 90) + 0.5 * rng.normal(size=len(t)) * np.exp(-t * 150)
    place(x, latch * (0.35 if close else 0.6), 0.0 if not close else 0.03)
    place(x, thump(rng) * (1.0 if close else 0.35), 0.0)
    return normalize(lowpass(x, 5000), 0.85 if close else 0.6)


def hydraulic(rng, seconds=1.1):
    """Amortizoarele haionului: suieratul pistonului, apoi bufnitura de la capat."""
    x = shaped_noise(rng, seconds, 300, 3000)[: int(seconds * RATE)] * 0.25 * envelope(seconds, 0.15, 1.2)
    place(x, thump(rng) * 0.6, seconds - 0.4)
    return normalize(x, 0.7)


def engine_start(rng):
    """Demarorul (bazait periodic), apoi motorul care porneste si se linisteste la ralanti."""
    seconds = 2.2
    t = t_axis(seconds)
    starter = np.sin(2 * np.pi * 18 * t) ** 8 * shaped_noise(rng, seconds, 200, 2000)[: len(t)]
    starter *= (t < 0.8)
    f = np.where(t < 0.8, 0.0, 30 + 60 * np.exp(-(t - 0.8) * 3.0))
    phase = 2 * np.pi * np.cumsum(f) / RATE
    motor = sum(a * np.sin(k * phase) for k, a in enumerate((1.0, 0.6, 0.4, 0.3), 1)) * (t >= 0.8)
    motor *= np.minimum(np.maximum(t - 0.8, 0) / 0.1, 1)
    return normalize(lowpass(starter * 0.5 + motor * 0.6, 3000), 0.8)


def shutter(rng):
    x = np.zeros(int(0.25 * RATE))
    place(x, click(rng), 0.0)
    place(x, shaped_noise(rng, 0.08, 1000, 8000)[: int(0.08 * RATE)] * envelope(0.08, 0.002, 60) * 0.5, 0.06)
    place(x, click(rng) * 0.8, 0.12)
    return normalize(x, 0.6)



def space_pad(rng, seconds=12.0):
    """Ambianta spatiului: acorduri joase care respira (LFO-uri periodice) si un fosnet filtrat, in bucla."""
    x = np.zeros(int(seconds * RATE))
    for i, f in enumerate((55.0, 82.4, 110.0, 164.8, 220.0)):
        x += tone(seconds, f, (1.0, 0.3, 0.12)) * (0.4 + 0.6 * periodic_lfo(seconds, 1 + i % 3, i * 1.3)) / (1 + i * 0.5)
    x += 0.25 * shaped_noise(rng, seconds, 200, 1500) * periodic_lfo(seconds, 2, 0.7)
    return normalize(x, 0.6)


def bamboo_knock(rng):
    """Lovitura tevii de bambus in piatra (shishi-odoshi): rezonante scurte de lemn gol."""
    t = t_axis(0.6)
    x = np.zeros(len(t))
    for f, a, d in ((410.0, 1.0, 14.0), (1130.0, 0.5, 22.0), (2050.0, 0.25, 35.0), (230.0, 0.4, 10.0)):
        x += a * np.sin(2 * np.pi * f * t) * np.exp(-t * d)
    x += 0.6 * rng.normal(size=len(t)) * np.exp(-t * 120)
    return normalize(x, 0.8)


def trickle(rng, seconds=6.0):
    """Susurul apei care curge in iaz: zgomot filtrat care respira + bule mici."""
    x = lowpass(shaped_noise(rng, seconds, 400, 5000)[: int(seconds * RATE)], 3000) * (0.6 + 0.4 * periodic_lfo(seconds, 3))
    return normalize(x * 0.5 + bubbles(rng, seconds, 80)[: int(seconds * RATE)], 0.5)


RECIPES = {
    "p01_zbor": {"motor_elice": lambda r: engine(r, 2.0, 55.0, (1.0, 0.8, 0.6, 0.4, 0.3)), "vant": wind,
                 "atingere": thump, "avertizare": lambda r: horn(r, 0.5, (880.0,))},
    "p02_relief_srtm": {"vant": wind, "pas": footstep, "click": click},
    "p03_submarin": {"sonar": ping, "motor_sub": lambda r: hum(r, 2.0, 60.0), "valuri": sea, "bule": bubbles},
    "p04_tampa_postavaru": {"vant": wind, "pasari": birds, "telegondola": lambda r: hum(r, 2.0, 120.0),
                            "pas": footstep, "clopotel": lambda r: bell(r, 880.0, 2.0)},
    "p05_batalie_spatiala": {"motor_nava": lambda r: hum(r, 2.0, 70.0), "laser": laser, "laser_inamic": lambda r: laser(r, 0.3, 1200.0, 200.0),
                             "explozie": explosion, "hiperspatiu": sweep},
    "p06_titanic": {"valuri": sea, "motor_vapor": lambda r: engine(r, 2.0, 18.0, (1.0, 0.6, 0.3), 0.4),
                    "sirena": lambda r: horn(r, 3.0, (110.0, 138.6)), "impact": crash},
    "p07_mordor": {"vant": wind, "vulcan": lambda r: normalize(shaped_noise(r, 8.0, 20, 300, -0.8), 0.8),
                   "pasari": birds, "pas": footstep},
    "p08_oras": {"oras": crowd, "clopot": lambda r: bell(r, 220.0, 5.0), "pas": footstep, "pasari": birds},
    "p09_otopeni": {"reactor": jet, "vant": wind, "anunt": chime, "ploaie": rain},
    "p10_tren": {"motor_tren": lambda r: hum(r, 2.0, 95.0), "roti": clack_loop, "claxon": lambda r: horn(r, 1.5, (370.0, 466.2)),
                 "frana": squeal, "ploaie": rain, "anunt": chime},
    "p11_muzeu": {"sala": room_tone, "pas": footstep, "ghid": chime, "click": click},
    "p12_acvariu": {"pompa": bubbles, "camera": room_tone, "hrana": plop},
    "p13_bran_fundata": {"motor_masina": lambda r: engine(r, 2.0, 35.0), "vant": wind, "pasari": birds,
                         "claxon": lambda r: horn(r, 0.6, (415.3, 523.3))},
    "p14_tancuri": {"motor_tanc": lambda r: engine(r, 2.0, 28.0, (1.0, 0.9, 0.7, 0.5, 0.4, 0.3), 0.45),
                    "senile": lambda r: clack_loop(r, 1.0, tuple(i * 0.125 for i in range(8))), "tun": cannon,
                    "explozie": explosion, "elicopter": rotor, "vant": wind},
    "p15_oras_pastel": {"melodie": tune, "pasari": birds, "click": click, "sclipire": sparkle, "clopotel": lambda r: bell(r, 1320.0, 1.5)},
    "p25_trafic": {"trafic": lambda r: normalize(shaped_noise(r, 8.0, 30, 900, -0.7), 0.6), "motor": lambda r: engine(r, 2.0, 32.0),
                   "claxon": lambda r: horn(r, 0.5, (392.0, 466.2)), "semafor": lambda r: horn(r, 0.12, (988.0,)),
                   "pasari": birds, "click": click},
    "p26_planete": {"vant": wind, "valuri": sea, "pasi": footstep, "pasari": birds, "spatiu": lambda r: normalize(room_tone(r, 8.0) + 0.3 * hum(r, 8.0, 55.0), 0.4),
                    "aterizare": lambda r: sweep(r, 2.5, 900.0, 90.0), "click": click},
    "p27_drone": {"rotoare": lambda r: engine(r, 2.0, 190.0, (1.0, 0.6, 0.4, 0.25, 0.15, 0.1), 0.35), "vant": wind, "pasari": birds,
                  "explozie": explosion, "click": click, "misiune": chime},
    "p28_depozit": {"hala": lambda r: normalize(room_tone(r, 6.0) + 0.3 * hum(r, 6.0, 120.0)),
                    "motor": lambda r: engine(r, 2.0, 220.0, (1.0, 0.5, 0.3, 0.2), 0.2), "lift": lambda r: sweep(r, 1.2, 160.0, 420.0),
                    "banda": lambda r: clack_loop(r, 1.2, (0.0, 0.3, 0.6, 0.9)), "bip": ping, "click": click},
    "p29_lupte": {"lupta": crowd, "sabii": lambda r: clack_loop(r, 1.0, (0.0, 0.17, 0.45, 0.7, 0.82)), "sageti": lambda r: laser(r, 0.5, 2600.0, 700.0),
                  "corn": lambda r: horn(r, 2.0, (196.0, 294.0)), "muschete": cannon, "galop": lambda r: clack_loop(r, 0.8, (0.0, 0.1, 0.4, 0.5)),
                  "vant": wind, "ploaie": rain, "click": click},
    "p30_dialog": {"pasari": birds, "vant": wind, "pasi": footstep, "click": click, "monede": sparkle,
                   "voce": lambda r: normalize(tone(0.07, 240.0, (1.0, 0.6, 0.3), False) * envelope(0.07, 0.005, 45), 0.4),
                   "pagina": lambda r: normalize(shaped_noise(r, 0.3, 900, 6000)[: int(0.3 * RATE)] * envelope(0.3, 0.02, 14), 0.4),
                   "obiect": lambda r: bell(r, 1320.0, 1.0), "sarcina": chime, "nivel": lambda r: horn(r, 1.0, (392.0, 523.0)),
                   "ciocan": lambda r: normalize(sum(np.roll(np.pad(bell(r, 2200.0, 0.4), (0, int(1.2 * RATE) - int(0.4 * RATE))), int(k * RATE)) for k in (0.0, 0.6)), 0.6),
                   "poarta": lambda r: squeal(r, 1.5)},
    "p31_meteo": {"ploaie": rain, "ploaie_tare": lambda r: normalize(rain(r, 6.0) + 0.6 * shaped_noise(r, 6.0, 80, 900, -0.4)[: int(6.0 * RATE)], 0.8),
                  "vant": wind, "pasari": birds, "greieri": lambda r: normalize(tone(4.0, 4200.0, (1.0,)) * (periodic_lfo(4.0, 28) > 0.3) * (0.5 + 0.5 * periodic_lfo(4.0, 2)), 0.25),
                  "zapada": lambda r: normalize(lowpass(wind(r, 8.0), 500), 0.4), "tunet": lambda r: thunder(r, 5.0),
                  "trasnet": lambda r: normalize(shaped_noise(r, 1.2, 200, 8000)[: int(1.2 * RATE)] * envelope(1.2, 0.002, 6.0), 0.9),
                  "moara": lambda r: clack_loop(r, 2.0, (0.0, 0.5, 1.0, 1.5)), "click": click},
    "p32_harta": {"pasari": birds, "vant": wind, "valuri": sea, "pasi": footstep, "click": click, "ping": ping,
                  "sarcina": chime, "gata": sparkle, "locatie": lambda r: bell(r, 523.0, 2.5), "cufar": thump},
    "p16_pompei": {"multime": crowd, "pasari": birds, "pasi": footstep, "vant": wind, "click": click,
                   "fantana": lambda r: normalize(lowpass(shaped_noise(r, 4.0, 300, 4000)[: int(4.0 * RATE)], 2500) * 0.5 + bubbles(r, 4.0, 60), 0.5),
                   "cicade": lambda r: normalize(tone(4.0, 5200.0, (1.0,)) * (periodic_lfo(4.0, 60) > 0.0) * (0.6 + 0.4 * periodic_lfo(4.0, 3)), 0.2),
                   "bubuit": lambda r: thunder(r, 6.0), "explozie": explosion, "clopot": lambda r: bell(r, 392.0, 3.0)},
    "p17_karting": {"motor": lambda r: engine(r, 2.0, 62.0, (1.0, 0.8, 0.6, 0.5, 0.4, 0.3, 0.2), 0.35),
                    "derapaj": squeal, "lovitura": thump, "start": ping, "final": chime, "vant": wind,
                    "pasari": birds, "multime": crowd, "click": click},
    "p18_glob": {"ambianta": lambda r: hum(r, 6.0, 55.0), "click": click, "zbor": lambda r: sweep(r, 1.2, 180.0, 900.0),
                 "avion": jet, "cutremur": lambda r: thunder(r, 3.0), "ping": ping, "vant": wind},
    "p19_configurator": {"usa_deschide": lambda r: car_door(r, False), "usa_inchide": car_door,
                         "capota": lambda r: car_door(r, True) * 0.8, "hayon": hydraulic, "click": click,
                         "pornire": engine_start, "motor": lambda r: engine(r, 2.0, 30.0), "sala": room_tone,
                         "afara": lambda r: normalize(wind(r) * 0.6 + birds(r, 8.0)[: int(8.0 * RATE)] * 0.5, 0.6),
                         "foto": shutter, "vopsea": sparkle},
    "p20_multiplayer": {"laser": laser, "impact": thump, "explozie": lambda r: explosion(r, 1.5),
                        "aparitie": lambda r: sweep(r, 0.8, 200.0, 1400.0), "plutire": lambda r: hum(r, 2.0, 90.0),
                        "vant": wind, "intrare": chime, "click": click, "scor": ping},
    "p21_galaxie": {"spatiu": space_pad, "coliziune": lambda r: thunder(r, 6.0), "zbor": lambda r: sweep(r, 1.4, 90.0, 600.0),
                    "click": click, "start": sparkle, "mod": chime},
    "p22_fluid": {"gradina": lambda r: normalize(birds(r, 10.0) * 0.7 + lowpass(wind(r, 10.0), 600)[: int(10.0 * RATE)] * 0.3, 0.6),
                  "susur": trickle, "tok": bamboo_knock, "picatura": plop, "plescait": splash, "ploaie": rain,
                  "clopotel": chime, "click": click, "foc": lambda r: normalize(lowpass(shaped_noise(r, 4.0, 60, 2000, -0.5), 1200)[: int(4.0 * RATE)], 0.4)},
    "p23_webxr": {"orga": organ_chorale,
                  "interior": lambda r: normalize(lowpass(room_tone(r, 8.0), 400)[: int(8.0 * RATE)] * 0.6 + church_reverb(
                      shaped_noise(r, 8.0, 200, 1500) * 0.05, 3.0, r), 0.25),
                  "pas": lambda r: church_reverb(np.concatenate([footstep(r), np.zeros(int(1.5 * RATE))]), 1.6, r, False),
                  "clopot": lambda r: church_reverb(np.concatenate([bell(r, 196.0, 5.0), np.zeros(RATE)]), 2.0, r, False),
                  "teleport": lambda r: normalize(sweep(r, 0.5, 300.0, 1400.0) * envelope(0.5, 0.02, 5.0), 0.5),
                  "apuca": click, "lasa": thump, "punct": chime},
    "p24_planetariu": {"spatiu": space_pad, "zbor": lambda r: sweep(r, 1.6, 120.0, 900.0), "click": click,
                       "noapte": lambda r: normalize(crickets(r, 8.0) + lowpass(wind(r, 8.0), 500)[: int(8.0 * RATE)] * 0.25, 0.4),
                       "eclipsa": lambda r: bell(r, 330.0, 4.0), "timp": lambda r: normalize(sweep(r, 0.6, 400.0, 2400.0), 0.4)},
}


def make(project):
    recipes = RECIPES[project]
    out = os.path.join(ROOT, project, "assets", "sunete")
    for i, (name, fn) in enumerate(sorted(recipes.items())):
        rng = np.random.default_rng(1000 + i)
        write_wav(os.path.join(out, name + ".wav"), fn(rng))
    print(f"{project}: {len(recipes)} sunete in {os.path.relpath(out)}")


if __name__ == "__main__":
    for p in sys.argv[1:] or sorted(RECIPES):
        make(p)
