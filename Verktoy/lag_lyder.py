"""Lager alle lydene i spillet fra bunnen av, uten opptak eller nedlastede lyder. Trenger numpy og scipy.

    python Verktoy/lag_lyder.py <mappe>        # skriver WAV-filene dit, vanligvis Import/lyder
Importeres deretter med Verktoy/importer_lyder.py. Samme kode gir samme lyder hver gang.

Alt med tone ligger i D-dur, så lyder som kommer samtidig, passer sammen. Flere varianter av samme lyd heter _1, _2 …
"""
import os
import sys
import wave
import zlib

import numpy as np
from scipy.signal import butter, fftconvolve, istft, lfilter, sosfilt, stft

SR = 48000
TAU = 2 * np.pi
# Toner i Hz, D-dur.
D2, G2, A2, B2, D3, E3, FS3, G3, A3, B3 = 73.42, 98.0, 110.0, 123.47, 146.83, 164.81, 185.0, 196.0, 220.0, 246.94
D4, E4, FS4, G4, A4, B4 = 293.66, 329.63, 369.99, 392.0, 440.0, 493.88
D5, E5, FS5, A5, B5, D6, E6, FS6, A6, D7 = 587.33, 659.26, 739.99, 880.0, 987.77, 1174.66, 1318.51, 1479.98, 1760.0, 2349.32

LYDER = {}
rng = np.random.default_rng(0)


def lyd(varianter=1, styrke=-16.0):
    """styrke er lydstyrken i de høyeste 50 ms, i dBFS. Hvor høyt den spilles i spillet, står i Lyd/LydRegler.cpp."""
    def ta(funksjon):
        for nummer in range(varianter):
            navn = funksjon.__name__ + ("_%d" % (nummer + 1) if varianter > 1 else "")
            LYDER[navn] = (funksjon, nummer, styrke)
        return funksjon
    return ta


# --- Byggeklosser ---

def tid(sekunder):
    return np.arange(int(sekunder * SR)) / SR


def fall(sekunder, tau, angrep=0.002):
    t = tid(sekunder)
    return np.minimum(t / angrep, 1.0) * np.exp(-t / tau)


def sving(sekunder, topp, opp=2.0, ned=2.0):
    """Myk bue fra 0 til 1 og tilbake, med toppen etter andelen topp."""
    x = np.linspace(0, 1, int(sekunder * SR))
    return np.where(x < topp, (x / topp) ** opp, ((1 - x) / (1 - topp)) ** ned)


def glid(sekunder, fra, til, tau=None):
    """Frekvens som glir. Uten tau: jevnt i tonehøyde. Med tau: raskt først."""
    t = tid(sekunder)
    if tau is None:
        return fra * (til / fra) ** (t / sekunder)
    return til + (fra - til) * np.exp(-t / tau)


def tone(frekvens, overtoner=(1.0,), fase=0.0):
    p = TAU * np.cumsum(frekvens) / SR + fase
    return sum(a * np.sin((n + 1) * p) for n, a in enumerate(overtoner))


def fast(sekunder, frekvens):
    return np.full(int(sekunder * SR), float(frekvens))


def stoy(sekunder, senter, bredde):
    """Støy der båndet flytter seg. senter er Hz (tall eller bue), bredde er i oktaver."""
    n = int(sekunder * SR)
    f, tt, z = stft(rng.standard_normal(n), SR, nperseg=512, noverlap=384)
    midt = np.interp(tt * SR, np.arange(n), np.broadcast_to(np.asarray(senter, float), (n,)))
    bredde = np.interp(tt * SR, np.arange(n), np.broadcast_to(np.asarray(bredde, float), (n,)))
    avstand = np.log2(np.maximum(f, 20.0))[:, None] - np.log2(midt)[None, :]
    _, y = istft(z * np.exp(-0.5 * (avstand / bredde[None, :]) ** 2), SR, nperseg=512, noverlap=384)
    y = np.pad(y, (0, max(0, n - len(y))))[:n]
    return y / (np.std(y) + 1e-9) * 0.25


def filtrer(x, type_, hz, orden=2):
    return sosfilt(butter(orden, hz, type_, fs=SR, output="sos"), x, axis=-1)


def klokke(frekvens, sekunder, tau, deler=((1, 1.0), (2.0, 0.5), (3.01, 0.28), (4.17, 0.16), (5.43, 0.09)), angrep=0.002):
    """Klar klokke. De lyse deltonene dør ut først."""
    t = tid(sekunder)
    ut = np.zeros(len(t))
    for forhold, a in deler:
        if frekvens * forhold < 16000:
            ut += a * np.sin(TAU * frekvens * forhold * t + rng.uniform(0, TAU)) * np.exp(-t * forhold ** 0.8 / tau)
    return ut * np.minimum(t / angrep, 1.0)


def streng(frekvens, sekunder, demping=0.996, lyshet=0.5):
    """Knipset streng (Karplus-Strong)."""
    n = int(sekunder * SR)
    periode = SR / frekvens - lyshet
    hel = int(periode)
    rest = periode - hel
    puls = np.zeros(n)
    puls[:hel] = filtrer(rng.uniform(-1, 1, hel), "low", 7000)
    # Lavpass og brøkdel av en prøve i samme sløyfe, så tonen stemmer.
    sloyfe = np.convolve([1 - lyshet, lyshet], [1 - rest, rest]) * demping
    a = np.zeros(hel + 3)
    a[0] = 1.0
    a[hel:hel + 3] -= sloyfe
    return lfilter([1.0], a, puls)


def legg(*deler, lengde=None):
    """Legger sammen (start i sekunder, lyd, styrke)."""
    n = max(int(s * SR) + np.shape(x)[-1] for s, x, _ in deler)
    if lengde:
        n = max(n, int(lengde * SR))
    ut = np.zeros(n)
    for s, x, a in deler:
        i = int(s * SR)
        ut[i:i + len(x)] += a * x
    return ut


def rom(x, tau=0.25, mengde=0.2, lys=6000, stereo=True, forsinkelse=0.012):
    """Etterklang. Gir to kanaler når stereo er satt."""
    kanaler = []
    for _ in range(2 if stereo else 1):
        n = int(tau * 5 * SR)
        ir = rng.standard_normal(n) * np.exp(-np.arange(n) / SR / tau)
        ir = filtrer(filtrer(ir, "low", lys, 1), "high", 250)
        ir = np.concatenate([np.zeros(int(forsinkelse * SR)), ir / np.sqrt(np.sum(ir ** 2))])
        vaat = fftconvolve(x, ir)
        kanaler.append(np.pad(x, (0, len(vaat) - len(x))) + mengde * vaat)
    return np.array(kanaler) if stereo else kanaler[0]


def varm(x, driv):
    return np.tanh(x * driv) / np.tanh(driv)


def korn(sekunder, antall, lag, tetthet=1.0):
    """Mange små lyder spredt utover. tetthet over 1 samler dem i starten."""
    n = int(sekunder * SR)
    ut = np.zeros(n + SR)
    for _ in range(antall):
        bit = lag()
        i = int(rng.uniform() ** tetthet * n * 0.92)
        ut[i:i + len(bit)] += bit * rng.uniform(0.3, 1.0)
    return ut[:n]


