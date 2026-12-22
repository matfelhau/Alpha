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
- `Menu.OpenPage(Id)` åpner en side fra hvor som helst, også midt i runden. Da står runden til siden lukkes. `Menu.Back()` går tilbake, og `Menu.StartRun()` starter runden.
- `View` flytter kameraet og dreier figuren. `Subject` setter en annen figur eller et våpen der, og `bEmpty` lar det stå tomt. `bBeforeRun` gjør at Play går innom siden først.
- Sider med valg i hovedmenyen, og faner, kommer med i `-MenyBilder` av seg selv.
- `Meny/MenyDeler.h` har overskrift, strek, slør, tasthjelp og en ferdig side (`Frame`). Farger og skrift er i `Meny/MenyStil.h`.

## Skjermen under runden: `Meny/HudLag.h`

Lag en klasse av `IRundeLag`. `Read` kalles hver rute og henter det laget trenger, og `Draw` tegner det.

```cpp
static const TMeldt<FRundeLag> Meldt(FRundeLag{ .Id = TEXT("combo"), .Order = 20, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FComboLag>(); } });
```

- Tegn med `RundeTegning` og `MenyStil`, og gang gjennomsiktigheten med `Pen.Fade`.
- `bUnder` legger laget under tallene og linjene, for ting som hører til verden. `Source.GetPlace` finner plassen på skjermen.
- `bQuiet` toner laget ut sammen med tallene og linjene når ingen fiender er i nærheten. Bruk den på det som står fast.
- Ingen søk per fiende i `Read`.

`Id` må være unik. To like stopper spillet ved oppstart.
