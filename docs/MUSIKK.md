# Musikken

Melodien, akkordene og miksen er skrevet i `Verktoy/lag_musikk.py`. Mathias valgte Dream i menyene og Drive i runden og hos bossen (22. desember 2026).

| Fil | Når |
|---|---|
| `music_menu` | Tittel, menyer og resultatet |
| `music_run` | Runden |
| `music_run_high` | Mange fiender. Samme sang som `music_run`, takt for takt, så spillet bytter midt i |
| `music_boss` | Bossen er varslet eller lever |

- 110 slag i minuttet, som `FBeatClock`. Lyric spiller på slaget. Etter en pause dras klokken i spillet inn på musikken igjen, i løpet av noen sekunder.
- D-dur, og h-moll hos bossen. Nye lydeffekter med tone bør ligge i D-dur.
- Når musikken bytter, og hvor mye den dempes, står i `Source/Hordespill/Lyd/MusikkRegler.h`.

## Rettigheter

Synther og noen av trommene er laget i kode. Resten av instrumentene kommer fra lydbiblioteket MuseScore General, som er fritt å bruke, også i spill som selges. Selve biblioteket ligger ikke i repoet. Ta med dette i rulleteksten når spillet gis ut:

> MuseScore General SoundFont, MIT License. Copyright (c) 2018-2021 S. Christian Collins. Based on Fluid (R3) GM, Copyright (c) 2000-2002, 2008 Frank Wen, and Fluid (R3) Mono, Copyright (c) 2014-2017 Michael Cowgill. Temple Blocks, Copyright (c) 2002 Ethan Winer. Drumline Cymbals, Copyright (c) 2016 Michael Schorsch.

Hele lisensteksten følger med pakken `musescore-general-soundfont` i Debian og Ubuntu.