def knitring(sekunder, antall, tetthet=1.4):
    def bit():
        d = rng.uniform(0.002, 0.009)
        return filtrer(rng.standard_normal(int(d * SR * 4)) * fall(d * 4, d, 0.0003)[:int(d * SR * 4)], "high", rng.uniform(1500, 4000))
    return korn(sekunder, antall, bit, tetthet)


def glitter(sekunder, antall, toner, tau=0.12, tetthet=1.0):
    return korn(sekunder, antall, lambda: klokke(rng.choice(toner), 0.5, tau * rng.uniform(0.6, 1.3)), tetthet)


def dunk(fra, til, sekunder, tau, glidetid=0.03):
    return tone(glid(sekunder, fra, til, glidetid)) * fall(sekunder, tau, 0.001)


# --- Angrep, ett sett per element ---

@lyd(3, -17)
def attack_fire(v):
    d = 0.34 + 0.02 * v
    sus = stoy(d, 500 + 2300 * sving(d, 0.35), 0.75) * sving(d, 0.3, 1.6, 2.2)
    dyp = stoy(d, 180 + 260 * sving(d, 0.4), 0.7) * sving(d, 0.4, 1.5, 1.8)
    kant = tone(glid(d, 900 + 90 * v, 260)) * sving(d, 0.22, 2, 4)
    return rom(legg((0, sus, 1), (0, dyp, 0.9), (0, kant, 0.05), (0.07, knitring(d, 26), 0.10)), 0.10, 0.12, stereo=False)


@lyd(4, -17)
def attack_sound(v):
    # Fire akkorder på rad: D, B, G, A. Spilles i rekkefølge, ett slag hver.
    grunn = (D3, B2, G2 * 2, A2 * 2)[v]
    d = 0.5
    slag = legg(*[(0.004 * i, streng(grunn * f, d, 0.9965), a) for i, (f, a) in enumerate(((1, 1), (1.4983, 0.8), (2, 0.7), (2.9966, 0.25)))])
    slag = filtrer(slag / np.max(np.abs(slag)), "high", 90)
    vrengt = filtrer(filtrer(varm(slag, 7.0), "low", 4200, 2), "high", 100)
    t = np.arange(len(vrengt)) / SR
    vrengt *= np.exp(-t / 0.17) * np.minimum((len(t) / SR - t) / 0.05, 1)
    lys = klokke(grunn * 4, 0.35, 0.09) * 0.10
    return rom(legg((0, vrengt, 1), (0, lys, 1), (0, dunk(150, 60, 0.15, 0.045), 0.7)), 0.12, 0.15, 5000, stereo=False)


@lyd(3, -17)
def attack_bloom(v):
    d = 0.46
    sus = stoy(d, 700 + 1500 * sving(d, 0.42), 0.55) * sving(d, 0.42, 1.8, 2.0)
    blad = stoy(d, 5200, 0.5) * sving(d, 0.5, 2, 2) * (0.6 + 0.4 * np.sin(TAU * (23 + 3 * v) * tid(d)))
    toner = ((A4, D5), (B4, E5), (FS4, B4))[v]
    fl = sum(tone(fast(d, f), (1, 0.18, 0.06)) * sving(d, 0.3, 1.4, 2.4) for f in toner)
    return rom(legg((0, sus, 1), (0, blad, 0.35), (0.02, fl, 0.045)), 0.16, 0.2, stereo=False)


# --- Horden ---

@lyd(4, -19)
def hit(v):
    kropp = dunk(300 + 25 * v, 105, 0.13, 0.03, 0.018)
    smekk = stoy(0.07, 1500 + 250 * v, 0.7) * fall(0.07, 0.013, 0.0006)
    return legg((0, kropp, 0.6), (0, smekk, 1.5))


@lyd(5, -19)
def enemy_die(v):
    d = 0.3
    poff = stoy(d, glid(d, 1900, 420), 0.8) * fall(d, 0.055, 0.004)
    boble = tone(glid(0.16, (520, 590, 470, 640, 555)[v], (1100, 1250, 990, 1330, 1170)[v])) * sving(0.16, 0.3, 1, 2.2)
    gnist = klokke((D6, E6, B5, FS6, A5)[v], 0.28, 0.05)
    return rom(legg((0, poff, 0.9), (0.012, boble, 0.20), (0.03, gnist, 0.10), (0, dunk(210, 90, 0.1, 0.03), 0.35)), 0.08, 0.12, stereo=False)


@lyd(1, -18)
def shockwave(v):
    """Sjokkbølgen fra Resonance."""
    d = 0.6
    bass = dunk(170, 48, d, 0.16, 0.06)
    ring = tone(glid(d, D4, D3), (1, 0.5, 0.35, 0.2)) * (0.5 + 0.5 * np.sin(TAU * 27.5 * tid(d))) * fall(d, 0.13, 0.004)
    return rom(varm(legg((0, bass, 0.7), (0, ring, 0.6), (0, tone(glid(d, D5, D4), (1, 0.4)) * fall(d, 0.09, 0.003), 0.3), (0, stoy(d, glid(d, 4200, 700), 0.8) * fall(d, 0.08), 0.9)), 1.4), 0.2, 0.2)


# --- Spilleren ---

@lyd(3, -14)
def player_hurt(v):
    d = 0.34
    slag = dunk(260 - 15 * v, 62, d, 0.07, 0.03)
    knas = varm(stoy(0.14, 900 + 120 * v, 0.9) * fall(0.14, 0.03, 0.0006), 3.0)
    skjev = (tone(glid(d, 415, 300), (1, 0.5, 0.3)) + tone(glid(d, 440, 311), (1, 0.5, 0.3))) * fall(d, 0.07)
    return rom(legg((0, slag, 1), (0, knas, 0.55), (0, skjev, 0.14)), 0.10, 0.12, 3500, stereo=False)


@lyd(1, -15)
def player_death(v):
    slag = dunk(200, 36, 1.4, 0.4, 0.09)
    sug = stoy(1.8, glid(1.8, 2600, 160), 0.7) * fall(1.8, 0.45, 0.01)
    toner = [(0.10 + 0.26 * i, klokke(f, 2.2, 0.55 + 0.12 * i, angrep=0.004), 0.20) for i, f in enumerate((A4, FS4, E4, B3))]
    bunn = sum(tone(fast(2.6, f), (1, 0.3, 0.1)) for f in (B2, FS3, D4)) * sving(2.6, 0.35, 1.2, 1.6)
    return rom(legg((0, slag, 0.9), (0, sug, 0.5), (0.3, bunn, 0.07), *toner), 0.75, 0.45, 4500)


# --- Belønning ---

@lyd(1, -20)
def exp(v):
    """Tonen heves i spillet når mange plukkes opp på rad."""
    return rom(legg((0, klokke(D6, 0.3, 0.055), 0.5), (0.028, klokke(A6, 0.32, 0.05), 0.42)), 0.09, 0.14, 9000, stereo=False)


@lyd(1, -21)
def near_miss(v):
    """Et kort sus forbi øret med en lys tone. Tonen heves i spillet for hver på rad."""
    sus = stoy(0.2, glid(0.2, 1500, 5200), 0.7) * sving(0.2, 0.35, 1.6, 2.4)
    return rom(legg((0, sus, 0.6), (0.05, klokke(D6, 0.3, 0.05), 0.26)), 0.08, 0.12, 9000, stereo=False)


