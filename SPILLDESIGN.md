# Hordespill (arbeidstittel)

3D-hordespill i samme sjanger som Vampire Survivors, med spillbare figurer, evner og roguelike-oppgraderinger.

## Bestemt
- Motor: Unreal Engine 5, Windows
- Kamera skrått ovenfra
- Stil: anime med cel-shading, inspirert av Genshin Impact og Wuthering Waves, men med egne figurer
- Navn på figurer og evner, og all tekst i spillet, er på engelsk (Source/Hordespill/GameText.h)
- Spillbare figurer, i Config/DefaultGame.ini:

| Figur | Element | Våpen | Grunnangrep | Evner |
|---|---|---|---|---|
| Aurora | Fire, Sound, Bloom, Water, Time, Gravity eller Magnetism | First Light, sverd | Radiant Arc: bredt sveip med armen i valgt element, hvert tredje er større | ikke bestemt |
| Lyric Valentine | Sound | Heartbreaker, gitarøks | Power Chord: lydring på hvert slag i en fast takt | Drop: trykk på takten bygger en kjede som gjør ringene sterkere. Encore: de siste ringene spilles om igjen samtidig |
| Juniper Vale | Bloom | Last Harvest, ljå | Reap: bredt sveip med armen, med løv og blomsterblader, og fiender hun dreper, blir blomster | Overgrowth: hagen vokser og holder fiender fast. Harvest: sprenger alle blomstene i en kjedereaksjon |
- Hvert element legger en effekt på fienden. De tre første prøves først:
  - Fire, Burning: tar skade hvert sekund
  - Sound, Resonance: hvert treff lader, og det femte sender ut en sjokkbølge
  - Bloom, Rooted: holder fienden fast, og den blir til en blomst når den dør
  - Water, Soaked: gjør fienden tregere, og en våt fiende dyttes lenger. Bosser bremses bare litt. Tallene, og at Aurora kan velge Water, er valgt av Claude
  - Time, Echo: en del av skaden treffer samme fiende én gang til etter to sekunder. Et ekko lager aldri nye ekko. Tallene, og at Aurora kan velge Time, er valgt av Claude
  - Gravity, Crushed: fiender dras sammen, men aldri mot spilleren, og tar mer skade når de står i klynge. Bosser dras ikke. Tallene, og at Aurora kan velge Gravity, er valgt av Claude
  - Magnetism, Magnetized: fiender som dør, etterlater skrap, og levende magnetiserte fiender trekker til seg skrapet og prosjektilene til spilleren. Tallene, og at Aurora kan velge Magnetism, er valgt av Claude
  - Ink, Inked: merkede fiender deler smerten. En del av skaden én av dem tar, treffer også de andre, men går aldri videre derfra. Hører til Frida. Tallene, og taket på hvor mye som deles, er valgt av Claude
