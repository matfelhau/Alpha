# Nye deler av menyene og skjermen under runden

Lag delen i sin egen fil under `Source/Hordespill/Meny/`, og meld den inn nederst i den samme filen. `SMenyRot`, `SRundeHud`, `MenyFlyt` og `MenyActor` skal ikke endres.

## Menyene: `Meny/MenyMelding.h`

| Meld inn | Gir |
| --- | --- |
| `FMenySide` | En hel skjerm, med valg i hovedmenyen, pausen eller resultatet (`In`) |
| `FMenyFane` | En fane på Characters |
| `FMenyTillegg` | Noe oppå en skjerm som finnes, for eksempel knapper på Characters |
| `FMenyBilde` | Et ekstra bilde i `-MenyBilder` |

```cpp
static const TMeldt<FMenySide> Meldt(FMenySide{ .Id = TEXT("records"), .Title = GameText::Records, .In = { EMenyside::Main }, .Order = 35,
	.Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SRekordSide, &Menu); } });
```

- `Order` er plassen. De faste valgene og fanene står på 10, 20, 30 og så videre.
- `Build` kalles hver gang siden åpnes. Les tallene der, eller med lambda. Skal deler byttes ut mens siden er oppe, kall `Menu.RebuildPage()`. Bytter du dem i `Tick`, blinker de.
- Tastene kommer til `OnKeyDown` på det `Build` lager, også Esc. Svar `FReply::Unhandled()` på det du ikke bruker, så går Esc tilbake. Ikke la delen ta tastaturet selv (`SupportsKeyboardFocus`). Mus kommer som vanlig i Slate.
- `Menu.OpenPage(Id)` åpner en side fra hvor som helst, også midt i runden. Da står runden til siden lukkes. `Menu.Back()` går tilbake, og `Menu.StartRun()` starter runden. `Menu.LeaveRun("min-side")` forlater runden fra en side som ligger over runden, pausen eller resultatet, og åpner `min-side` oppå hovedmenyen. Siden vises med en gang, men selve runden byttes først når skjermen er svart, så les ikke tall fra runden der.
- `View` flytter kameraet og dreier figuren. `Subject` setter en annen figur eller et våpen der, og `bEmpty` lar det stå tomt. `bBeforeRun` gjør at Play går innom siden først.
- Sider med valg i hovedmenyen, og faner, kommer med i `-MenyBilder` av seg selv.
- `Meny/MenyDeler.h` har overskrift, strek, slør, tasthjelp og en ferdig side (`Frame`). Farger og skrift er i `Meny/MenyStil.h`.

## En samtale: `Meny/Samtale.h`

`Samtale::Open(Menu, Lines, Answers)` åpner samtaleruten fra menyen, rett før en runde, midt i den eller etterpå. `Lines` er inntil fire replikker (figur, tekst og inntil to svar, med det hun sier til hvert svar). `OnReply` får svaret, og `OnDone` kalles når siden er lukket, også når spilleren hoppet over resten med Esc.

## Skjermen under runden: `Meny/HudLag.h`

Lag en klasse av `IRundeLag`. `Read` kalles hver rute og henter det laget trenger, og `Draw` tegner det.

```cpp
static const TMeldt<FRundeLag> Meldt(FRundeLag{ .Id = TEXT("combo"), .Order = 20, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FComboLag>(); } });
```

- Tegn med `RundeTegning` og `MenyStil`, og gang gjennomsiktigheten med `Pen.Fade`.
- `bUnder` legger laget under tallene og linjene, for ting som hører til verden. `Source.GetPlace` finner plassen på skjermen.
- `bQuiet` toner laget ut sammen med tallene og linjene når ingen fiender er i nærheten. Bruk den på det som står fast.
- `Place` flytter laget sammen med en av delene spilleren kan dra i «Move the HUD» (`EHudDel` i `HudPlass.h`). En helt ny del får egen verdi der, med ramme i `GetHome` og navn i `HudFlytting.cpp`.
- `ShowSample` gir laget et eksempel i forhåndsvisningen på Gameplay-fanen i Settings. Uten vises det ikke der.
- Tasten til en evne hentes med `UInnstillingLagring::GetCurrentKeys()`, for spilleren kan bytte den. Tegn den med `RundeTegning::DrawKey`.
- Ingen søk per fiende i `Read`.

## En prikk i hovedmenyen

`FMenyPrikk` i `MenyMelding.h` viser at det er noe nytt bak et valg. `Choice` er id-en til siden, eller `play`, `characters`, `settings`, `updates` eller `quit`. `Line` leses hver rute, og en tom linje gir ingen prikk. `Draw` får punktet rett til høyre for navnet.

Et `FMenyTillegg` på `EMenyside::Entering` tegnes over figuren og reisen inn i runden. Den varer i 3,5 sekunder, og et trykk hopper til reisen (`Meny/Inngang.h`). `AMenyActor::GetEnterProgress()` går fra 0 til 1 over det hele.

`Id` må være unik. To like stopper spillet ved oppstart.

## Historien

`AHordeGameMode::SetStory(kapittel, runde)` velger en runde i historien, og `EndStory()` gir en vanlig runde igjen. Valget gjelder fra neste runde, og fjernes når spilleren går til hovedmenyen. Start med `StoryTalk::Start(Menu)` i stedet for `Menu.StartRun()`, så kommer samtalen først. `GetStory()` er målet mens runden er i gang, og `GetStoryResult()` er resultatet. Et nytt kapittel er bare nye tall, steder og replikker i `Story/StoryData.cpp`. `-HordeHistorie=1,3` starter kapittel 1, runde 3. Kartet over historien (`StoryUi/StoryMap`) får stedet av seg selv, og bruker `Content/Meny/Story/place_<nummer>.jpg` (kvadratisk), ellers `chapter_<nummer>.jpg`.

## Boss Rush

`UHordeProgress::IsRushOpen()` sier om modusen er åpen, og `GetRushBosses()` gir bossene spilleren har møtt. `AHordeGameMode::SetBossRush()` velger den for neste runde, på samme måte som `SetStory`, og `EndStory()` gir en vanlig runde igjen. `GetRush()` er framgangen mens runden er i gang, og `GetRushResult()` er resultatet med tid per boss, samlet tid og rekordene fra før. Rekordene ligger i `GetRecords().Rush`. `IsEndless()` er usant i både historien og Boss Rush. `-HordeBossRush` starter med alle bossene.