@lyd(1, -15)
def level_up(v):
    lop = [(0.065 * i, klokke(f, 1.5, 0.26), 0.34) for i, f in enumerate((D5, FS5, A5, D6, FS6))]
    topp = [(0.33, klokke(f, 2.0, 0.5), a) for f, a in ((D6, 0.34), (A5, 0.26), (FS6, 0.22), (D7, 0.12))]
    t = 1.7
    kor = sum(tone(fast(t, f * s), (1, 0.4, 0.2, 0.1)) for f in (D4, A4, FS4, D5) for s in (0.997, 1.003)) * sving(t, 0.24, 1.2, 2.2)
    sus = stoy(0.45, glid(0.45, 700, 7000), 0.6) * sving(0.45, 0.8, 2, 2)
    return rom(legg(*lop, *topp, (0.05, kor, 0.035), (0, sus, 0.18), (0.33, glitter(0.9, 16, (D6, FS6, A6, D7), 0.1, 1.5), 0.10), (0.33, dunk(130, 73, 0.4, 0.12), 0.45)), 0.55, 0.35, 8000)


@lyd(1, -17)
def card_pick(v):
    klapp = stoy(0.05, 2600, 0.6) * fall(0.05, 0.01, 0.0005)
    toner = [(0.015 + 0.055 * i, klokke(f, 1.1, 0.24), 0.36) for i, f in enumerate((A5, D6, FS6))]
    return rom(legg((0, klapp, 0.5), (0, dunk(240, 110, 0.16, 0.04), 0.5), *toner), 0.35, 0.28, 8000)


# --- Trail (Q) og Burst (E) ---

@lyd(1, -16)
def trail_fire(v):
    d = 1.1
    opp = stoy(d, glid(d, 350, 1500, 0.2), 0.9) * sving(d, 0.16, 1.2, 1.7)
    dur = stoy(d, 130, 0.6) * sving(d, 0.2, 1, 1.5) * (0.75 + 0.25 * np.sin(TAU * 11 * tid(d)))
    return rom(legg((0, opp, 1), (0, dur, 0.9), (0.04, knitring(1.0, 90), 0.16), (0, dunk(170, 60, 0.3, 0.08), 0.5)), 0.22, 0.18)


@lyd(1, -16)
def trail_sound(v):
    lop = [(0.0625 * i, tone(fast(0.2, f), (1, 0.45, 0.3, 0.18, 0.1)) * fall(0.2, 0.05), 0.5) for i, f in enumerate((D4, A4, D5, FS5, A5, D6, A5, FS5))]
    sus = stoy(0.7, glid(0.7, 500, 5000), 0.6) * sving(0.7, 0.3, 1.5, 2)
    x = legg(*lop, (0, sus, 0.3), (0, dunk(160, 55, 0.3, 0.09), 0.8))
    ekko = legg((0, x, 1), (0.19, x, 0.35), (0.38, x, 0.13))
    return rom(varm(ekko, 1.2), 0.22, 0.2)


@lyd(1, -16)
def trail_bloom(v):
    d = 1.0
    lop = [(0.085 * i, legg((0, dunk(f * 0.5, f, 0.3, 0.09, 0.012), 0.6), (0, klokke(f, 0.5, 0.12), 0.25)), 0.5) for i, f in enumerate((D4, FS4, A4, B4, D5, FS5))]
    blad = stoy(d, 4300, 0.6) * sving(d, 0.25, 1.4, 1.6) * (0.55 + 0.45 * np.sin(TAU * 17 * tid(d)))
    jord = stoy(d, 260, 0.6) * sving(d, 0.2, 1.2, 2)
    return rom(legg(*lop, (0, blad, 0.35), (0, jord, 0.5)), 0.3, 0.25)


@lyd(1, -13)
def burst_fire(v):
    slag = dunk(190, 38, 1.0, 0.22, 0.05)
    brak = varm(stoy(1.2, glid(1.2, 1500, 170, 0.16), 1.0) * fall(1.2, 0.2, 0.002), 2.2)
    sug = stoy(0.12, glid(0.12, 500, 3500), 0.6) * sving(0.12, 0.9, 2, 1)
    return rom(varm(legg((0, sug, 0.4), (0.09, slag, 1.0), (0.09, brak, 0.7), (0.16, knitring(1.1, 80), 0.18)), 1.5), 0.35, 0.28, 4500)


@lyd(1, -13)
def burst_sound(v):
    akk = legg(*[(0.003 * i, streng(D2 * f, 1.4, 0.9985), a) for i, (f, a) in enumerate(((1, 1), (2, 0.9), (2.9966, 0.8), (4, 0.7), (5.04, 0.3)))])
    akk = filtrer(varm(akk / np.max(np.abs(akk)), 9.0), "low", 4600)
    akk *= np.exp(-np.arange(len(akk)) / SR / 0.45) * np.minimum((len(akk) - np.arange(len(akk))) / (0.1 * SR), 1)
    return rom(varm(legg((0, akk, 0.8), (0, dunk(200, 42, 0.8, 0.2, 0.05), 1.0), (0, stoy(0.3, 5200, 0.8) * fall(0.3, 0.06), 0.4), (0.05, glitter(0.7, 10, (D6, A6, FS6), 0.08), 0.10)), 1.3), 0.35, 0.28, 6000)


@lyd(1, -14)
def burst_bloom(v):
    slag = dunk(180, 55, 0.7, 0.15, 0.05)
    pust = stoy(1.0, glid(1.0, 2800, 500), 0.8) * fall(1.0, 0.2, 0.012)
    akk = [(0.02 + 0.018 * i, klokke(f, 1.8, 0.42), 0.26) for i, f in enumerate((D4, A4, D5, FS5, A5))]
    blad = stoy(1.2, 5000, 0.6) * sving(1.2, 0.2, 1, 1.8) * (0.55 + 0.45 * np.sin(TAU * 14 * tid(1.2)))
    return rom(legg((0, slag, 1.0), (0, pust, 0.6), (0, blad, 0.22), *akk, (0.15, glitter(1.0, 14, (D6, FS6, A6, B5), 0.12), 0.09)), 0.5, 0.35, 7000)


# --- Bosser ---

@lyd(1, -14)
def boss_warning(v):
    # Dyp bjelle med en svak liten ters: noe er på vei.
    deler = ((0.5, 0.8), (1, 1.0), (1.19, 0.55), (1.5, 0.35), (2.0, 0.45), (2.52, 0.2), (3.01, 0.15), (4.1, 0.08))
    bjelle = legg((0, klokke(D3, 3.4, 1.0, deler, 0.004), 0.6), (0.9, klokke(D3, 3.0, 0.9, deler, 0.004), 0.5))
    lys = legg((0, klokke(D4, 2.4, 0.5, deler, 0.003), 0.35), (0.9, klokke(D4, 2.4, 0.5, deler, 0.003), 0.3))
    drone = tone(fast(3.0, D2), (1, 0.6, 0.4, 0.25, 0.15)) * sving(3.0, 0.45, 1.5, 1.5)
    return rom(legg((0, bjelle, 1), (0, lys, 1), (0, drone, 0.16), (0, dunk(110, 36, 1.0, 0.3, 0.08), 0.7), (0.9, dunk(110, 36, 1.0, 0.3, 0.08), 0.6)), 0.9, 0.45, 3500)