- Spilleren kan få et element til senere i runden, som et kort ved nytt nivå, og elementene reagerer med hverandre. Første reaksjon, Wildfire: Burning og Rooted får hagen til å brenne. Neste, Steam: Burning og Soaked gir en dampsky som skader fiendene rundt. Flere kommer når Steam er prøvd. At kortet kommer på det femte valget, at det gir Fire, Sound, Bloom eller Water, og tallene for brannen og dampen, er valgt av Claude
- Når to elementer møtes, spretter navnet på reaksjonen ut av fienden, i sin egen farge. Navnet blir større jo flere som reagerer samtidig. Hvor nær og hvor tett i tid de må være for å dele navn, er valgt av Claude. Styrken til hver reaksjon settes ett sted, i `FReactionStrength`
- Big Pull: når all EXP på bakken suges inn på en gang, telles den opp i ett stort tall ved siden av figuren, og kortene for nytt nivå venter til tallet er ferdig. En Lodestone, en sjelden ting fra fiender, gjør det når spilleren tar den. Den faller tidligst etter 50 til 90 sekunder, så 80 til 140 sekunder etter at den forrige ble tatt, og det ligger aldri to samtidig. Navnet og tidene er valgt av Claude. Mye vanlig EXP på en gang gir også tallet. Grensene er valgt av Claude og står i `FStortDrag`
- EXP er slipte krystaller med strek, og formen viser hva de er verdt: en liten blå, en med en mindre ved siden av, og en fiolett klynge. Utseendet er godkjent av Mathias. Grensene, 2 og 10 EXP, er valgt av Claude og står i `KrystallForm`
- Utgavene av Fireball, Sound Burst, Bloom Burst, Fire Trail, Rooted og Resonance fra forbedringsskissene er godkjent av Mathias. Fire Trail skader så lenge det er flammer, og glørne etterpå skader ingen. Rooted endrer ikke fargen på fienden. At glørne ligger i 1,4 sekunder, og at høyst 10 ringer fra Resonance vises samtidig, er valgt av Claude
- Near Miss: løper spilleren så vidt forbi en fiende uten å treffe den, kommer et lite glimt, og flere på rad gir høyere tone. Det gir ingen bonus. Avstanden (40 cm) og tiden for å holde rekken (1,6 s) er valgt av Claude og står i `FNaerBom`
- Living Meadow: gresset svarer på elementet. Fire kommer først: gresset tar fyr, brannen sprer seg og gir fiender Burning, og brent gress er borte en stund. Flammene står samlet i fronten og brer seg utover, og gresset svis i flekker med gyllen kant og grønne øyer. Tallene ligger i Meadow/MeadowSim.h
- Angrepene kommer fra kroppen, aldri fra våpenet. Våpen er passive og vises bare på Weapon-fanen
- Aurora er hovedfiguren, og spilleren velger elementet hennes. De andre figurene har ett fast element
- Ved nytt nivå stopper runden, og spilleren velger ett av tre kort. Hvert kort kan tas flere ganger og blir sterkere
- Kortene har 3, 4 eller 5 stjerner, som gir ett, to eller tre nivåer. Sjansen for 5 øker til den kommer, senest på det tiende valget
- Spilleren kan ta kort ut av bunken til hver figur (Your Deck). De kommer aldri i runden
- Fusion gir et valg mellom to. Den andre er borte ut runden
- Noen kort hører til en figur (Signature), en hjelper (Helper), en boss man har slått (Boss) eller to elementer som reagerer (Reaction). De tas én gang i runden og har ingen nivåer
- Card Sets: tre kort av samme slag (Attack, Speed eller Life) gir en liten, fast fordel ut runden
- Ved kortvalget kan spilleren bytte kortene (Reroll), fjerne et kort ut runden (Banish) eller spare et til neste nivå (Hold). Kortene viser evnen de passer best til, og kan snus for å se alle nivåene
- Et kort med 5 stjerner snus med lys, og en powerup på maks nivå får gullikon. Ett trykk går alltid rett videre: ingen nedtelling eller animasjon holder runden etter et kortvalg. Fusion har sin egen skjerm, og veien dit vises i pausen og ved kortvalget
- Spilleren kan merke opptil tre favoritter og la spillet velge kort etter en liste (Auto Pick). Det endrer ikke sjansene
- Våpen vises ikke på figurene. Hvert våpen gir én passiv effekt: Heartbreaker, hvert fjerde angrep treffer dobbelt så bredt. Dawnless, hvert femte går hele veien rundt. Wayside, litt liv når ett sveip dreper mange. First Light, første treff på hver fiende gjør dobbel skade. Last Harvest, dreper fiender under 15 % liv, men ikke bosser. Garage Days, lydringene dytter fiender bort. 5★-våpen gir også litt ekstra til sin egen figur. Hva det er, er valgt av Claude og ikke bekreftet: med Aurora sender First Light ut en bølge hvert tredje sveip. Med Lyric når annenhver ring dobbelt så langt når kjeden til Drop er full. Med Juniper når hver blomst i Harvest 25 % lenger
- Talents: hver av de tre evnene til en figur går fra nivå 1 til 5 og betales med Embers. Nivå 2 og 4 gir 15 % mer skade hver, nivå 3 og 5 endrer evnen
- Awakening: fullførte runder med et element vekker en ekstra virkning for figuren, høyst tre per figur. Aurora først. Fire, Kindred Flame: flammen hopper videre når en brennende fiende dør. Sound, Fourth Beat: sjokkbølgen kommer på det fjerde treffet. Bloom, Burst Bloom: en rotfestet fiende sprekker når den dør. Virkningene, ti runder per element og resten av tallene er valgt av Claude
- Musikk: rolig og drømmende i menyene, energisk i runden og hos bossen, med samme melodi. Runden får en tettere utgave når det er mange fiender. Når den bytter, er valgt av Claude. Se docs/MUSIKK.md
- Summon: et trekk koster 100 Starlight, og 5 stjerner gir alltid den spilleren går for. Karakterer 3 %, senest på trekk 40. Våpen 4 %, senest på trekk 30. 4 stjerner eller bedre senest på trekk 10. Ti gratis trekk etter første runde
- Resultatet viser hva som drepte spilleren, med de siste treffene. Under 25 % liv varsler runden med røde kanter, og en bue viser hvor treff kom fra
- Resultatet viser også karakter, ny rekord, Starlight som telles opp og det som er låst opp. Ett trykk hopper over alt. Resten ligger på Run details: høydepunkter, kortet i runden, laget, sammenligning og kart. Runden kan avsluttes fra pausen uten å miste noe
- Pausen har Quick settings ved siden av listen: musikk, lyder, risting og skadetall
- Skadetall over fiendene (alle, bare store eller av), piler mot boss og kiste utenfor skjermen, og beskjed når rekorden slås midt i runden
- Skjermen under runden viser rekken av drap uten pause, det spilleren plukker opp, et lite kart over horden, og korte setninger fra figuren. Etter pause og kortvalg telles det ned fra tre før runden går videre. Alle fem kan slås av
- Valutaer: Starlight tjenes i runder. Moonglass er premium og veksles én til én til Starlight, bare den veien. Trekk og Shards tar bare Starlight som er tjent i runder. Embers er til Talents og Shards til våpen
- Shop i hovedmenyen. Moonglass vises, men kan ikke kjøpes ennå, og ingen betaling er koblet til. Priser og belønninger er forslag og står i Source/Hordespill/Shop/WalletSim.h
- Milestones i hovedmenyen gir Starlight. Ett mål kan festes og vises som en quest til venstre under runden
- Run Quests: tre små oppdrag på samme sted, nye i hver runde, som gir Starlight når de løses. Oppdragene, målene og beløpene er forslag og står i Source/Hordespill/Goals/
- Haven er et hjem man går inn i fra hovedmenyen. Haven Level øker når man spiller, uansett hvordan runden går, og hvert nivå åpner et sted. Spilleren velger selv om Workshop, Library eller Stage kommer først, og får alle til slutt. Det tegnede bildet av huset er bakgrunnen når man kommer inn i Haven, men ikke i hovedmenyen. Man ser hvem som er hjemme og hva de gjør, kan snakke med dem og velge svar, se slåtte bosser i Trophy Hall og ta imot ønsker på Notice Board som løses i vanlige runder. Antall runder per nivå, tekstene, ønskene og beløpene er forslag og står i Source/Hordespill/Haven/ og Goals/
- Secret Goals: skjulte mål med bare et hint, til spilleren har klart dem. Målene er forslag
- Records i hovedmenyen: rekordene, en detaljert statistikk med nisjetall, og Field Guide over fiendene
- Cards i hovedmenyen: alle kortene, med hvor mange ganger de er valgt og hva de gir. Kort som ikke er funnet, er skjult
- Figurene har egne tall for liv, fart og krit. De vises på Stats-fanen og side om side på Compare.
- Danger Level: horden blir sterkere i fem nivåer utover i runden, og hvert nivå gir mer Starlight for tiden man overlever der. Break the Boss: skade tett på bossen fyller en linje, og da velter den og tar mer skade i noen sekunder. Linjen tømmes når spilleren trekker seg unna. Final Hit: det siste treffet på bossen vises i sakte film, tett på. Tallene er valgt av Claude, og bossene har fått 20 % mer liv så brudd ikke gjør kampen lettere
- Endless er den vanlige runden, uten slutt. Hvert femte minutt lærer horden noe som varer: flere fiender (5:00), to bosser samtidig (10:00) og raskere fiender (15:00). Trinnene på 20:00 og 25:00 er ikke bestemt. Danger Level øker liv og skade, og trinnene rører aldri det. Runder i historien kan slå trinnene og de faste bossene av. Tallene er forslag og står i Source/Hordespill/Fiender/StageSim.h
- Story: korte runder med mål og slutt, i kapitler. Solen går ikke ned, for klokken som ringer inn kvelden er stjålet. Kapittel 1 er The Stolen Bell med fire runder: hold ut, følg klokken, klipp de røde trådene og slå The Bellwether. Hver runde har tre stjerner: klart, ingen falt, og tid (drap i runden med fast lengde). Juniper blir spillerens etter kapittel 1, Lyric etter 2 og Ronja etter 3. Faller spilleren i en historierunde, reiser hun seg én gang med halvt liv og mister stjernen for ingen fall. Faller hun igjen, er runden tapt. Tider, tall, steder og replikker er forslag og står i Source/Hordespill/Story/StoryData
- Boss Rush: alle bossene spilleren har møtt, én etter én i fast rekkefølge, uten horde. Livet kommer ikke tilbake underveis, uansett kort, våpen eller evne. Tiden mot hver boss og beste runde lagres med de andre rekordene, og pausene mellom bossene teller ikke. Den åpnes etter kapittel 2, og til kapitlet finnes, når begge bossene er slått. Etter hver boss velger spilleren ett av tre kort, og det er alt: ingen EXP og ingen kiste. Bossene har vanlig styrke. Pausene, at Vitality og Magnet er ute av bunken, og Starlight (som i en vanlig runde) er forslag, og står i Source/Hordespill/Story/RushSim.h
- Play åpner valget mellom Story, Endless, Boss Rush og Training Ground. Boss Rush viser bossene, beste tid mot hver av dem og beste runde, og resultatet viser tiden per boss. Story viser kapitlet med rundene, stjernene og figuren man får. Endless viser beste tid og neste belønning, som er den samme som i Milestones. Endless åpnes etter kapittel 1, og er åpen med en gang for den som har en beste tid. Der kan spilleren også slå på «Make it harder», fire regler som gjør runden vanskeligere og gir mer Starlight. En runde i historien har målet til venstre på skjermen, og ingen Run Quests
- World Map: Story på Play åpner et kart der hvert kapittel har sitt sted, med stjernene og neste runde. Velger man et åpent sted, åpnes kapitlet. Kapitler som ikke finnes, står som skygger med «???» og røper ingenting. Stedene leses fra Source/Hordespill/Story/StoryData
- Begge går innom Prepare før runden. Der velger spilleren figur, element og to hjelpere, og ser bossene som kommer og beste tid
- Fra Characters åpnes egne sider for hver figur: snu henne og velge positur (Pose), se evnene i bruk (Watch), historien (Story), båndet (Bond) og elementet (Element), og samlingen av alle våpen og figurer (Weapons, Collection)
- Bond øker når figuren spilles, og åpner bare historier og positurer. Det gjør aldri angrepene sterkere
- Bakgrunnen på Characters følger elementet (Element Room): glør, noter, blomsterblader eller regn i luften. Den bytter mens spilleren ser på
- Hver figur har en stor forside med navnet over hele skjermen (Showcase), og tre bilder som viser hvordan hun spilles (Play Style). Bildene er fra spillet
- Våpen kan ses nært, snus og zoomes, med punkter som forteller om detaljene (Inspect). Våpen vises bare på våpensidene og i Summon

