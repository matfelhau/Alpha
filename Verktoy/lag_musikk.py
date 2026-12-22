"""Lager musikken i spillet: notene og miksen er skrevet her. Trenger numpy, scipy, fluidsynth og lydbiblioteket MuseScore General.

    apt install fluidsynth musescore-general-soundfont-lossless
    python Verktoy/lag_musikk.py <mappe>                # de fire som er i spillet, vanligvis til Import/musikk
    python Verktoy/lag_musikk.py <mappe> dream_run ...  # bare disse prøvene
Importeres deretter med Verktoy/importer_musikk.py.

Lydbiblioteket har instrumentene (piano, strykere, trommer) og er fritt å bruke, også i spill som selges: MIT, se docs/MUSIKK.md.
Synther og ekstra trommer kommer fra lag_lyder.py.

Alt går i 110 slag i minuttet, som FBeatClock, og i D-dur eller h-moll, så lydeffektene passer til.
Sporene går i ring uten hopp. run og run_high har samme akkorder og lengde, så spillet kan bytte mellom dem midt i en takt.
"""
import os
import struct
import subprocess
import sys
import tempfile
import wave
import zlib
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from scipy.signal import fftconvolve

from lag_lyder import SR, fall, filtrer, glid, skriv, stoy, tid, tone

BPM = 110
SLAG = 60 / BPM
TAKT = 4
SF2 = "/usr/share/sounds/sf2/MuseScore_General_Full.sf2"

# --- Noter ---

HALV = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6, "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}
DUR = [2, 4, 6, 7, 9, 11, 1]


def n(navn):
    """D5 -> 74."""
    return HALV[navn[:-1]] + 12 * (int(navn[-1]) + 1)


def linje(tekst):
    """«D5:1.5 E5:.5 -:1» -> [(slag, lengde, note)]."""
    ut, t = [], 0.0
    for bit in tekst.replace("|", " ").split():
        navn, lengde = bit.split(":")
        if navn != "-":
            ut.append((t, float(lengde), n(navn)))
        t += float(lengde)
    return ut