@lyd(1, -13)
def boss_down(v):
    slag = dunk(170, 32, 1.6, 0.4, 0.08)
    brak = varm(stoy(1.6, glid(1.6, 1400, 120, 0.25), 1.0) * fall(1.6, 0.3), 2.0)
    fan = []
    for start, toner in ((0.45, (D4, FS4, A4)), (0.65, (G4, B4, D5)), (0.85, (A4, D5, FS5, A5, D6))):
        for f in toner:
            fan.append((start, klokke(f, 2.4, 0.6 if start > 0.8 else 0.2), 0.20))
            lengde = 1.6 if start > 0.8 else 0.2
            fan.append((start, tone(fast(lengde, f), (1, 0.7, 0.5, 0.35, 0.2, 0.1)) * sving(lengde, 0.08, 1, 1.6), 0.055))
    return rom(legg((0, slag, 0.9), (0, brak, 0.45), *fan, (0.9, glitter(1.3, 22, (D6, FS6, A6, D7), 0.12, 1.3), 0.08)), 0.7, 0.38, 7000)


# --- Menyen ---

@lyd(1, -24)
def menu_move(v):
    return legg((0, klokke(A5, 0.09, 0.014, angrep=0.001), 0.6), (0, stoy(0.02, 4500, 0.5) * fall(0.02, 0.004, 0.0004), 0.3))


@lyd(1, -19)
def menu_confirm(v):
    return rom(legg((0, klokke(D5, 0.6, 0.12), 0.45), (0.06, klokke(A5, 0.7, 0.16), 0.45), (0, dunk(230, 120, 0.1, 0.025), 0.35)), 0.25, 0.2, 7000)


@lyd(1, -20)
def menu_back(v):
    return rom(legg((0, klokke(A4, 0.4, 0.09), 0.45), (0.055, klokke(D4, 0.5, 0.11), 0.5)), 0.2, 0.18, 5000)


# --- Water, Time, Gravity og Magnetism ---

def drope(f, d=0.12):
    """Vanndråpe: en liten boble der tonen spretter opp."""
    return tone(glid(d, f, f * 2.1)) * fall(d, d * 0.28, 0.002)


def draaper(sekunder, antall, lav=600, hoy=1700, tetthet=1.0):
    return korn(sekunder, antall, lambda: drope(rng.uniform(lav, hoy), rng.uniform(0.05, 0.12)), tetthet)


def metall(f, sekunder, tau):
    """Slag på metall: skjeve deltoner."""
    return klokke(f, sekunder, tau, ((1, 1.0), (1.48, 0.7), (2.13, 0.6), (2.92, 0.5), (4.35, 0.35), (5.8, 0.2)), 0.001)


def baklengs(x):
    return x[::-1]


def tikk(f=2600, d=0.05):
    return klokke(f, d, 0.008, angrep=0.0005) + stoy(d, 4200, 0.6) * fall(d, 0.004, 0.0004)


@lyd(3, -17)
def attack_water(v):
    d = 0.42
    sus = stoy(d, 450 + 1700 * sving(d, 0.38), 0.6) * sving(d, 0.35, 1.5, 2)
    skum = stoy(d, 5600, 0.7) * sving(d, 0.5, 2, 2)
    return rom(legg((0, sus, 1), (0, skum, 0.3), (0.1, draaper(d, 9 + v), 0.35), (0, dunk(210, 95, 0.2, 0.05), 0.35)), 0.14, 0.18, stereo=False)


@lyd(3, -17)
def attack_time(v):
    # Suget kommer før slaget, som et baklengs opptak.
    f = (D5, A4, FS5)[v]
    inn = baklengs(klokke(f, 0.22, 0.07) * 0.5) * np.linspace(0, 1, int(0.22 * SR))
    sus = stoy(0.24, glid(0.24, 600, 3200), 0.6) * sving(0.24, 0.92, 2.5, 1)
    ut = legg((0, tikk(), 0.7), (0, klokke(f, 0.4, 0.09), 0.35), (0, stoy(0.25, glid(0.25, 2800, 700), 0.6) * fall(0.25, 0.05), 0.9), (0.09, tikk(2100), 0.25))
    return rom(legg((0, sus, 0.7), (0.02, inn, 0.35), (0.2, ut, 0.8)), 0.13, 0.16, stereo=False)


@lyd(3, -16)
def attack_gravity(v):
    d = 0.46
    dyp = tone(glid(d, 150 - 12 * v, 52), (1, 0.45, 0.2)) * sving(d, 0.2, 1, 1.8)
    vibb = tone(glid(d, 330, 147), (1, 0.4)) * (0.5 + 0.5 * np.sin(TAU * glid(d, 9, 22) * tid(d))) * sving(d, 0.3, 1, 2)
    sus = stoy(d, 260 + 700 * sving(d, 0.3), 0.7) * sving(d, 0.3, 1.5, 2)
    return rom(varm(legg((0, dyp, 0.9), (0, vibb, 0.4), (0, sus, 1.2), (0, stoy(d, 1700, 0.8) * sving(d, 0.32, 1.8, 2), 0.7)), 1.6), 0.14, 0.16, 4000, stereo=False)


@lyd(3, -17)
def attack_magnetism(v):
    d = 0.4
    surr = varm(tone(glid(d, 110, 220 + 20 * v), (1, 0.7, 0.5, 0.4, 0.3, 0.2)) * sving(d, 0.45, 1.3, 2), 2.0)
    kling = metall((830, 930, 740)[v], 0.35, 0.05)
    sus = stoy(d, 900 + 2600 * sving(d, 0.45), 0.5) * sving(d, 0.45, 2, 2)
    return rom(legg((0, filtrer(surr, "low", 2600), 0.35), (0, sus, 0.9), (0.16, kling, 0.28)), 0.12, 0.15, stereo=False)


@lyd(3, -19)
def hit_water(v):
    plask = stoy(0.12, glid(0.12, 2600 + 300 * v, 900), 0.8) * fall(0.12, 0.022, 0.001)
    return legg((0, plask, 1.2), (0, dunk(260, 110, 0.12, 0.03, 0.02), 0.6), (0.012, drope(700 + 130 * v, 0.1), 0.5))


@lyd(3, -19)
def hit_time(v):
    return legg((0, tikk(2300 + 250 * v), 0.9), (0, dunk(280, 120, 0.11, 0.026, 0.018), 0.7), (0.055, tikk(1900 + 200 * v), 0.35))


@lyd(3, -18)
def hit_gravity(v):
    return varm(legg((0, dunk(190 - 12 * v, 58, 0.2, 0.05, 0.03), 1.0), (0, stoy(0.1, 1100, 0.9) * fall(0.1, 0.022, 0.001), 1.8)), 1.8)


@lyd(3, -19)
def hit_magnetism(v):
    return legg((0, metall((1180, 1370, 1010)[v], 0.16, 0.022), 0.5), (0, dunk(270, 110, 0.12, 0.028, 0.018), 0.7), (0, stoy(0.05, 3000, 0.6) * fall(0.05, 0.008, 0.0005), 0.7))