## Forkastet
- Klassene Ridder, Nekromant og Jeger, og klassenavn på norsk

## Forslag, ikke endelig bestemt
- Fusion er bestemt: en powerup på maks nivå og signaturvåpenet gir et eget 5★-kort. Navn, krav og virkning er forslag: Daybreak (Aurora, Power), hvert sveip sender en bølge i alle retninger. Wall of Sound (Lyric, Tempo), hver ring får to ekko. Wild Garden (Juniper, Reach), Reap går hele veien rundt og når lenger
- Den andre Fusion-en til hver er forslag: Noon (Aurora), én bølge rett fram som er dobbelt så sterk. Solo (Lyric) og Harvest Moon (Juniper), hvert tredje angrep treffer tre ganger så hardt. Tallene står i `FusionRules`.
- Navnene, virkningene og tallene på disse kortene er forslag og står i `Upgrades/SpecialCards.*`. Signature: annenhver bruk av én evne går av en gang til med halv skade, eller er 25 % raskere klar når den ikke kan gjentas med en gang. Helper: 20 % kortere ventetid, eller evnen to ganger hvert tredje besøk. Boss: en klokke som dytter bort fiender hvert 12. sekund, og et lys som skader dem tett på. Reaction: Wildfire når 40 % lenger, og dampskyene fra Steam 25 % lenger
- Minst 12 av de 19 kortene må være med, og minst 5 av de 7 med nivåer. Tallene står i `FCardDeck`
- Settene: Power, Reach og Potency er Attack (+10 % skade). Tempo og Swift er Speed (+8 % angrepsfart). Magnet, Vitality og Mend er Life (+15 % maks liv). Kort fra kister teller. Tallene står i `SetRules`
- Antallet per runde: to Reroll, ett Banish og ett Hold. Hvilke evner hvert kort passer til, står i `UpgradeRules::GetGoodWith`
- Ronja (id tamsin) er Fire: Flare Kick, Wildfire Dash (Q) og Flashpoint (E). Maya (id clementine) er Bloom: Petal Ring, Safe Garden (Q) og Golden Hour (E). Godkjent av Mathias 2026-12-22. Tallene er ikke bestemt
- Cinderella (id isolde) er Water: Drizzle, Stillwater (Q) og First Frost (E). Mia (id sable) er Time: Nightfall, Borrowed Time (Q) og Midnight (E). Godkjent av Mathias 2026-12-22. Tallene er ikke bestemt
- Signaturvåpnene Winter's Vow (Cinderella), Ember Waltz (Ronja), Nightshade (Mia), Sunday Best (Maya) og Last Word (Frida): utseendet er godkjent, men navnene og virkningene er forslag, og de gir ingen virkning ennå
- Frida (id odette) er Ink: Long Stroke, Second Draft (Q) og Final Page (E). Godkjent av Mathias 2026-12-22. Tallene er ikke bestemt
- Luna og Selma (id vesper) kan prøves med Fireball fra Aurora. Navnene er bestemt. Element, våpen og evner er ikke bestemt
- Tallene for Bond (BondRules i Meny/Figursider/BondSim.h), når hver positur åpnes, og historiene i Meny/Figursider/FigurHistorie.cpp. Historiene er skrevet av Claude og ikke lest av Mathias ennå
- Fargene på forsidene (Meny/Figursider/Forside.cpp), tekstene i Play Style (Spillestil.cpp) og tekstene om våpnene i Inspect (Vaapendetaljer.cpp). De er skrevet av Claude og ikke lest av Mathias ennå
- Grunnangrepet går av seg selv, og hver figur har to evner spilleren utløser
- Elementer som reagerer med hverandre når flere effekter ligger på samme fiende
- De første kortene (Upgrades/UpgradeSim.h): Power, Tempo, Reach, Swift, Magnet, Vitality og ett som styrker elementet, med fem nivåer hver
- Merkene i Field Guide og hvor lang en runde må være for å telle som fullført (Records/RecordBook.h), og tekstene om fiendene
- Liv, fart, kritsjanse og kritskade per figur (Stats i Config/DefaultGame.ini), og at kritiske treff bare gjelder grunnangrepet og Burst, og da alle angrepet treffer
- Prisene på talents (Talents/TalentSim.h) og hva nivå 3 og 5 gjør med hver evne (tall i Talents/TalentEffects.h, tekst i Meny/TalentVisning.cpp)
- Senere kort skal endre hvordan angrep virker, ikke bare øke tall
- To riktige oppgraderinger kan smelte sammen til en sterkere
- Runder på 10-15 minutter med bølger, minibosser og sluttboss
- Nye figurer og oppgraderinger låses opp mellom rundene
- Lykta i Ildris belte lyser sterkere jo mer som brenner

## Første versjon
Én arena, en enkel figur i Ildris farger, ildkuler, ildspor, eksplosjon, store horder av én fiendetype,
erfaring og valg mellom tre oppgraderinger. Cel-shading og konturer fra start.
Kampen skal være gøy før vi legger til mer innhold.

## Lærdom fra flyspillet
Det så bra ut, men spill-loopen var kjedelig: alle problemer ble løst likt. Test spillfølelsen tidlig.

## Oppsett som gjenstår
- [ ] Epic Games Launcher
- [ ] Visual Studio 2022: "Game development with C++"
- [ ] Unreal Engine 5, nyeste versjon som ikke er Preview
- [ ] VRoid Studio til Ildri-modellen, og tillegget VRM4U til import (sjekk støtte for valgt UE-versjon)
