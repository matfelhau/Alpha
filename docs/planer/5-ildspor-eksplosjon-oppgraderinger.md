# Steg 3 – velg hvor kampen skal foregå

## Avgrensning

[Spilldesignet](../../SPILLDESIGN.md) legger ildkuler, ildspor, eksplosjon, erfaring og valg mellom tre oppgraderinger i første versjon. [#5](https://github.com/matfelhau/Alpha/issues/5) gjelder en plan. [#18](https://github.com/matfelhau/Alpha/pull/18) håndterer krystallene. Automatisk grunnangrep og to aktive evner er en foreslått styringsform som vi kan prøve med arenaens nåværende ildkuler. Alle tall, taster, navn og regler nedenfor er forslag til utprøving. Ingen nye fiendetyper, klasser eller permanente opplåsinger inngår.

**Spørsmål for første spilltest** — Lønner det seg av og til å snu og løpe tilbake mot horden? Sammenlign med å holde én retning rundt ytterveggen.

## To grep spilleren styrer

| Evne | Første forsøk | Hva spilleren må vurdere |
| --- | --- | --- |
| Ildspor (Q) | Legg en 150 cm bred stripe fra føttene i 2 sekunder. Hver del brenner i 4 sekunder. Ny bruk etter 7 sekunder fra aktivering. | Trekk horden gjennom en sving, eller legg en trygg vei tilbake til krystallene. |
| Eksplosjon (E) | Én puls med radius 420 cm rundt spilleren, 12 skade og dytt utover med startfart 650 cm/s. Ny bruk etter 9 sekunder. | Bruk pulsen tidlig for å åpne en vei, eller vent til flere har gått gjennom ildsporet. |

Sporet gir 4 skade ved første kontakt og deretter hver 0,5 sekund mens fienden står i ilden. Maks én skadehendelse per fiende per intervall, også i kryss og ved rask gjeninntreden. Bruk avstand til linjestykket pluss fiendens radius. Når spilleren står stille, brenner én flekk. Sporskade gir verken dytt eller bedøvelse.

Merk fienden som antent i 2 sekunder fra siste sporskade. Vis en liten glød med tydelig form. Eksplosjonen bruker opp merket og gir 8 ekstra skade. Med arenaens 20 liv tåler en frisk fiende pulsen, mens en svidd fiende dør. Vis rekkevidden kort når E er klar og merk de antente målene innenfor sirkelen. Et tidlig dytt kan redde spilleren, men også skyve fiender av sporet.

## Fra krystall til valg

1. La alle skadekilder gå gjennom samme dødsbehandling. Bare overgangen fra levende til død gir én krystall. Behold oppsamling, sammenslåing, nivåkurve og rest-EXP fra #18. Ikke gi EXP direkte ved drap.
2. Ta vare på hele returverdien fra `FExpProgress::Add` i `APickupManager`. Legg så mange valg i kø. Fra nivå 1 med 0 EXP gir 18 EXP to valg og 2 EXP mot nivå 4 med dagens grenser 5 og 11.
3. Etter gjeldende simuleringstrinn, frys rundeklokke, spawning, fiender, prosjektiler, plukking, ild og nedkjøling. Ved samtidig død vinner sluttbildet. Åpne tre ulike kort med kort engelsk effekttekst. La spilleren velge med 1–3 eller klikk, eventuelt styrekors og bekreft.
4. Krev et nytt trykk per valg. Bruk oppgraderingen én gang og trekk neste tilbud før kampen fortsetter. Ved fokusbytte eller pause behold kort og kø. Gjenoppta bare når alle pauseårsaker er borte. Tøm alt ved omstart.
5. Trekk uten tilbakelegging innen hvert tilbud med egen tilfeldig strøm per runde. Første tilbud har ett kort per angrep. Senere tilbys om mulig både en videreføring og et annet angrep. Hvert kort kan velges én gang. Når færre enn tre gjenstår, fyll tomme plasser med ulike engangseffekter nedenfor. Dermed kan også lange runder fortsette.

## Ni kort å prøve

| Kort | Endring | Valget i kamp |
| --- | --- | --- |
| Fork | Ildkulen deler seg ved første treff i to fragmenter på skrå som hver gir 6 skade. De deler seg ikke videre. | Treff forkanten av en bred flokk. |
| Needle | Kula går gjennom første fiende og stopper ved neste. | Led fiender inn på rekke. |
| Beacon | Prioriter nærmeste antente mål i rekkevidde når et slikt finnes. | Styr siktingen med egen løperute, men pass på umerkede fiender tett på. |
| Return | Første gang du krysser ditt eget spor etter å ha forlatt det, får du et skjold mot ett treff i 2 sekunder. Én gang per bruk. | Vend tilbake gjennom en farlig åpning. |
| Ember Gate | Ved slutten av sporet dannes en tverrvegg på 350 cm som brenner etter samme regler. | Vend i riktig øyeblikk for å sperre en flanke. |
| Cinder | Første fiende som dør på hvert spor etterlater en brennende flekk i 2 sekunder. Flekken kan ikke starte nye flekker. | Velg hvor første drap skal skje. |
| Implode | Trekk fiendene innover i 0,4 sekunder før pulsen. Erstatter dyttet. | Samle flokken i ilden, med større risiko tett på. |
| Aftershock | En ny puls etter 0,8 sekunder ved det opprinnelige punktet gir 6 skade uten dytt. | Lokk neste rekke inn i sonen etter at du har flyttet deg. |
| Rescue | Eksplosjonen trekker løse krystaller i radius mot spilleren. | Bruk redningen til å hente EXP eller spar den til du er omringet. |

Ved kombinasjonen Needle og Fork fortsetter hovedkula, men bare første treff deler den. Fragmenter kan ikke treffe samme fiende som utløste dem. Aftershock gjentar verken opptrekk, Rescue eller antenningsbonus. Engangskort ved tom kortstokk er umiddelbar tiltrekning av alle krystaller, en gratis ekstra E-ladning og et engangsskjold mot neste treff. Ekstraladninger og skjold brukes ett om gangen.

## Slik sammenligner vi runder

- **Spor og retur** med Return, Ember Gate og Rescue. Skjær på tvers av arenaen, snu over sporet, ta skjoldet og spreng deg gjennom flokken for å plukke opp EXP.
- **Bakhold** med Needle, Implode og Aftershock. Trekk fiender på rekke, stopp ved en sving, samle dem i flammene og gå videre før neste puls.

Prøv begge mot samme bølgefrø i tre minutter. Kjør også én runde langs veggen uten å snu. Noter overlevelsestid, skade tatt, nivå, antall vendinger og hvor ofte E ble brukt uten antente mål. Hvis veggrunden både er tryggest og gir minst like mye EXP, prøv først å korte ned brennetiden og test igjen. Endre én ting om gangen.

## Tester og kostnad

- Test stillstand, brå sving, kryss, nøyaktig treffgrense, utløpt spor, gjeninntreden, omstart og gjenbrukt fiendeplass. Sammenlign identisk løperute ved 30, 60 og 144 FPS.
- Test E på frisk og antent fiende, samme fiende drept av to kilder i samme steg, ett drap og ett slipp. Test at nye fiender ikke arver merker. Dekk hvert kort og kombinasjonene over.
- Test 18 EXP, kø, holdt tast, dobbeltklikk, fokusbytte, samtidig død, siste kort og tom kortstokk. Mål at ingen spilltid går under tilbudet.
- Legg punkter per 60 cm tilbakelagt vei og ved skarpe svinger. Del lange hopp i løperuten, men bryt sporet ved teleportering. Gjenbruk en buffer med tidsstemplede segmenter. Spør eksisterende celler rundt segmentene og pulsen, og dedupliser med en teller per stabil fiendeplass. Nullstill status når plassen tas i bruk igjen. Ikke opprett en Actor eller timer per fiende eller flamme.
- Sammenlign uten og med aktive evner ved 500, 1000 og 1500 fiender med 800 krystaller og samme rute. Mål median og p99 for bildetid, tid på spilltråden og allokeringer etter oppvarming i minst tre kjøringer. Foreløpig mål er under 1 ms ekstra på spilltråden ved 1000 fiender og ingen gjentatte allokeringer i skadeberegningen. Test også en tett klynge over et kryss.