@lyd(2, -18)
def echo(v):
    """Ekkoet fra Time slår."""
    f = (A4, D5)[v]
    slag = legg((0, klokke(f, 0.35, 0.08), 0.5), (0, dunk(240, 90, 0.16, 0.04), 0.7), (0, tikk(), 0.4))
    return rom(legg((0, baklengs(klokke(f, 0.14, 0.05)), 0.25), (0.13, slag, 1), (0.25, slag, 0.3), (0.37, slag, 0.1)), 0.14, 0.2, 5000, stereo=False)


@lyd(3, -20)
def scrap(v):
    """Skrap som treffer en magnetisert fiende."""
    f = (1500, 1780, 1320)[v]
    return rom(legg((0, metall(f, 0.2, 0.03), 0.6), (0.03, metall(f * 1.31, 0.18, 0.022), 0.35), (0, stoy(0.06, 5000, 0.6) * fall(0.06, 0.008, 0.0004), 0.5)), 0.07, 0.12, 9000, stereo=False)


@lyd(1, -16)
def trail_water(v):
    d = 1.2
    foss = stoy(d, 700 + 900 * sving(d, 0.25), 0.9) * sving(d, 0.2, 1.2, 1.6)
    skum = stoy(d, 5200, 0.8) * sving(d, 0.35, 1.5, 1.6)
    lop = [(0.09 * i, drope(f, 0.16), 0.3) for i, f in enumerate((D5, FS5, A5, D6, FS6))]
    return rom(legg((0, foss, 1), (0, skum, 0.3), (0, draaper(1.1, 30), 0.3), *lop, (0, dunk(150, 60, 0.3, 0.09), 0.5)), 0.28, 0.24)


@lyd(1, -16)
def trail_time(v):
    # Tikkene kommer tettere og tettere, så løper tiden fra dem.
    naar, steg, tikker = 0.0, 0.16, []
    for i in range(11):
        tikker.append((naar, tikk(2600 if i % 2 else 2050), 0.5))
        naar += steg
        steg *= 0.84
    kor = sum(tone(fast(1.2, f), (1, 0.3, 0.12)) for f in (D4, A4, E5)) * sving(1.2, 0.7, 1.6, 1.5)
    inn = baklengs(klokke(D5, 0.8, 0.25)) * 0.5
    return rom(legg(*tikker, (0, kor, 0.07), (0, inn, 0.3), (0, stoy(1.0, glid(1.0, 500, 3500), 0.6) * sving(1.0, 0.75, 1.8, 1.5), 0.45)), 0.35, 0.28)


@lyd(1, -15)
def trail_gravity(v):
    d = 1.2
    dyp = tone(glid(d, 55, 98), (1, 0.6, 0.35, 0.2)) * sving(d, 0.25, 1, 1.6) * (0.7 + 0.3 * np.sin(TAU * 7 * tid(d)))
    grus = stoy(d, 320, 0.8) * sving(d, 0.2, 1, 1.7)
    ring = tone(glid(d, D4, D3), (1, 0.4, 0.2)) * sving(d, 0.2, 1, 2) * (0.5 + 0.5 * np.sin(TAU * 13 * tid(d)))
    return rom(varm(legg((0, dyp, 0.8), (0, grus, 1.1), (0, ring, 0.3)), 1.5), 0.3, 0.24, 3500)


@lyd(1, -16)
def trail_magnetism(v):
    d = 1.1
    surr = filtrer(varm(tone(glid(d, 73.42, 146.83), (1, 0.8, 0.6, 0.5, 0.4, 0.3, 0.2)) * sving(d, 0.3, 1, 1.6), 2.5), "low", 2200)
    biter = korn(d, 14, lambda: metall(rng.uniform(900, 2300), 0.18, 0.03), 0.9)
    sus = stoy(d, 1400 + 1800 * sving(d, 0.4), 0.5) * sving(d, 0.4, 1.5, 1.8)
    return rom(legg((0, surr, 0.4), (0, biter, 0.3), (0, sus, 0.7), (0, dunk(170, 60, 0.25, 0.07), 0.5)), 0.24, 0.22)


@lyd(1, -13)
def burst_water(v):
    opp = stoy(0.14, glid(0.14, 400, 2600), 0.7) * sving(0.14, 0.9, 2, 1)
    slag = dunk(170, 42, 0.9, 0.2, 0.05)
    plask = stoy(1.3, glid(1.3, 3200, 420, 0.25), 1.0) * fall(1.3, 0.24, 0.004)
    regn = draaper(1.3, 55, 700, 2300, 1.3)
    return rom(varm(legg((0, opp, 0.5), (0.1, slag, 0.9), (0.1, plask, 0.95), (0.22, regn, 0.3), (0.12, klokke(D5, 0.9, 0.2), 0.12)), 1.2), 0.45, 0.32, 6500)


@lyd(1, -13)
def burst_time(v):
    # Alt suges inn, stopper et øyeblikk, og slipper.
    inn = legg((0, stoy(0.42, glid(0.42, 300, 5000), 0.7) * sving(0.42, 0.97, 2.5, 1), 0.8), (0, baklengs(sum(klokke(f, 0.42, 0.16) for f in (D5, A5, E5))), 0.12))
    slag = legg((0, dunk(200, 40, 1.0, 0.24, 0.05), 1.0), (0, stoy(0.7, glid(0.7, 3500, 300), 0.9) * fall(0.7, 0.12), 0.6), *[(0, klokke(f, 1.7, 0.45), 0.22) for f in (D4, A4, E5, A5)])
    ekko = [(0.5 + 0.27 * i, klokke(E5, 0.5, 0.12), 0.16 * 0.6 ** i) for i in range(4)]
    return rom(legg((0, inn, 0.8), (0.47, slag, 1), *ekko), 0.6, 0.36, 6000)


@lyd(1, -13)
def burst_gravity(v):
    inn = tone(glid(0.35, 45, 160), (1, 0.5, 0.3)) * sving(0.35, 0.95, 1.6, 1)
    slag = dunk(150, 28, 1.6, 0.42, 0.09)
    masse = stoy(1.4, glid(1.4, 900, 110, 0.2), 0.9) * fall(1.4, 0.3, 0.003)
    ring = tone(glid(1.2, D3, D2), (1, 0.6, 0.4, 0.25)) * fall(1.2, 0.3)
    return rom(varm(legg((0, inn, 0.5), (0.34, slag, 1.0), (0.34, masse, 0.8), (0.34, ring, 0.35)), 1.7), 0.5, 0.32, 3000)


@lyd(1, -13)
def burst_magnetism(v):
    inn = korn(0.35, 12, lambda: metall(rng.uniform(1200, 2600), 0.12, 0.02), 0.6)
    slag = legg((0, metall(D3, 1.4, 0.4), 0.7), (0, metall(A3 * 1.02, 1.1, 0.25), 0.4), (0, dunk(190, 44, 0.8, 0.2, 0.05), 1.0), (0, varm(stoy(0.5, glid(0.5, 3500, 500), 0.9) * fall(0.5, 0.09), 2.0), 0.55))
    return rom(varm(legg((0, inn, 0.35), (0.3, slag, 0.8), (0.4, korn(0.9, 16, lambda: metall(rng.uniform(900, 2200), 0.16, 0.03), 1.4), 0.2)), 1.3), 0.4, 0.28, 6000)