def trinn(note, antall):
    """Flytter en note opp eller ned i D-dur."""
    skala = sorted(DUR)
    i = min(range(7), key=lambda k: abs(skala[k] - note % 12))
    j = i + antall
    return note - note % 12 + skala[j % 7] + 12 * (j // 7)


# Temaet. Det samme i menyen, runden og hos bossen, så spillet har sin egen melodi.
TEMA_A = linje("D5:1.5 E5:.5 F#5:1 A5:1 | E5:3 D5:.5 E5:.5 | F#5:1.5 E5:.5 C#5:1 A4:1 | D5:3 A4:.5 B4:.5 |"
               "D5:1.5 E5:.5 F#5:1 B5:1 | A5:2 G5:.5 F#5:.5 E5:1 | F#5:1.5 E5:.5 D5:1 E5:1 | D5:4")
TEMA_B = linje("G5:1 F#5:.5 E5:1.5 B4:1 | A4:1 C#5:1 E5:1 C#5:1 | D5:1.5 B4:.5 D5:1 G5:1 | F#5:1 E5:3 |"
               "G5:1 F#5:.5 E5:1.5 B5:1 | A5:1.5 G5:.5 F#5:1 E5:1 | F#5:1 D5:1 B4:1 D5:1 | E5:4")
TEMA_C = linje("F#5:4 | E5:4 | D5:3 E5:1 | F#5:4 | G5:3 F#5:1 | A5:4 | B5:2 A5:2 | A5:2 E5:2")
TEMA_BOSS = linje("B4:1.5 C#5:.5 D5:1 F#5:1 | E5:3 D5:.5 C#5:.5 | D5:1.5 C#5:.5 A4:1 F#4:1 | B4:3 F#4:.5 G4:.5 |"
                  "B4:1.5 C#5:.5 D5:1 G5:1 | F#5:2 E5:.5 D5:.5 C#5:1 | D5:1.5 C#5:.5 B4:1 C#5:1 | A#4:4")
TEMA_BOSS2 = linje("F#5:1 D5:.5 B4:1.5 F#5:1 | G5:1 F#5:.5 D5:1.5 B4:1 | E5:1 G5:.5 B5:1.5 G5:1 | F#5:2 A#4:1 C#5:1 |"
                   "D5:1 F#5:.5 B5:1.5 A5:1 | G5:1 F#5:.5 G5:1.5 D5:1 | E5:1.5 F#5:.5 G5:1 E5:1 | F#5:4")

AKKORD = {"G": (7, (0, 4, 7)), "A": (9, (0, 4, 7)), "D": (2, (0, 4, 7)), "F#m": (6, (0, 3, 7)), "Bm": (11, (0, 3, 7)), "Em": (4, (0, 3, 7)),
          "F#": (6, (0, 4, 7)), "Asus": (9, (0, 5, 7)), "Gmaj7": (7, (0, 4, 7, 11)), "Em7": (4, (0, 3, 7, 10)), "Bm7": (11, (0, 3, 7, 10)),
          "Dadd9": (2, (0, 4, 7, 14)), "F#m7": (6, (0, 3, 7, 10)), "D/F#": (2, (0, 4, 7))}
BASS = {"D/F#": 6}
GANG_A = "G A F#m Bm G A Bm D".split()
GANG_B = "Em F#m G A Em A G A".split()
GANG_C = "Bm A G D Em D/F# G A".split()
GANG_X = "Bm A D G Em F#m G F#".split()
GANG_Y = "Bm G Em F# Bm G Em F#".split()


def toner(akkord):
    rot, deler = AKKORD[akkord]
    return [(rot + d) % 12 for d in deler]


def stemmer(gang, midt, antall=3):
    """Akkordene lagt så hver stemme flytter seg minst mulig, rundt noten midt."""
    ut, forrige = [], None
    for akkord in gang:
        pc = toner(akkord)[:antall]
        valg = []
        for snu in range(len(pc)):
            rekke = pc[snu:] + pc[:snu]
            for bunn in range(midt - 14, midt + 8):
                if bunn % 12 != rekke[0]:
                    continue
                v = [bunn]
                for p in rekke[1:]:
                    v.append(v[-1] + ((p - v[-1]) % 12 or 12))
                valg.append(v)
        mal = forrige or [midt - 4, midt, midt + 4, midt + 8][:len(pc)]
        best = min(valg, key=lambda v: sum(abs(a - b) for a, b in zip(v, mal)) + 0.4 * abs(np.mean(v) - midt))
        ut.append(best)
        forrige = best
    return ut


def bassnote(akkord, rundt):
    pc = BASS.get(akkord, AKKORD[akkord][0])
    return min((o * 12 + pc for o in range(9)), key=lambda x: abs(x - rundt))


class Spor:
    """Ett instrument. program er GM-nummeret fra 0, eller en funksjon som lager lyden selv."""

    def __init__(self, program, styrke, pan=0.0, rom=0.2, trommer=False, lys=None, dyp=None, pump=0.0):
        self.program, self.styrke, self.pan, self.rom, self.trommer = program, styrke, pan, rom, trommer
        self.lys, self.dyp, self.pump = lys, dyp, pump
        self.noter = []

    def spill(self, start, lengde, note, trykk):
        self.noter.append((start, lengde, int(note), float(np.clip(trykk, 1, 127))))


class Stykke:
    def __init__(self, navn, takter, lydstyrke):
        self.navn, self.takter, self.lydstyrke = navn, takter, lydstyrke
        self.spor = {}
        self.rng = np.random.default_rng(zlib.crc32(navn.encode()))

    def ny(self, navn, *a, **k):
        self.spor[navn] = Spor(*a, **k)
        return self.spor[navn]

    # Mønstrene under fyller én blokk på åtte takter, fra takt nummer t0.

    def melodi(self, spor, t0, tema, trykk=90, oktav=0, flytt=0, legato=1.02, bare=None):
        for s, l, note in tema:
            if bare and not bare[0] * TAKT <= s < bare[1] * TAKT:
                continue
            note = trinn(note, flytt) if flytt else note
            # Tyngst på eneren, og lange toner får mer kropp.
            vekt = 6 * (s % 4 == 0) + 3 * (s % 2 == 0) + 2 * min(l, 3)
            self.spor[spor].spill(t0 * TAKT + s, l * legato, note + 12 * oktav, trykk + vekt - 6)

    def flate(self, spor, t0, gang, midt, trykk=60, antall=3, slag=4):
        for i, v in enumerate(stemmer(gang, midt, antall)):
            for d in np.arange(0, 4, slag):
                for note in v:
                    self.spor[spor].spill((t0 + i) * TAKT + d, slag * 1.03, note, trykk)

    def brutt(self, spor, t0, gang, midt, monster, steg=0.5, trykk=60, antall=3, lengde=1.0, aksent=()):
        """monster er plassen i akkorden per steg. 3 og over er samme akkord en oktav opp, None er pause."""
        for i, v in enumerate(stemmer(gang, midt, antall)):
            for k in range(int(round(4 / steg))):
                p = monster[k % len(monster)]
                if p is None:
                    continue
                note = v[p % len(v)] + 12 * (p // len(v))
                self.spor[spor].spill((t0 + i) * TAKT + k * steg, steg * lengde, note, trykk + (14 if k in aksent else 5 * (k * steg % 1 == 0)))

    def bass(self, spor, t0, gang, rundt, monster, trykk=85):
        """monster: (slag, lengde, halvtoner over grunntonen)."""
        for i, akkord in enumerate(gang):
            rot = bassnote(akkord, rundt)
            for s, l, h in monster:
                self.spor[spor].spill((t0 + i) * TAKT + s, l, rot + h, trykk + 6 * (s == 0))

    def slag(self, spor, t0, takter, monster, trykk=90):
        """monster: note -> tekst med 16 tegn per takt. X hardt, x vanlig, . svakt, - pause."""
        styrke = {"X": 1.12, "x": 0.9, ".": 0.55}
        for note, tekst in monster.items():
            for b in range(takter):
                rad = tekst[(b * 16) % len(tekst):][:16]
                for k, tegn in enumerate(rad):
                    if tegn in styrke:
                        self.spor[spor].spill((t0 + b) * TAKT + k / 4, 0.24, note, trykk * styrke[tegn])


# --- Egne synther ---

def bolge(note, sekunder, lysstyrke, stemning=0.0, fase=0.0):
    """Sagtann bygd av overtoner under 15 kHz, så den ikke skurrer."""
    f = 440 * 2 ** ((note + stemning - 69) / 12)
    antall = max(1, min(int(15000 / f), 40))
    t = np.arange(4096) / 4096
    tabell = sum(np.sin(2 * np.pi * k * t) / k * np.exp(-(k * f / lysstyrke) ** 1.2) for k in range(1, antall + 1))
    p = (fase + f * tid(sekunder)) % 1 * 4096
    i = p.astype(int)
    d = p - i
    return tabell[i] * (1 - d) + tabell[(i + 1) % 4096] * d


def kurve(sekunder, slipp, angrep, holdt=1.0, demping=0.3):
    t = tid(sekunder)
    x = np.minimum(t / angrep, 1) * (holdt + (1 - holdt) * np.exp(-t / demping))
    return x * np.clip((sekunder - t) / slipp, 0, 1)


def supersag(rng, lengde, note, trykk, lys=4200, angrep=0.01, slipp=0.18, holdt=0.8, demping=0.25):
    d = lengde + slipp
    kanaler = []
    for side in (-1, 1):
        x = sum(bolge(note, d, lys, side * s + 0.02 * k, rng.uniform()) for k, s in enumerate((0.0, 0.09, -0.13, 0.18)))
        kanaler.append(x * 0.25)
    return np.array(kanaler) * kurve(d, slipp, angrep, holdt, demping) * trykk / 127


def flatesynth(rng, lengde, note, trykk):
    return supersag(rng, lengde, note, trykk, 1500, 0.25, 0.6, 1.0)


def plukk(rng, lengde, note, trykk):
    return supersag(rng, min(lengde, 0.5), note, trykk, 5200, 0.003, 0.12, 0.0, 0.13)


def ledesynth(rng, lengde, note, trykk):
    d = lengde + 0.12
    t = tid(d)
    vibrato = 0.18 * np.clip((t - 0.25) / 0.3, 0, 1) * np.sin(2 * np.pi * 5.4 * t)
    f = 440 * 2 ** ((note - 69 + vibrato) / 12)
    x = tone(f, [1 / k * np.exp(-k / 9) for k in range(1, 14)]) + 0.5 * tone(f * 1.004, [1 / k * np.exp(-k / 7) for k in range(1, 12)])
    x = x * kurve(d, 0.1, 0.012, 0.8, 0.3) * trykk / 127 * 0.45
    return np.array([x, x])


def dypbass(rng, lengde, note, trykk):
    d = lengde + 0.04
    x = bolge(note, d, 900) * 0.5 + np.sin(2 * np.pi * 440 * 2 ** ((note - 69) / 12) * tid(d)) * 0.8
    x = np.tanh(x * 1.6) * 0.6 * kurve(d, 0.05, 0.004, 0.7, 0.18) * trykk / 127
    return np.array([x, x])


def synthtrommer(rng, lengde, note, trykk):
    if note == 36:
        x = tone(glid(0.34, 170, 48, 0.028)) * fall(0.34, 0.13, 0.001) + 0.25 * filtrer(rng.standard_normal(int(0.34 * SR)) * fall(0.34, 0.004, 0.0005), "high", 2500)
    elif note == 38:
        stoey = filtrer(rng.standard_normal(int(0.3 * SR)), "band", (900, 9000)) * fall(0.3, 0.07, 0.001)
        x = 0.7 * stoey + 0.5 * tone(glid(0.3, 260, 185, 0.02)) * fall(0.3, 0.05, 0.001)
    elif note == 39:
        x = sum(np.roll(filtrer(rng.standard_normal(int(0.3 * SR)), "band", (900, 5000)) * fall(0.3, 0.03 + 0.05 * (k == 2), 0.001), int(k * 0.011 * SR)) for k in range(3)) * 0.45
    elif note == 99:
        # Sus opp mot neste del.
        x = stoy(lengde, glid(lengde, 500, 7000), 0.8) * np.linspace(0, 1, int(lengde * SR)) ** 2.2
    else:
        apen = note == 46
        x = filtrer(rng.standard_normal(int(0.3 * SR)), "high", 7500, 4) * fall(0.3, 0.11 if apen else 0.028, 0.0008) * 0.6
    x = x * trykk / 127
    return np.array([x, x])


# --- Lyd av notene ---

def midifil(spor, takter, fil):
    """Standard MIDI-fil med ett spor. 480 trinn per slag."""
    kanal = 9 if spor.trommer else 0
    hendelser = []
    for s, l, note, trykk in spor.noter:
        a = max(0, round(s * 480))
        b = max(a + 20, round((s + l) * 480))
        hendelser += [(a, 1, bytes([0x90 | kanal, note, int(trykk)])), (b, 0, bytes([0x80 | kanal, note, 0]))]
    hendelser.sort(key=lambda h: (h[0], h[1]))

    def tall(v):
        ut = [v & 127]
        while v > 127:
            v >>= 7
            ut.insert(0, v & 127 | 128)
        return bytes(ut)
    data = b"\x00\xff\x51\x03" + struct.pack(">I", round(60e6 / BPM))[1:] + b"\x00" + bytes([0xC0 | kanal, spor.program])
    naa = 0
    for t, _, melding in hendelser:
        data += tall(t - naa) + melding
        naa = t
    data += tall(max(0, (takter * TAKT + 8) * 480 - naa)) + b"\xff\x2f\x00"
    with open(fil, "wb") as f:
        f.write(b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(data)) + data)


def ring(x, lengde):
    """Halen etter siste takt legges i starten, så sporet går i ring uten hopp."""
    ut = x[:, :lengde].copy()
    if ut.shape[1] < lengde:
        ut = np.pad(ut, ((0, 0), (0, lengde - ut.shape[1])))
    hale = x[:, lengde:2 * lengde]
    ut[:, :hale.shape[1]] += hale
    return ut


def lag_spor(jobb):
    navn, spor, takter, lengde, sf2 = jobb
    rng = np.random.default_rng(zlib.crc32(navn.encode()))
    if not spor.noter:
        return np.zeros((2, lengde))
    if callable(spor.program):
        x = np.zeros((2, lengde + 8 * SR))
        lager = {}
        for s, l, note, trykk in spor.noter:
            # Samme tone med samme lengde lages en gang, i tre utgaver, og får styrken etterpå.
            nokkel = (note, round(l, 3), int(rng.integers(3)))
            if nokkel not in lager:
                lager[nokkel] = spor.program(rng, l * SLAG, note, 127)
            bit = lager[nokkel]
            i = int(round(s * SLAG * SR))
            bit = bit[:, :x.shape[1] - i]
            x[:, i:i + bit.shape[1]] += bit * (trykk / 127) ** 1.5
    else:
        with tempfile.TemporaryDirectory() as mappe:
            midi, fil = os.path.join(mappe, "a.mid"), os.path.join(mappe, "a.wav")
            midifil(spor, takter, midi)
            subprocess.run(["fluidsynth", "-ni", "-q", "-R", "0", "-C", "0", "-g", "0.6", "-r", str(SR), "-o", "synth.dynamic-sample-loading=1",
                            "-o", "synth.polyphony=512", "-F", fil, sf2, midi], check=True, capture_output=True)
            with wave.open(fil, "rb") as f:
                x = np.frombuffer(f.readframes(f.getnframes()), "<i2").reshape(-1, 2).T / 32768.0
    if spor.dyp:
        x = filtrer(x, "high", spor.dyp)
    if spor.lys:
        x = filtrer(x, "low", spor.lys)
    x = ring(x, lengde)
    # Hvert spor får samme styrke der det spiller, så tallet i Spor er balansen.
    effekt = np.sqrt(np.maximum(uniform_filter1d(np.mean(x ** 2, axis=0), int(0.4 * SR), mode="wrap"), 0))
    x = x / (np.percentile(effekt[effekt > effekt.max() * 0.1], 75) + 1e-9) * 10 ** (spor.styrke / 20)
    v, h = np.cos((spor.pan + 1) * np.pi / 4) * 2 ** 0.5, np.sin((spor.pan + 1) * np.pi / 4) * 2 ** 0.5
    return np.array([x[0] * v, x[1] * h])


def etterklang(x, rng, tau=0.75, lys=5500):
    m = int(tau * 5 * SR)
    ut = []
    for k in range(2):
        ir = rng.standard_normal(m) * np.exp(-np.arange(m) / SR / tau) * np.minimum(np.arange(m) / (0.02 * SR), 1)
        ir = filtrer(filtrer(ir, "low", lys, 1), "high", 220)
        ut.append(fftconvolve(x[k], np.concatenate([np.zeros(int(0.018 * SR)), ir / np.sqrt(np.sum(ir ** 2))])))
    return ring(np.array(ut), x.shape[1])


def lydstyrke(x):
    """Omtrent LUFS: hodets følsomhet som et høypass og et løft i toppen, uten de stille delene."""
    y = filtrer(x, "high", 60)
    y = y + 0.58 * filtrer(y, "high", 1700, 1)
    blokk = int(0.4 * SR)
    m = y.shape[1] // blokk
    p = np.sum(np.mean(y[:, :m * blokk].reshape(2, m, blokk) ** 2, axis=2), axis=0)
    p = p[p > 1e-7]
    return -0.7 + 10 * np.log10(np.mean(p[p > np.mean(p) * 0.1]))


def miks(stykke, kart=map, sf2=SF2):
    lengde = int(round(stykke.takter * TAKT * SLAG * SR))
    rng = np.random.default_rng(zlib.crc32(stykke.navn.encode()) + 1)
    # Litt menneskelig: ingen treffer helt likt hver gang.
    for navn, spor in stykke.spor.items():
        r = np.random.default_rng(zlib.crc32((stykke.navn + navn).encode()))
        los = 0.0 if spor.trommer or callable(spor.program) else 0.012
        spor.noter = [(max(0.0, s + r.normal(0, los)), l, note, np.clip(t + r.normal(0, 3), 1, 127)) for s, l, note, t in spor.noter]
    lyder = list(kart(lag_spor, [(stykke.navn + navn, spor, stykke.takter, lengde, sf2) for navn, spor in stykke.spor.items()]))
    pump = np.ones(lengde)
    if "synthtrommer" in stykke.spor:
        for s, _, note, _ in stykke.spor["synthtrommer"].noter:
            if note == 36:
                i = int(s * SLAG * SR)
                t = np.arange(min(int(0.5 * SR), lengde - i)) / SR
                pump[i:i + len(t)] = np.minimum(pump[i:i + len(t)], 1 - np.exp(-t / 0.11))
    tor, vaat = np.zeros((2, lengde)), np.zeros((2, lengde))
    for spor, x in zip(stykke.spor.values(), lyder):
        x = x * (1 - spor.pump * (1 - pump))
        tor += x
        vaat += x * spor.rom
    x = filtrer(np.concatenate([tor[:, -SR:], tor + etterklang(vaat, rng)], axis=1), "high", 32)[:, SR:]
    # Rolig kompressor over alt, og så en myk grense.
    niva = np.sqrt(np.maximum(uniform_filter1d(np.mean(x ** 2, axis=0), int(0.18 * SR), mode="wrap"), 0))
    mal = np.percentile(niva, 60)
    x = x * np.maximum(niva / mal, 1.0) ** -0.4
    for _ in range(3):
        x = x * 10 ** ((stykke.lydstyrke - lydstyrke(x)) / 20)
        topp = maximum_filter1d(np.max(np.abs(x), axis=0), int(0.004 * SR), mode="wrap")
        x = x * uniform_filter1d(np.minimum(1, 0.84 / np.maximum(topp, 1e-6)), int(0.004 * SR), mode="wrap")
    return np.clip(x, -0.95, 0.95)


# --- Retning 1: Dream. Piano, harpe, fløyte og strykere ---

HARPE = [0, 1, 2, 3, 4, 3, 2, 1]


def dream_menu():
    s = Stykke("dream_menu", 32, -20)
    s.ny("piano", 0, -19, -0.1, 0.35, lys=7000)
    s.ny("harpe", 46, -25, 0.35, 0.45)
    s.ny("floyte", 73, -21, 0.1, 0.5)
    s.ny("strykere", 49, -25, 0, 0.5)
    s.ny("cello", 42, -25, -0.3, 0.4)
    s.ny("spilledaase", 10, -29, 0.4, 0.6)
    for b, (gang, tema) in enumerate(((GANG_A, TEMA_A), (GANG_B, TEMA_B), (GANG_C, TEMA_C), (GANG_A, TEMA_A))):
        t = b * 8
        s.brutt("piano" if b != 2 else "harpe", t, gang, 57, [0, 2, 3, 4, 5, 4, 3, 2], 0.5, 48, lengde=2.5)
        s.bass("piano", t, gang, 40, [(0, 4, 0), (2, 2, 7)], 46)
        if b:
            s.flate("strykere", t, gang, 60, 50)
            s.bass("cello", t, gang, 43, [(0, 4.05, 0)], 58)
        if b == 0:
            s.melodi("piano", t, tema, 72, legato=1.4)
        elif b == 1:
            s.melodi("floyte", t, tema, 74)
            s.brutt("harpe", t, gang, 69, HARPE, 0.5, 44, lengde=2)
        elif b == 2:
            s.melodi("cello", t, tema, 72, oktav=-1)
            s.brutt("spilledaase", t, gang, 81, [0, None, 2, None, 1, None, 2, None], 0.5, 52)
        else:
            s.melodi("floyte", t, tema, 80)
            s.melodi("piano", t, tema, 58, oktav=1, legato=1.2)
            s.brutt("harpe", t, gang, 69, HARPE, 0.5, 48, lengde=2)
    return s


LETT = {82: "x.X.x.X.x.X.x.X.", 54: "----x-------x---"}


def dream_run(hoy=False):
    s = Stykke("dream_run_high" if hoy else "dream_run", 48, -18.5 if not hoy else -17)
    s.ny("piano", 0, -21, -0.15, 0.25)
    s.ny("harpe", 46, -25, 0.4, 0.35)
    s.ny("kalimba", 108, -25, -0.4, 0.3)
    s.ny("pizzicato", 45, -22, 0.25, 0.3)
    s.ny("floyte", 73, -19.5, 0.1, 0.4)
    s.ny("fiolin", 40, -20.5, -0.1, 0.4)
    s.ny("strykere", 49, -24, 0, 0.45)
    s.ny("bass", 32, -20, 0, 0.05)
    s.ny("trommer", 48, -23, 0, 0.25, trommer=True)
    s.ny("rytme", 0, -27 if not hoy else -24, 0, 0.12, trommer=True)
    if hoy:
        s.ny("taiko", 116, -20, 0, 0.3)
        s.ny("spiccato", 48, -21, -0.25, 0.25, dyp=150)
        s.ny("horn", 60, -20.5, 0.2, 0.4)
        s.ny("klokkespill", 9, -29, 0.35, 0.5)
        s.ny("synthtrommer", synthtrommer, -20, 0, 0.05)
    deler = ((GANG_A, None), (GANG_A, TEMA_A), (GANG_B, TEMA_B), (GANG_A, TEMA_A), (GANG_C, TEMA_C), (GANG_B, TEMA_B))
    for b, (gang, tema) in enumerate(deler):
        t = b * 8
        stille = b == 4
        s.brutt("kalimba", t, gang, 72, [0, 2, 1, 3, 2, 4, 3, 2], 0.5, 56, aksent=(0, 3, 6))
        s.brutt("pizzicato", t, gang, 55, [0, None, 2, 1, None, 2, 0, None], 0.5, 66, lengde=0.7)
        s.bass("bass", t, gang, 38, [(0, 1.4, 0), (1.5, 0.9, 0), (2.5, 0.5, 7), (3, 0.9, 12 if not stille else 7)], 78)
        s.brutt("piano", t, gang, 60, [None, 3, None, 4, None, 3, 5, None], 0.5, 50, lengde=1.6)
        s.slag("rytme", t, 8, LETT, 62)
        if b != 0:
            s.flate("strykere", t, gang, 62, 58)
        if not stille:
            s.slag("trommer", t, 8, {36: "X-----x---x-----", 38: "----.-------x---"}, 74)
        if b == 0:
            s.melodi("piano", t, TEMA_A, 60, oktav=1, legato=1.5, bare=(6, 8))
        elif b in (1, 5):
            s.melodi("floyte", t, tema, 88)
        elif b == 2:
            s.melodi("fiolin", t, tema, 84)
        elif b == 3:
            s.melodi("floyte", t, tema, 90)
            s.melodi("fiolin", t, tema, 74, flytt=-2)
        elif stille:
            s.melodi("fiolin", t, tema, 80)
            s.brutt("harpe", t, gang, 67, [0, 1, 2, 3, 4, 5, 4, 3], 0.5, 54, lengde=2)
        if b == 5:
            s.brutt("harpe", t, gang, 67, HARPE, 0.5, 54, lengde=2)
        if hoy:
            s.brutt("spiccato", t, gang, 57, [0, 0, 2, 0, 1, 0, 2, 0] if not stille else [0, None, 2, None], 0.5 if stille else 0.25, 70, lengde=0.8, aksent=(0, 6, 12))
            for bar in range(8):
                for slag_, note, trykk in ((0, 38, 104), (1.5, 38, 78), (2, 45, 88), (3, 38, 84), (3.5, 45, 80)):
                    s.spor["taiko"].spill((t + bar) * TAKT + slag_, 0.5, note, trykk)
            if not stille:
                s.slag("synthtrommer", t, 8, {36: "X-----x-X-----x-", 38: "----x-------x---"}, 92)
            if tema:
                s.melodi("horn", t, tema, 86, oktav=-1)
            if b in (3, 5):
                s.melodi("klokkespill", t, tema, 66, oktav=1)
            s.slag("rytme", t, 1, {49: "x---------------"}, 70)
    return s


def dream_boss():
    s = Stykke("dream_boss", 32, -17)
    s.ny("lav", 48, -19, 0, 0.25)
    s.ny("spiccato", 48, -21, 0.25, 0.25, dyp=180)
    s.ny("kor", 52, -21.5, 0, 0.5)
    s.ny("horn", 60, -18.5, -0.2, 0.35)
    s.ny("fiolin", 48, -19, 0.1, 0.4)
    s.ny("piano", 0, -23, -0.2, 0.25)
    s.ny("klokker", 14, -26, 0.3, 0.5)
    s.ny("pauker", 47, -20, 0, 0.3)
    s.ny("taiko", 116, -18.5, 0, 0.25)
    s.ny("trommer", 48, -23, 0, 0.3, trommer=True)
    s.ny("bass", 43, -21, 0, 0.1)
    for b, (gang, tema) in enumerate(((GANG_Y, None), (GANG_X, TEMA_BOSS), (GANG_Y, TEMA_BOSS2), (GANG_X, TEMA_BOSS))):
        t = b * 8
        for i, akkord in enumerate(gang):
            rot = bassnote(akkord, 47)
            for k in range(16):
                aks = k in (0, 3, 6, 8, 11, 14)
                s.spor["lav"].spill((t + i) * TAKT + k / 4, 0.2, rot + (12 if k in (6, 14) else 0), 96 if aks else 62)
            for slag_, h, trykk in ((0, 0, 100), (0.75, 0, 80), (1.5, 0, 90), (2, 0, 96), (2.75, 0, 80), (3.5, 0, 92)):
                s.spor["taiko"].spill((t + i) * TAKT + slag_, 0.4, 36 if h == 0 else 43, trykk)
            s.spor["pauker"].spill((t + i) * TAKT, 1.5, bassnote(akkord, 43), 92)
            if i % 2 == 0:
                s.spor["klokker"].spill((t + i) * TAKT, 4, bassnote(akkord, 62), 80)
        s.bass("bass", t, gang, 35, [(0, 3.9, 0)], 84)
        s.flate("kor", t, gang, 62, 72 + 6 * (b > 1))
        s.brutt("piano", t, gang, 62, [0, 2, 3, 5, 4, 3, 2, 1], 0.25, 62, lengde=1.2, aksent=(0, 6, 12))
        s.slag("trommer", t, 8, {49: "X" + "-" * 63, 38: "----x-------x-.." * 3 + "----x---x.x.xxXX"}, 80)
        if tema:
            s.melodi("horn", t, tema, 100, oktav=0 if b != 2 else -1)
            s.melodi("fiolin", t, tema, 88 if b != 3 else 98, oktav=1 if b != 2 else 0)
        if b in (0, 2, 3):
            s.brutt("spiccato", t, gang, 69, [2, 1, 0, 1], 0.25, 72, lengde=0.8, aksent=(0, 6, 12))
    return s


# --- Retning 2: Drive. Trommer, bass, gitar og synth ---

ROCK = {36: "X-----x-X-x-----", 38: "----X-------X---", 42: "x-.-x-.-x-.-x-.-"}
ROCKFYLL = {36: "X-----x-X-x-----" * 7 + "X-------X-------", 38: "----X-------X---" * 7 + "----X--x--xxXXXX", 42: "x-.-x-.-x-.-x-.-" * 7 + "x-.-x-.---------",
            50: "-" * 112 + "--------xx------", 47: "-" * 112 + "----------xx----"}
ATTER = [(k / 2, 0.45, 0) for k in range(8)]
HOPP = [(0, 0.7, 0), (0.75, 0.6, 0), (1.5, 0.45, 12), (2, 0.45, 0), (2.5, 0.45, 0), (3, 0.45, 7), (3.5, 0.45, 12)]


def drive_menu():
    s = Stykke("drive_menu", 32, -19)
    s.ny("epiano", 4, -20, -0.15, 0.3)
    s.ny("bass", 33, -20, 0, 0.03)
    s.ny("trommer", 0, -21, 0, 0.12, trommer=True)
    s.ny("plukk", plukk, -24, 0.3, 0.35, pump=0.4)
    s.ny("flate", flatesynth, -26, 0, 0.4, pump=0.5)
    s.ny("gitar", 27, -23, 0.35, 0.3)
    s.ny("lede", 11, -21.5, 0.1, 0.35)
    s.ny("synthtrommer", synthtrommer, -20, 0, 0.05)
    for b, (gang, tema) in enumerate(((GANG_A, TEMA_A), (GANG_B, TEMA_B), (GANG_C, TEMA_C), (GANG_A, TEMA_A))):
        t = b * 8
        syv = [{"G": "Gmaj7", "Em": "Em7", "Bm": "Bm7", "D": "Dadd9", "F#m": "F#m7"}.get(a, a) for a in gang]
        for i, v in enumerate(stemmer(syv, 62, 4)):
            for slag_, l, trykk in ((0, 1.4, 74), (1.5, 0.4, 60), (2.5, 1.3, 68)):
                for note in v:
                    s.spor["epiano"].spill((t + i) * TAKT + slag_, l, note, trykk)
        s.bass("bass", t, gang, 38, [(0, 1.3, 0), (1.5, 0.4, 0), (2.5, 0.9, 7), (3.5, 0.4, 12)], 82)
        s.flate("flate", t, gang, 60, 70)
        if b != 2:
            s.slag("synthtrommer", t, 8, {36: "X-----x---x-----"}, 96)
            s.slag("trommer", t, 8, {38: "----x-------x---", 42: "x.x.x.x.x.x.x.xx"}, 66)
        else:
            s.slag("trommer", t, 8, {37: "----x-------x---", 42: "x---x---x---x---"}, 58)
        s.brutt("plukk", t, gang, 74, [0, None, 2, 1, None, 0, 2, None, 1, None, 2, 0, None, 1, None, 2], 0.25, 66)
        s.melodi("lede" if b in (0, 2) else "gitar", t, tema, 84)
        if b == 3:
            s.melodi("lede", t, tema, 78, oktav=1)
    return s


def drive_run(hoy=False):
    s = Stykke("drive_run_high" if hoy else "drive_run", 48, -18 if not hoy else -16.5)
    s.ny("trommer", 0 if not hoy else 16, -16.5, 0, 0.12, trommer=True)
    s.ny("synthtrommer", synthtrommer, -17.5, 0, 0.04)
    s.ny("bass", 34, -20, 0, 0.02)
    s.ny("dypbass", dypbass, -20.5, 0, 0, pump=0.6)
    s.ny("plukk", plukk, -23.5, 0.35, 0.3, pump=0.5)
    s.ny("akkorder", supersag, -23.5 if not hoy else -21.5, 0, 0.25, pump=0.7)
    s.ny("piano", 0, -22, -0.3, 0.2, dyp=200)
    s.ny("fiolin", 40, -19.5, 0.1, 0.35)
    s.ny("lede", ledesynth, -20.5, -0.05, 0.3)
    s.ny("strykere", 48, -24.5, 0, 0.35)
    if hoy:
        s.ny("gitar_v", 30, -22, -0.75, 0.08, lys=6500)
        s.ny("gitar_h", 29, -22, 0.75, 0.08, lys=6500)
        s.ny("messing", 61, -22.5, 0.15, 0.3)
        s.ny("lop", 48, -22.5, 0.3, 0.3, dyp=250)
    deler = ((GANG_A, None), (GANG_A, TEMA_A), (GANG_B, TEMA_B), (GANG_A, TEMA_A), (GANG_C, TEMA_C), (GANG_B, TEMA_B))
    for b, (gang, tema) in enumerate(deler):
        t = b * 8
        pust = b == 4
        if pust:
            s.slag("trommer", t, 8, {42: "x-.-x-.-x-.-x-.-", 37: "----x-------x---"}, 72)
            s.slag("synthtrommer", t, 8, {36: "X-------x-------" if not hoy else "X---X---X---X---"}, 92)
            s.spor["synthtrommer"].spill((t + 6) * TAKT, 8, 99, 70)
        else:
            s.slag("trommer", t, 8, ROCKFYLL, 90)
            s.slag("synthtrommer", t, 8, {36: "X---X---X---X---", 39: "----x-------x---"} if hoy or b > 1 else {36: "X-----x-X-x-----"}, 98)
        s.slag("trommer", t, 1, {49: "X---------------"}, 88)
        s.bass("bass", t, gang, 35, ATTER if hoy or b in (2, 5) else HOPP, 88)
        s.bass("dypbass", t, gang, 35, HOPP if not hoy else ATTER, 84)
        s.brutt("plukk", t, gang, 74, [0, 2, 1, 3, 2, 1, 3, 2, 0, 2, 1, 3, 4, 3, 2, 1], 0.25, 66 if tema else 80, aksent=(0, 3, 6, 10, 13))
        for i, v in enumerate(stemmer(gang, 64)):
            for slag_, l in ((0, 0.6), (0.75, 0.6), (1.5, 0.9), (2.5, 0.4), (3, 0.8)) if not pust else ((0, 3.9),):
                for note in v:
                    s.spor["akkorder"].spill((t + i) * TAKT + slag_, l, note, 80)
                    if b in (2, 5):
                        s.spor["piano"].spill((t + i) * TAKT + slag_, l, note + 12, 76)
        if b:
            s.flate("strykere", t, gang, 67, 70)
        if b == 0:
            s.brutt("piano", t, gang, 72, [0, None, None, 1, None, None, 2, None], 0.5, 76, lengde=2)
            s.melodi("lede", t, TEMA_A, 74, oktav=0, bare=(6, 8))
        elif b in (1, 4):
            s.melodi("fiolin", t, tema, 94)
        elif b == 2:
            s.melodi("lede", t, tema, 92)
        else:
            s.melodi("fiolin", t, tema, 98)
            s.melodi("lede", t, tema, 88, oktav=0, flytt=0 if b == 5 else -2)
        if hoy:
            for i, akkord in enumerate(gang):
                rot = bassnote(akkord, 42)
                monster = [(0, 3.9)] if pust else [(k / 2, 0.42 if k not in (3, 7) else 0.5) for k in range(8)]
                for side in ("gitar_v", "gitar_h"):
                    for slag_, l in monster:
                        for h in (0, 7, 12):
                            s.spor[side].spill((t + i) * TAKT + slag_, l, rot + h, 98 if slag_ % 1.5 == 0 else 84)
            if tema:
                s.melodi("messing", t, tema, 90, oktav=-1)
            if not pust:
                s.brutt("lop", t, gang, 76, [0, 1, 2, 3, 2, 1, 0, 1], 0.25, 78, lengde=0.8, aksent=(0, 6, 12))
    return s


def drive_boss():
    s = Stykke("drive_boss", 32, -16.5)
    s.ny("trommer", 16, -16, 0, 0.12, trommer=True)
    s.ny("synthtrommer", synthtrommer, -17, 0, 0.03)
    s.ny("bass", 34, -19.5, 0, 0.02)
    s.ny("dypbass", dypbass, -20, 0, 0, pump=0.6)
    s.ny("gitar_v", 30, -20, -0.75, 0.08, lys=6500)
    s.ny("gitar_h", 29, -20, 0.75, 0.08, lys=6500)
    s.ny("kor", 52, -23, 0, 0.45)
    s.ny("lede", ledesynth, -20, 0, 0.3)
    s.ny("fiolin", 48, -19.5, 0.1, 0.35)
    s.ny("messing", 61, -20.5, -0.15, 0.3)
    s.ny("plukk", plukk, -24, 0.3, 0.25, pump=0.4)
    riff = [(0, 0), (0.5, 0), (0.75, 0), (1.5, 3), (2, 0), (2.5, 0), (2.75, 0), (3.25, 5), (3.5, 3)]
    for b, (gang, tema) in enumerate(((GANG_Y, None), (GANG_X, TEMA_BOSS), (GANG_Y, TEMA_BOSS2), (GANG_X, TEMA_BOSS))):
        t = b * 8
        s.slag("trommer", t, 8, {36: ("X-xxX-x-X-xxX-x-" if b in (0, 3) else "X--xX---X--xX-x-") * 7 + "X-x-X-x-XXXXXXXX", 38: "----X-------X---" * 7 + "----X---x.x.xxXX",
                                 51 if b == 2 else 42: "x---x---x---x---", 49: "X" + "-" * 63}, 94)
        s.slag("synthtrommer", t, 8, {36: "X---X---X---X---", 39: "----x-------x---"}, 96)
        for i, akkord in enumerate(gang):
            rot = bassnote(akkord, 40)
            moll = AKKORD[akkord][1][1] == 3
            for slag_, h in riff:
                # Riffet går i moll på Bm og Em, og blir på grunntonen ellers, så det aldri skurrer mot akkorden.
                opp = h if moll and akkord != "F#m" else (7 if h else 0)
                for side in ("gitar_v", "gitar_h"):
                    for lag in (0, 7) if h == 0 else (0, 12):
                        s.spor[side].spill((t + i) * TAKT + slag_, 0.42, rot + opp + lag, 104 if slag_ in (0, 1.5, 2) else 86)
        s.bass("bass", t, gang, 35, [(k / 4, 0.22, 0) for k in range(16) if k % 4 != 1], 88)
        s.bass("dypbass", t, gang, 35, ATTER, 84)
        s.flate("kor", t, gang, 64, 86)
        s.brutt("plukk", t, gang, 76, [0, 1, 2, 1], 0.25, 74, aksent=(0, 3, 6, 10, 12))
        if b == 0:
            for i, v in enumerate(stemmer(gang, 60)):
                for slag_, l in ((0, 0.4), (1.5, 0.4), (3, 0.9)):
                    for note in v:
                        s.spor["messing"].spill((t + i) * TAKT + slag_, l, note, 102)
        else:
            s.melodi("messing", t, tema, 100, oktav=-1 if b == 2 else 0)
            s.melodi("fiolin", t, tema, 94, oktav=0 if b == 2 else 1)
            s.melodi("lede", t, tema, 92, oktav=0)
    return s


# Mathias valgte Dream i menyene og Drive i runden (2026-12-22). De andre er prøver, og brukes ikke i spillet.
I_SPILLET = {"music_menu": "dream_menu", "music_run": "drive_run", "music_run_high": "drive_run_high", "music_boss": "drive_boss"}
STYKKER = {"dream_menu": dream_menu, "dream_run": dream_run, "dream_run_high": lambda: dream_run(True), "dream_boss": dream_boss,
           "drive_menu": drive_menu, "drive_run": drive_run, "drive_run_high": lambda: drive_run(True), "drive_boss": drive_boss}

if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    os.makedirs(sys.argv[1], exist_ok=True)
    with ProcessPoolExecutor() as basseng:
        for navn in sys.argv[2:] or I_SPILLET:
            x = miks(STYKKER[I_SPILLET.get(navn, navn)](), basseng.map)
            skriv(os.path.join(sys.argv[1], navn + ".wav"), x)
            print("%-15s %6.1f s  styrke %5.1f  topp %.2f" % (navn, x.shape[1] / SR, lydstyrke(x), np.max(np.abs(x))), flush=True)