# --- Brann i hagen og i gresset ---

@lyd(2, -16)
def wildfire(v):
    """Hagen tar fyr."""
    d = 0.8
    luft = stoy(d, glid(d, 260, 1300, 0.12), 0.9) * sving(d, 0.14, 1.4, 1.8)
    return rom(legg((0, luft, 1), (0, dunk(150 + 12 * v, 55, 0.35, 0.09), 0.6), (0.05, knitring(0.75, 60), 0.22), (0.02, klokke((D5, A4)[v], 0.5, 0.12), 0.10)), 0.18, 0.18, stereo=False)


@lyd(3, -25)
def meadow_fire(v):
    """Et teppe av knitring. Spilles om igjen, overlappende, så lenge noe brenner."""
    d = 2.2
    teppe = np.minimum(np.minimum(tid(d) / 0.5, 1), (d - tid(d)) / 0.8)
    lav = stoy(d, 260 + 40 * v, 0.7) * (0.8 + 0.2 * np.sin(TAU * (1.7 + 0.3 * v) * tid(d)))
    sus = stoy(d, 1100, 0.8)
    return legg((0, lav * teppe, 0.8), (0, sus * teppe, 0.35), (0, knitring(d, 85, 1.0) * teppe, 0.5))


# --- Fusion, Summon og Shop ---

@lyd(1, -15)
def fusion_offer(v):
    """Kortet som smelter sammen powerup og våpen er blant valgene."""
    to = legg((0, tone(glid(0.6, D4, A4), (1, 0.4, 0.2)) * sving(0.6, 0.85, 1.5, 1), 0.10), (0, tone(glid(0.6, D6, A4), (1, 0.3)) * sving(0.6, 0.85, 1.5, 1), 0.06), (0, stoy(0.6, glid(0.6, 600, 5000), 0.6) * sving(0.6, 0.95, 2, 1), 0.35))
    akk = [(0.58, klokke(f, 2.0, 0.55), 0.24) for f in (D5, A5, D6, E6, FS6)]
    return rom(legg((0, to, 1), *akk, (0.58, dunk(140, 60, 0.5, 0.13), 0.5), (0.6, glitter(1.1, 18, (A5, D6, E6, A6), 0.12, 1.3), 0.09)), 0.6, 0.38, 8000)


@lyd(1, -13)
def fusion_pick(v):
    inn = legg((0, stoy(0.5, glid(0.5, 400, 6000), 0.7) * sving(0.5, 0.97, 2.2, 1), 0.6), *[(0.09 * i, klokke(f, 0.4, 0.1), 0.2) for i, f in enumerate((D5, FS5, A5, D6, FS6))])
    slag = legg((0, dunk(190, 38, 1.2, 0.3, 0.06), 1.0), (0, stoy(0.8, glid(0.8, 4500, 400), 0.9) * fall(0.8, 0.13), 0.5))
    fan = []
    for f in (D4, A4, D5, FS5, A5, D6):
        fan += [(0.5, klokke(f, 2.6, 0.7), 0.17), (0.5, tone(fast(1.7, f), (1, 0.7, 0.5, 0.3, 0.2)) * sving(1.7, 0.06, 1, 1.7), 0.045)]
    return rom(legg((0, inn, 0.8), (0.5, slag, 0.9), *fan, (0.55, glitter(1.6, 28, (D6, FS6, A6, D7), 0.13, 1.4), 0.09)), 0.75, 0.38, 8000)


@lyd(1, -15)
def summon_pull(v):
    """Stjernen faller. Slutter åpent, for svaret kommer i summon_four eller summon_five."""
    d = 1.7
    fall_ = stoy(d, glid(d, 5500, 700), 0.45) * sving(d, 0.9, 1.8, 1)
    lop = [(0.11 * i, klokke(f, 0.9, 0.18), 0.12 + 0.015 * i) for i, f in enumerate((A4, B4, D5, E5, FS5, A5, B5, D6, E6, FS6, A6))]
    kor = sum(tone(fast(d, f * s), (1, 0.35, 0.15)) for f in (D4, G4, A4, E5) for s in (0.997, 1.003)) * sving(d, 0.92, 1.8, 1)
    return rom(legg((0, fall_, 0.6), *lop, (0, kor, 0.05)), 0.6, 0.38, 8000)


@lyd(1, -15)
def summon_four(v):
    toner = [(0.05 * i, klokke(f, 1.6, 0.4), 0.28) for i, f in enumerate((D5, A5, D6))]
    return rom(legg((0, dunk(170, 70, 0.4, 0.1), 0.6), (0, stoy(0.4, glid(0.4, 5000, 1200), 0.7) * fall(0.4, 0.07), 0.4), *toner, (0.1, glitter(0.8, 10, (A5, D6, FS6), 0.1, 1.3), 0.08)), 0.5, 0.34, 8000)


@lyd(1, -13)
def summon_five(v):
    slag = legg((0, dunk(180, 34, 1.4, 0.36, 0.07), 1.0), (0, stoy(1.2, glid(1.2, 6000, 500), 0.9) * fall(1.2, 0.2), 0.5))
    ut = [(0, slag, 0.9)]
    for start, toner, tau in ((0, (D4, A4, D5, FS5), 0.4), (0.42, (G4, B4, D5, G4 * 2), 0.35), (0.84, (D4, A4, D5, FS5, A5, D6, FS6), 1.0)):
        for f in toner:
            lengde = 2.2 if start > 0.8 else 0.45
            ut += [(start, klokke(f, tau * 3, tau), 0.18), (start, tone(fast(lengde, f), (1, 0.8, 0.6, 0.4, 0.25, 0.15)) * sving(lengde, 0.06, 1, 1.5), 0.045)]
    return rom(legg(*ut, (0.84, dunk(150, 36, 1.0, 0.28), 0.6), (0.9, glitter(2.2, 42, (D6, E6, FS6, A6, D7), 0.15, 1.4), 0.09)), 0.9, 0.4, 8500)


@lyd(1, -17)
def shop_buy(v):
    mynt = [(t, metall(f, 0.5, 0.07), a) for t, f, a in ((0, 2350, 0.3), (0.07, 2960, 0.28), (0.13, 2637, 0.2))]
    return rom(legg(*mynt, (0.12, klokke(A5, 0.9, 0.2), 0.3), (0.2, klokke(D6, 1.0, 0.24), 0.34), (0, dunk(230, 110, 0.12, 0.03), 0.4)), 0.3, 0.24, 9000)


# --- Ronja, Fire ---

@lyd(3, -16)
def flare_kick(v):
    d = 0.36
    spark = stoy(d, 700 + 2600 * sving(d, 0.25), 0.6) * sving(d, 0.22, 1.5, 2.6)
    return rom(legg((0, spark, 1), (0.05, dunk(250 - 15 * v, 75, 0.25, 0.06, 0.03), 0.8), (0.06, stoy(0.28, glid(0.28, 1500, 350), 0.9) * fall(0.28, 0.06, 0.003), 0.8), (0.08, knitring(0.28, 22), 0.16)), 0.11, 0.14, stereo=False)


@lyd(1, -14)
def wildfire_dash(v):
    d = 0.9
    fart = stoy(d, 500 + 3800 * sving(d, 0.3), 0.55) * sving(d, 0.28, 1.6, 2)
    ild = stoy(d, 230, 0.8) * sving(d, 0.35, 1, 1.5)
    motor = tone(glid(d, 90, 170, 0.25), (1, 0.6, 0.4, 0.3)) * sving(d, 0.3, 1, 2)
    return rom(varm(legg((0, fart, 1), (0, ild, 1), (0, motor, 0.3), (0.1, knitring(1.0, 80), 0.18)), 1.3), 0.25, 0.2)


@lyd(1, -13)
def flashpoint(v):
    gnist = legg((0, knitring(0.25, 25, 0.6), 0.3), (0, stoy(0.25, glid(0.25, 900, 6000), 0.5) * sving(0.25, 0.96, 2, 1), 0.6))
    smell = [(0.24 + t, legg((0, dunk(f, 40, 0.7, 0.15, 0.04), 1.0), (0, varm(stoy(0.6, glid(0.6, 2200, 220, 0.1), 1.0) * fall(0.6, 0.1, 0.001), 2.2), 0.6)), a) for t, f, a in ((0, 210, 0.9), (0.10, 240, 0.6), (0.19, 190, 0.65), (0.31, 220, 0.45))]
    return rom(varm(legg((0, gnist, 1), *smell, (0.35, knitring(1.1, 70), 0.16)), 1.4), 0.4, 0.28, 4500)


# --- Maya, Bloom ---

@lyd(3, -18)
def petal_ring(v):
    d = 0.55
    blad = stoy(d, 3600 + 1200 * np.sin(TAU * 4 * tid(d)), 0.5) * sving(d, 0.35, 1.5, 1.8)
    snurr = stoy(d, 1200, 0.6) * sving(d, 0.35, 1.5, 2) * (0.6 + 0.4 * np.sin(TAU * 9 * tid(d)))
    f = ((D5, A5), (E5, B5), (FS5, D6))[v]
    return rom(legg((0, blad, 0.6), (0, snurr, 0.8), (0.03, klokke(f[0], 0.5, 0.11), 0.14), (0.1, klokke(f[1], 0.5, 0.1), 0.12)), 0.18, 0.2, stereo=False)


@lyd(1, -16)
def safe_garden(v):
    lop = [(0.1 * i, klokke(f, 1.6, 0.35, angrep=0.006), 0.22) for i, f in enumerate((D4, FS4, A4, D5, FS5, A5))]
    kor = sum(tone(fast(2.0, f * s), (1, 0.3, 0.1)) for f in (D4, A4, FS5) for s in (0.997, 1.003)) * sving(2.0, 0.4, 1.3, 1.5)
    jord = stoy(1.2, 280, 0.6) * sving(1.2, 0.25, 1.2, 2)
    spirer = [(0.08 + 0.11 * i, dunk(f, f * 1.9, 0.16, 0.05, 0.02), 0.2) for i, f in enumerate((220, 262, 294, 330, 370, 440))]
    return rom(legg(*lop, *spirer, (0, kor, 0.06), (0, jord, 0.5), (0.2, stoy(1.4, 4800, 0.6) * sving(1.4, 0.3, 1, 1.6), 0.16)), 0.55, 0.35, 7000)


@lyd(1, -13)
def golden_hour(v):
    d = 2.2
    storm = stoy(d, 700 + 2200 * sving(d, 0.4), 0.8) * sving(d, 0.35, 1.4, 1.5)
    blad = stoy(d, 5200, 0.6) * sving(d, 0.4, 1.4, 1.5) * (0.6 + 0.4 * np.sin(TAU * 12 * tid(d)))
    akk = [(0.35 + 0.03 * i, klokke(f, 2.6, 0.7), 0.22) for i, f in enumerate((D4, A4, D5, FS5, A5, E6))]
    kor = sum(tone(fast(d, f * s), (1, 0.6, 0.35, 0.2)) for f in (D3, A3, FS4, D5) for s in (0.996, 1.004)) * sving(d, 0.35, 1.3, 1.6)
    return rom(legg((0, storm, 0.8), (0, blad, 0.3), *akk, (0, kor, 0.05), (0.35, dunk(150, 45, 0.9, 0.24), 0.9), (0.4, glitter(1.8, 34, (D6, FS6, A6, B5), 0.14, 1.2), 0.09)), 0.7, 0.36, 7500)


# --- Cinderella, Water ---

@lyd(3, -20)
def drizzle(v):
    d = 0.9
    regn = stoy(d, 5200, 0.8) * sving(d, 0.35, 1.2, 1.4)
    return rom(legg((0, regn, 0.45), (0, draaper(d, 16 + 2 * v, 900, 2600), 0.55), (0.05, stoy(d - 0.05, 1500, 0.7) * sving(d - 0.05, 0.3, 1.2, 1.6), 0.4)), 0.2, 0.22, 8000, stereo=False)


@lyd(1, -15)
def stillwater(v):
    d = 1.8
    dyp = tone(glid(d, 98, 73.42), (1, 0.4, 0.2)) * sving(d, 0.3, 1.2, 1.6)
    flate = stoy(d, glid(d, 1800, 350), 0.8) * sving(d, 0.18, 1.2, 2)
    ringer = [(0.16 * i, drope(f, 0.24), 0.3) for i, f in enumerate((A4, D5, FS4, A4, D4))]
    klar = [(0.3, klokke(f, 2.2, 0.6, angrep=0.01), 0.18) for f in (D4, A4, E5)]
    return rom(legg((0, dyp, 0.5), (0, flate, 0.8), *ringer, *klar), 0.75, 0.42, 5000)


@lyd(1, -13)
def first_frost(v):
    def skar():
        return klokke(rng.uniform(2200, 6500), 0.25, rng.uniform(0.02, 0.06), ((1, 1.0), (1.73, 0.6), (2.41, 0.4)), 0.0006)
    frys = legg((0, stoy(0.55, glid(0.55, 1500, 8000), 0.5) * sving(0.55, 0.9, 1.6, 1), 0.5), (0, korn(0.5, 30, skar, 0.7), 0.25), (0, baklengs(klokke(A5, 0.5, 0.18)), 0.15))
    knus = legg((0, dunk(200, 48, 0.7, 0.16, 0.04), 0.9), (0, stoy(0.5, glid(0.5, 7000, 2200), 0.8) * fall(0.5, 0.08, 0.0008), 0.8), (0, korn(1.1, 70, skar, 1.8), 0.45), *[(0, klokke(f, 1.4, 0.3), 0.14) for f in (D5, A5, E6)])
    return rom(legg((0, frys, 0.8), (0.6, knus, 1)), 0.5, 0.32, 9500)


# --- Mia, Time ---

@lyd(3, -17)
def nightfall(v):
    d = 0.6
    flor = stoy(d, 500 + 900 * sving(d, 0.35), 0.6) * sving(d, 0.3, 1.5, 2)
    f = ((D4, A4), (B3, FS4), (E4, B4))[v]
    moerk = sum(tone(fast(d, x), (1, 0.4, 0.2)) for x in f) * sving(d, 0.25, 1.2, 2.2)
    return rom(legg((0, flor, 1), (0, moerk, 0.07), (0.02, klokke(f[1] * 2, 0.6, 0.13), 0.12), (0, dunk(190, 70, 0.22, 0.06), 0.45), (0.06, tikk(1800), 0.2)), 0.25, 0.26, 4500, stereo=False)


@lyd(1, -15)
def borrowed_time(v):
    # Alt senkes, og en klokke begynner å gå.
    ned = tone(glid(1.1, D5, D4), (1, 0.4, 0.2)) * sving(1.1, 0.15, 1, 1.8)
    sug = stoy(1.0, glid(1.0, 4500, 300), 0.6) * sving(1.0, 0.2, 1, 1.6)
    klokka = [(0.45 + 0.27 * i, tikk(2300 if i % 2 else 1800, 0.08), 0.5) for i in range(5)]
    return rom(legg((0, ned, 0.14), (0, sug, 0.7), *klokka, (0, klokke(D4, 2.0, 0.5), 0.3), (0, dunk(140, 50, 0.6, 0.16), 0.7)), 0.5, 0.34, 5000)


@lyd(1, -12)
def midnight(v):
    deler = ((0.5, 0.7), (1, 1.0), (1.5, 0.4), (2.0, 0.6), (2.52, 0.3), (3.01, 0.25), (4.1, 0.15))
    inn = legg((0, baklengs(klokke(D4, 0.5, 0.2, deler)), 0.35), (0, stoy(0.5, glid(0.5, 300, 4500), 0.7) * sving(0.5, 0.97, 2.3, 1), 0.6))
    slag = legg((0, klokke(D3, 3.0, 0.9, deler, 0.003), 0.55), (0, klokke(D4, 2.6, 0.7, deler, 0.003), 0.35), (0, dunk(190, 32, 1.5, 0.38, 0.07), 1.0), (0, varm(stoy(1.0, glid(1.0, 3000, 200, 0.15), 1.0) * fall(1.0, 0.16, 0.001), 2.0), 0.5))
    return rom(varm(legg((0, inn, 0.8), (0.5, slag, 1), (0.8, klokke(A4, 1.6, 0.4), 0.10)), 1.2), 0.85, 0.4, 5000)


# --- Frida, Ink ---

@lyd(3, -17)
def long_stroke(v):
    # En bred pensel som drar over tykt papir.
    d = 0.5
    strok = stoy(d, 1500 + 900 * sving(d, 0.4) - 120 * v, 0.7) * sving(d, 0.3, 1.2, 1.8) * (0.75 + 0.25 * filtrer(rng.standard_normal(int(d * SR)), "low", 60) * 8).clip(0.3, 1.3)
    vaat = stoy(d, 480 + 500 * sving(d, 0.35), 0.6) * sving(d, 0.35, 1.5, 2)
    return rom(legg((0, strok, 0.8), (0, vaat, 0.9), (0.03, streng((D4, A3, FS4)[v], 0.5, 0.985), 0.35), (0.3, drope(520 + 60 * v), 0.3)), 0.14, 0.18, stereo=False)


@lyd(3, -19)
def hit_ink(v):
    klask = stoy(0.12, glid(0.12, 1700 - 150 * v, 500), 0.8) * fall(0.12, 0.024, 0.001)
    return legg((0, klask, 1.5), (0, dunk(230 - 12 * v, 95, 0.13, 0.03, 0.02), 0.7), (0.02, drope(420 + 70 * v, 0.09), 0.35))


@lyd(1, -15)
def second_draft(v):
    # Alt strekes over og skrives om igjen: en rask strek, og så samme tre toner to ganger.
    riss = stoy(0.35, glid(0.35, 900, 5200), 0.6) * sving(0.35, 0.6, 1.4, 2)
    toner = [(0.22 + 0.11 * i + 0.42 * om, streng(f, 1.3, 0.994), (0.6, 0.45)[om]) for om in (0, 1) for i, f in enumerate((D4, A4, FS5))]
    return rom(legg((0, riss, 0.8), *toner, (0.2, dunk(190, 70, 0.4, 0.1), 0.6), (0.62, stoy(0.3, 2400, 0.6) * sving(0.3, 0.3), 0.4)), 0.45, 0.32, 6000)


@lyd(1, -13)
def final_page(v):
    # Siden blas om, og punktumet settes.
    blad = stoy(0.55, 1800 + 3200 * sving(0.55, 0.6), 0.8) * sving(0.55, 0.7, 1.6, 2)
    slag = legg((0, dunk(180, 38, 1.2, 0.3, 0.06), 1.0), (0, varm(stoy(0.9, glid(0.9, 2600, 260, 0.12), 1.0) * fall(0.9, 0.15, 0.001), 1.8), 0.6))
    akk = [(0.55, streng(f, 2.4, 0.997), 0.4) for f in (D3, A3, D4, FS4, A4, E5)]
    return rom(varm(legg((0, blad, 0.7), (0.55, slag, 0.9), *akk, (0.65, draaper(1.0, 22, 380, 900), 0.2)), 1.2), 0.6, 0.35, 5500)


def ferdig(x, styrke):
    """Riktig styrke, uten klikk i endene og uten stillhet på slutten."""
    x = np.atleast_2d(x)
    x = filtrer(x, "high", 30)
    vindu = int(0.05 * SR)
    effekt = np.mean(x ** 2, axis=0)
    snitt = np.convolve(effekt, np.ones(vindu) / vindu, "full")
    x = x * (10 ** (styrke / 20) / np.sqrt(np.max(snitt)))
    # Myk topp, så korte slag ikke klipper.
    grense = 0.92
    over = np.abs(x) > 0.6
    x[over] = np.sign(x[over]) * (0.6 + (grense - 0.6) * np.tanh((np.abs(x[over]) - 0.6) / (grense - 0.6)))
    hoerbar = np.nonzero(np.max(np.abs(x), axis=0) > 10 ** (-62 / 20))[0]
    x = x[:, :hoerbar[-1] + 1]
    ut = min(int(0.03 * SR), x.shape[1] // 4)
    x[:, -ut:] *= np.linspace(1, 0, ut) ** 2
    x[:, :24] *= np.linspace(0, 1, 24)
    return x


def lag(navn):
    global rng
    funksjon, nummer, styrke = LYDER[navn]
    rng = np.random.default_rng(zlib.crc32(navn.encode()))
    return ferdig(funksjon(nummer), styrke)


def skriv(fil, x):
    with wave.open(fil, "wb") as f:
        f.setnchannels(x.shape[0])
        f.setsampwidth(2)
        f.setframerate(SR)
        f.writeframes((x.T * 32767).round().astype("<i2").tobytes())


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    os.makedirs(sys.argv[1], exist_ok=True)
    for navn in LYDER:
        x = lag(navn)
        skriv(os.path.join(sys.argv[1], navn + ".wav"), x)
        print("%-16s %5.2f s  %d kanal  topp %.2f" % (navn, x.shape[1] / SR, x.shape[0], np.max(np.abs(x))))
