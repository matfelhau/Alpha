#include "FigurSider.h"

#include "../../Story/StoryTalk.h"
#include "../../BeatClock.h"
#include "../../ChordSim.h"
#include "../../Evner/BlazeSim.h"
#include "../../Evner/DropSim.h"
#include "../../Evner/FrozenSim.h"
#include "../../Evner/GardenSim.h"
#include "../../Evner/InkSim.h"
#include "../../Evner/NightSim.h"
#include "../../Evner/PetalSim.h"
#include "../../Evner/RainSim.h"
#include "../../Evner/TeamSim.h"
#include "../../AbilitySim.h"
#include "../../Fiender/BossSim.h"
#include "../../GameText.h"
#include "../../HordeRoster.h"
#include "../../SlashSim.h"
#include "../MenyActor.h"
#include "../MenyFigurer.h"
#include "../MenyMelding.h"
#include "../MenyStil.h"
#include "Bondside.h"
#include "Elementside.h"
#include "FigurPositur.h"
#include "Filmside.h"
#include "Forside.h"
#include "HjelperScene.h"
#include "Historieside.h"
#include "Positurside.h"
#include "Prepareside.h"
#include "RomScene.h"
#include "Samlingside.h"
#include "SFigurrad.h"
#include "SFigurside.h"
#include "SideTekst.h"
#include "Spillestil.h"
#include "VaapenScene.h"
#include "Vaapenside.h"
#include "Vaapensyn.h"

// Her moeter sidene spillet: de faar tallene fra figurlisten og valgene, og svarene gaar tilbake. Ingen andre filer i mappen kjenner menyen.

namespace
{
	FSidefigur ReadFigure(UHordeSelection* Selection, int32 Index)
	{
		const FMenyFigur& Figure = MenyFigurer::All()[Index];
		FSidefigur Out;
		Out.Id = Figure.Id;
		Out.Name = Figure.Name;
		Out.bOwned = Figure.bPlayable;
		if (!Figure.bUndecided)
		{
			const EHordeElement Element = MenyFigurer::GetElement(Selection, Index);
			Out.Element = MenyFigurer::GetElementName(Element);
			Out.Tint = MenyFigurer::GetTint(Element);
		}
		else { Out.Tint = MenyStil::Gold(); }
		return Out;
	}

	/** Figuren siden handler om: den man har bladd fram paa Characters, ellers den som er valgt. */
	int32 GetFigure(const AMenyActor& Menu) { return Menu.GetFlow().IsBrowsing() ? Menu.GetShownFigure() : MenyFigurer::GetSelected(&Menu); }

	TArray<FName> GetAbilityIds(int32 Figure)
	{
		const FHordeCharacter* Character = UHordeRoster::Get().Find(MenyFigurer::All()[Figure].Id);
		return Character ? Character->Abilities : TArray<FName>();
	}

	const TCHAR* GetEffectText(EHordeElement Element)
	{
		switch (Element)
		{
		case EHordeElement::Fire: return TEXT("Enemies lose health every second.");
		case EHordeElement::Sound: return TEXT("Every fifth hit sends out a shockwave.");
		case EHordeElement::Bloom: return TEXT("Holds enemies in place. They leave a flower behind.");
		case EHordeElement::Water: return TEXT("Enemies are slower and easier to push.");
		case EHordeElement::Time: return TEXT("Part of the damage hits once more.");
		case EHordeElement::Gravity: return TEXT("Enemies are pulled together, and take more damage in a crowd.");
		case EHordeElement::Magnetism: return TEXT("Pulls scrap and shots toward the enemy.");
		case EHordeElement::Ink: return TEXT("Marked enemies share the damage they take.");
		default: return TEXT("");
		}
	}

	FString Number(float Value) { return FString::Printf(TEXT("%.3g"), Value); }

	/** Tallene slik de er i runden, foer vaapen og powerups. */
	TArray<FEvnetall> GetNumbers(FName Ability, EHordeElement Element)
	{
		using namespace SideTekst;
		if (Ability == TEXT("RadiantArc") || Ability == TEXT("Reap") || Ability == TEXT("FlareKick"))
		{
			const FSlashSettings Slash = Ability == TEXT("Reap") ? SlashNumbers::GetReap() : Ability == TEXT("FlareKick") ? SlashNumbers::GetKick() : SlashNumbers::GetArc(Element);
			return { { Damage, Number(Slash.Damage) }, { Every, Seconds(Slash.Interval) }, { Range, Meters(Slash.Radius) } };
		}
		if (Ability == TEXT("Trail"))
		{
			const FTrailSettings Trail;
			return { { Damage, Number(Trail.Damage) }, { Every, Seconds(Trail.Interval) }, { Cooldown, Seconds(Trail.Cooldown) } };
		}
		if (Ability == TEXT("Burst"))
		{
			const FBurstSettings Burst;
			return { { Damage, Number(Burst.Damage) }, { Range, Meters(Burst.Radius) }, { Cooldown, Seconds(Burst.Cooldown) } };
		}
		const FChordSettings Chord;
		if (Ability == TEXT("PowerChord")) { return { { Damage, Number(Chord.Damage) }, { Every, Seconds(FBeatClock().GetBeatLength()) }, { Range, Meters(Chord.MaxRadius) } }; }
		if (Ability == TEXT("Encore")) { return { { Rings, FString::FromInt(Chord.EncoreRings) }, { Cooldown, Seconds(Chord.EncoreCooldown) } }; }
		if (Ability == TEXT("Drop"))
		{
			const FDropSettings Drop;
			return { { FullChain, Times(1.f + Drop.MaxChain * Drop.DamagePerLink) } };
		}
		if (Ability == TEXT("Overgrowth"))
		{
			const FOvergrowthSettings Garden;
			return { { Damage, Number(Garden.Damage) }, { Every, Seconds(Garden.Interval) }, { Cooldown, Seconds(Garden.Cooldown) } };
		}
		if (Ability == TEXT("Harvest"))
		{
			const FHarvestSettings Harvest;
			return { { Damage, Number(Harvest.Damage) }, { Range, Meters(Harvest.Radius) }, { Cooldown, Seconds(Harvest.Cooldown) } };
		}
		if (Ability == TEXT("WildfireDash"))
		{
			const FDashSettings Dash;
			return { { Damage, Number(Dash.Damage) }, { Range, Meters(Dash.Distance) }, { Cooldown, Seconds(Dash.Cooldown) } };
		}
		if (Ability == TEXT("Flashpoint"))
		{
			const FFlashpointSettings Blast;
			return { { Damage, FString::Printf(TEXT("%s-%s"), *Number(Blast.Damage), *Number(Blast.MaxDamage)) }, { Cooldown, Seconds(Blast.Cooldown) } };
		}
		if (Ability == TEXT("PetalRing"))
		{
			const FPetalRingSettings Petals;
			return { { Damage, Number(Petals.Damage) }, { Every, Seconds(Petals.Interval) }, { Range, Meters(Petals.EndRadius) } };
		}
		if (Ability == TEXT("SafeGarden"))
		{
			const FSafeGardenSettings Safe;
			return { { Healing, FString::Printf(TEXT("%s/s"), *Number(Safe.Heal)) }, { Lasts, Seconds(Safe.Time) }, { Cooldown, Seconds(Safe.Cooldown) } };
		}
		if (Ability == TEXT("GoldenHour"))
		{
			const FGoldenHourSettings Storm;
			return { { Damage, FString::Printf(TEXT("%s-%s"), *Number(Storm.Damage), *Number(Storm.MaxDamage)) }, { Lasts, Seconds(Storm.Time) }, { Cooldown, Seconds(Storm.Cooldown) } };
		}
		if (Ability == TEXT("Drizzle"))
		{
			const FDrizzleSettings Rain;
			return { { Damage, Number(Rain.Damage) }, { Every, Seconds(Rain.Interval) }, { Range, Meters(Rain.Range) } };
		}
		if (Ability == TEXT("Stillwater"))
		{
			const FStillwaterSettings Lake;
			return { { Damage, Number(Lake.Damage) }, { Every, Seconds(Lake.Interval) }, { Lasts, Seconds(Lake.Time) }, { Cooldown, Seconds(Lake.Cooldown) } };
		}
		if (Ability == TEXT("FirstFrost"))
		{
			const FFrozenSettings Frost;
			return { { Damage, Number(Frost.Damage) }, { Cooldown, Seconds(Frost.Cooldown) } };
		}
		if (Ability == TEXT("Nightfall"))
		{
			const FNightfallSettings Night;
			return { { Damage, Number(Night.Damage) }, { Every, Seconds(Night.Interval) }, { Range, Meters(Night.Radius) } };
		}
		if (Ability == TEXT("LongStroke"))
		{
			const FLongStrokeSettings Stroke;
			return { { Damage, Number(Stroke.Damage) }, { Every, Seconds(Stroke.Interval) }, { Range, Meters(Stroke.Length) } };
		}
		if (Ability == TEXT("SecondDraft"))
		{
			const FSecondDraftSettings Draft;
			return { { Damage, Number(Draft.Damage) }, { Lasts, Seconds(Draft.Time) }, { Cooldown, Seconds(Draft.Cooldown) } };
		}
		if (Ability == TEXT("FinalPage"))
		{
			const FFrozenSettings Page = InkNumbers::GetFinalPage();
			return { { Damage, Number(Page.Damage) }, { Cooldown, Seconds(Page.Cooldown) } };
		}
		const FBorrowSettings Borrow;
		if (Ability == TEXT("BorrowedTime")) { return { { SavedDamage, Times(Borrow.Factor) }, { Lasts, Seconds(Borrow.Time) }, { Cooldown, Seconds(Borrow.Cooldown) } }; }
		if (Ability == TEXT("Midnight")) { return { { Cooldown, Seconds(Borrow.MidnightCooldown) } }; }
		return {};
	}

	/** Prepare mot det ekte spillet. */
	class FEktePreparespill : public IPreparespill
	{
	public:
		explicit FEktePreparespill(AMenyActor& InMenu) : Menu(&InMenu)
		{
			if (UHordeSelection* Selection = GetSelection()) { Team.Sync(Selection->GetHelpers()); }
		}

		virtual FPrepareVisning Read() const override
		{
			FPrepareVisning View;
			UHordeSelection* Selection = GetSelection();
			const int32 Leader = MenyFigurer::GetSelected(Menu.Get());
			const FMenyFigur& Figure = MenyFigurer::All()[Leader];
			View.Leader = ReadFigure(Selection, Leader);
			if (!Figure.bUndecided)
			{
				const TArray<FName> Ids = GetAbilityIds(Leader);
				const TArray<FMenyEvne> Abilities = MenyFigurer::GetAbilities(Selection, Leader);
				for (int32 Index = 0; Index < FMath::Min(Ids.Num(), Abilities.Num()); ++Index) { View.Abilities.Add({ Ids[Index], Abilities[Index].Name }); }
				const TArray<EHordeElement> Elements = MenyFigurer::GetElements(Selection, Leader);
				for (const EHordeElement Element : Elements) { View.Elements.Add({ MenyFigurer::GetElementName(Element), MenyFigurer::GetTint(Element) }); }
				View.Element = FMath::Max(0, Elements.Find(MenyFigurer::GetElement(Selection, Leader)));
			}
			View.bHelpers = GetCandidates().Num() > 0;
			for (int32 Slot = 0; Slot < FHjelpevalg::NumSlots; ++Slot)
			{
				const FName Id = Team.Get(Slot);
				const int32 Index = MenyFigurer::All().IndexOfByPredicate([Id](const FMenyFigur& Each) { return Each.Id == Id; });
				if (Id.IsNone() || Index == INDEX_NONE) { continue; }
				const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
				View.Helpers[Slot].Figure = ReadFigure(Selection, Index);
				View.Helpers[Slot].bInWorld = Character && UHordeRoster::HasModel(*Character);
				const int32 Ability = Character ? Character->Abilities.Find(TeamRules::GetAssist(Character->Abilities)) : INDEX_NONE;
				const TArray<FMenyEvne> Abilities = MenyFigurer::GetAbilities(Selection, Index);
				if (Abilities.IsValidIndex(Ability)) { View.Helpers[Slot].Ability = Abilities[Ability].Name; }
			}
			View.Bosses = { { TEXT("Bell"), GameText::Bellwether, BossTuning::Period }, { TEXT("Moth"), GameText::MotherLantern, 2.f * BossTuning::Period } };
			View.Best = FigurTall::GetBestTime(Menu.Get());
			// Boons vises naar shoppen (#46) er inne og runden kan starte med den som er valgt.
			return View;
		}

		virtual void MoveLeader(int32 Step) override
		{
			UHordeSelection* Selection = GetSelection();
			if (!Selection) { return; }
			const TArray<FMenyFigur>& Figures = MenyFigurer::All();
			const int32 Before = MenyFigurer::GetSelected(Menu.Get());
			for (int32 Tries = 1; Tries < Figures.Num(); ++Tries)
			{
				const int32 Next = ((Before + Step * Tries) % Figures.Num() + Figures.Num()) % Figures.Num();
				if (!Figures[Next].bPlayable || !Selection->SelectCharacter(Figures[Next].Id)) { continue; }
				Team.Lead(Figures[Next].Id, Figures[Before].Id, Selection->CanHelp(Figures[Before].Id));
				Apply();
				return;
			}
		}

		virtual void SetElement(int32 Index) override
		{
			UHordeSelection* Selection = GetSelection();
			const int32 Leader = MenyFigurer::GetSelected(Menu.Get());
			const TArray<EHordeElement> Elements = MenyFigurer::GetElements(Selection, Leader);
			if (Elements.IsValidIndex(Index)) { MenyFigurer::SetElement(Selection, Leader, Elements[Index]); }
		}

		virtual void CycleHelper(int32 Slot) override
		{
			Team.Cycle(Slot, GetCandidates());
			Apply();
		}

		virtual void RemoveHelper(int32 Slot) override
		{
			Team.Remove(Slot);
			Apply();
		}

		virtual void SetBoon(int32) override {}
		virtual void Start() override { if (Menu.IsValid()) { StoryTalk::Start(*Menu); } }
		FName GetHelper(int32 Slot) const { return Team.Get(Slot); }

	private:
		UHordeSelection* GetSelection() const { return UHordeSelection::Get(Menu.Get()); }

		TArray<FName> GetCandidates() const
		{
			TArray<FName> Ids;
			const UHordeSelection* Selection = GetSelection();
			for (const FMenyFigur& Figure : MenyFigurer::All())
			{
				if (Selection && Selection->CanHelp(Figure.Id)) { Ids.Add(Figure.Id); }
			}
			return Ids;
		}

		/** Laget i spillet blir likt plassene paa siden. */
		void Apply()
		{
			UHordeSelection* Selection = GetSelection();
			if (!Selection) { return; }
			const TArray<FName> Wanted = Team.GetAll();
			// Foerst ut, saa det er plass til de nye.
			for (const FName& Id : Selection->GetHelpers()) { if (!Wanted.Contains(Id)) { Selection->ToggleHelper(Id); } }
			for (const FName& Id : Wanted) { if (!Selection->GetHelpers().Contains(Id)) { Selection->ToggleHelper(Id); } }
			Team.Sync(Selection->GetHelpers());
		}

		TWeakObjectPtr<AMenyActor> Menu;
		FHjelpevalg Team;
	};

	/** Sidene som styrer kameraet eller verden mens de er oppe. Svake, for widgeten eier dem. */
	TWeakPtr<FPositurside> OpenPoses;
	TWeakPtr<FEktePreparespill> OpenPrepare;
	TWeakPtr<FVaapensyn> OpenInspection;
	/** Vaapenet som ble valgt paa stativet, saa Inspect vet hva den skal vise, og stativet hvor man var. */
	FStativvaapen Inspected;

	TSharedRef<SWidget> Show(const TSharedRef<FFigurside>& Page) { return SNew(SFigurside, Page); }

	/** Bak sider uten figur: kameraet ser forbi henne, saa hun ikke staar bak teksten. */
	FMenyUtsnitt LookAway(AMenyActor&) { return { FVector(900.0, 2.8, 150.0), 0.f }; }

	TSharedRef<SWidget> BuildPrepare(AMenyActor& Menu)
	{
		const TSharedRef<FEktePreparespill> Game = MakeShared<FEktePreparespill>(Menu);
		OpenPrepare = Game;
		UHjelperScene::Get(Menu);
		return Show(MakeShared<FPrepareside>(Game));
	}

	TSharedRef<SWidget> BuildPoses(AMenyActor& Menu)
	{
		const int32 Figure = GetFigure(Menu);
		const FName Id = MenyFigurer::All()[Figure].Id;
		const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
		const UFigurPositur* Poses = UFigurPositur::Get(&Menu);
		// Uten egne klipp ville alle positurene sett like ut.
		const bool bPoses = Poses && Character && UHordeRoster::Get().GetIdleActs(*Character).Num() >= BondRules::NumPoses - 1;
		const TSharedRef<FPositurside> Page = MakeShared<FPositurside>(ReadFigure(UHordeSelection::Get(&Menu), Figure), FigurTall::GetRuns(&Menu, Id), bPoses ? Poses->GetPose(Id) : INDEX_NONE,
			[Owner = TWeakObjectPtr<AMenyActor>(&Menu), Id](int32 Pose)
			{
				UFigurPositur* Choice = UFigurPositur::Get(Owner.Get());
				return Choice && Choice->Choose(Id, Pose);
			});
		OpenPoses = Page;
		return Show(Page);
	}

	TSharedRef<SWidget> BuildAbilities(AMenyActor& Menu)
	{
		const int32 Figure = GetFigure(Menu);
		UHordeSelection* Selection = UHordeSelection::Get(&Menu);
		const TArray<FName> Ids = GetAbilityIds(Figure);
		const TArray<FMenyEvne> Texts = MenyFigurer::GetAbilities(Selection, Figure);
		TArray<FFilmevne> Abilities;
		for (int32 Index = 0; Index < FMath::Min(Ids.Num(), Texts.Num()); ++Index)
		{
			Abilities.Add({ Ids[Index], Texts[Index].Name, Texts[Index].Text, GetNumbers(Ids[Index], MenyFigurer::GetElement(Selection, Figure)), Texts[Index].bReady });
		}
		return Show(MakeShared<FFilmside>(ReadFigure(Selection, Figure), Abilities));
	}

	TSharedRef<SWidget> BuildStory(AMenyActor& Menu)
	{
		const FSidefigur Figure = ReadFigure(UHordeSelection::Get(&Menu), GetFigure(Menu));
		return Show(MakeShared<FHistorieside>(Figure, FigurTall::GetRuns(&Menu, Figure.Id)));
	}

	TSharedRef<SWidget> BuildBond(AMenyActor& Menu)
	{
		const FSidefigur Figure = ReadFigure(UHordeSelection::Get(&Menu), GetFigure(Menu));
		return Show(MakeShared<FBondside>(Figure, FigurTall::GetRuns(&Menu, Figure.Id)));
	}

	TSharedRef<SWidget> BuildElement(AMenyActor& Menu)
	{
		const int32 Figure = GetFigure(Menu);
		UHordeSelection* Selection = UHordeSelection::Get(&Menu);
		const TArray<EHordeElement> Elements = MenyFigurer::GetElements(Selection, Figure);
		TArray<FElementvalg> Choices;
		for (const EHordeElement Element : Elements) { Choices.Add({ MenyFigurer::GetElementName(Element), MenyFigurer::GetTint(Element), MenyFigurer::GetEffectName(Element), GetEffectText(Element) }); }
		return Show(MakeShared<FElementside>(MenyFigurer::All()[Figure].Name, Choices, Elements.Find(MenyFigurer::GetElement(Selection, Figure)),
			[Owner = TWeakObjectPtr<AMenyActor>(&Menu), Figure, Elements](int32 Index)
			{
				return Owner.IsValid() && MenyFigurer::SetElement(UHordeSelection::Get(Owner.Get()), Figure, Elements[Index]);
			}));
	}

	TSharedRef<SWidget> BuildWeapons(AMenyActor& Menu)
	{
		const int32 Shown = GetFigure(Menu);
		UHordeSelection* Selection = UHordeSelection::Get(&Menu);
		const TArray<FMenyFigur>& Figures = MenyFigurer::All();
		TArray<FStativvaapen> Rack;
		for (int32 Figure = 0; Figure < Figures.Num(); ++Figure)
		{
			for (const FMenyVaapen& Weapon : MenyFigurer::GetWeapons(Selection, Figure))
			{
				FStativvaapen* Known = Rack.FindByPredicate([&Weapon](const FStativvaapen& Each) { return Each.Id == Weapon.Id; });
				if (!Known)
				{
					Known = &Rack.AddDefaulted_GetRef();
					Known->Id = Weapon.Id;
					Known->Name = Weapon.Name;
					Known->Kind = Weapon.Kind;
					Known->Passive = Weapon.Passive;
					Known->Stars = Weapon.Rarity;
					Known->Order = Figure;
				}
				if (Weapon.bSignature)
				{
					Known->Owner = ReadFigure(Selection, Figure).GetShortName();
					Known->Passive = Weapon.Passive;
				}
				if (Figure == Shown)
				{
					Known->bUsable = true;
					Known->bEquipped = Weapon.bEquipped;
				}
			}
		}
		// Teksten har en linje til for signaturen. Her staar de etter hverandre.
		for (FStativvaapen& Weapon : Rack) { Weapon.Passive.ReplaceInline(TEXT("\n"), TEXT(" ")); }
		const TSharedRef<FVaapenside> Page = MakeShared<FVaapenside>(ReadFigure(Selection, Shown).GetShortName(), Rack,
			[Owner = TWeakObjectPtr<AMenyActor>(&Menu), Shown](FName Weapon)
			{
				return Owner.IsValid() && MenyFigurer::EquipWeapon(UHordeSelection::Get(Owner.Get()), Shown, Weapon);
			},
			[Owner = TWeakObjectPtr<AMenyActor>(&Menu)](const FStativvaapen& Weapon)
			{
				if (!Owner.IsValid()) { return; }
				Inspected = Weapon;
				Owner->OpenPage(FigurSider::Inspect);
			});
		// Tilbake fra Inspect staar man paa det samme vaapenet. Ellers begynner man paa det som er i bruk.
		Page->MarkWeapon(Inspected.Id);
		Inspected = FStativvaapen();
		return Show(Page);
	}

	TSharedRef<SWidget> BuildInspect(AMenyActor& Menu)
	{
		const TSharedRef<FVaapensyn> Page = MakeShared<FVaapensyn>(Inspected);
		OpenInspection = Page;
		UVaapenScene::Get(Menu);
		return Show(Page);
	}

	TSharedRef<SWidget> BuildShowcase(AMenyActor& Menu)
	{
		TArray<FSidefigur> Figures;
		for (int32 Index = 0; Index < MenyFigurer::All().Num(); ++Index) { Figures.Add(ReadFigure(UHordeSelection::Get(&Menu), Index)); }
		const TWeakObjectPtr<AMenyActor> Owner(&Menu);
		return Show(MakeShared<FForside>(Figures, GetFigure(Menu),
			[Owner](int32 Index) { if (Owner.IsValid()) { Owner->ShowFigure(Index); } },
			[Owner] { if (Owner.IsValid()) { Owner->OpenPage(FigurSider::PlayStyle); } }));
	}

	TSharedRef<SWidget> BuildPlayStyle(AMenyActor& Menu)
	{
		const int32 Shown = GetFigure(Menu);
		UHordeSelection* Selection = UHordeSelection::Get(&Menu);
		const FSidefigur Figure = ReadFigure(Selection, Shown);
		const TArray<FName> Ids = GetAbilityIds(Shown);
		const TArray<FMenyEvne> Texts = MenyFigurer::GetAbilities(Selection, Shown);
		TArray<FSpilletrinn> Steps = Spillestil::Find(Figure.Id);
		// En ny figur uten egen tekst viser evnene sine i rekkefoelge.
		for (int32 Index = 0; Steps.Num() < Spillestil::NumSteps && Index < FMath::Min(Ids.Num(), Texts.Num()); ++Index) { Steps.Add({ Ids[Index], Texts[Index].Name }); }
		for (FSpilletrinn& Step : Steps)
		{
			const int32 Index = Ids.Find(Step.Ability);
			if (Texts.IsValidIndex(Index) && Texts[Index].Name != Step.Text) { Step.AbilityName = Texts[Index].Name; }
		}
		return Show(MakeShared<FSpillestilside>(Figure, Steps));
	}

	TSharedRef<SWidget> BuildCollection(AMenyActor& Menu)
	{
		TArray<FSidefigur> Figures;
		for (int32 Index = 0; Index < MenyFigurer::All().Num(); ++Index) { Figures.Add(ReadFigure(UHordeSelection::Get(&Menu), Index)); }
		return Show(MakeShared<FSamlingside>(Figures, GetFigure(Menu), [Owner = TWeakObjectPtr<AMenyActor>(&Menu)](int32 Index)
			{
				if (!Owner.IsValid()) { return; }
				// Forsiden ligger over Characters, saa Esc derfra viser figuren der.
				Owner->Back();
				Owner->ShowFigure(Index);
				Owner->OpenPage(FigurSider::Showcase);
			}));
	}

	TArray<FFigurradvalg> GetRow(AMenyActor* Menu)
	{
		TArray<FFigurradvalg> Row = { { FigurSider::Showcase, SideTekst::RowShow, TEXT("Show") }, { FigurSider::Poses, SideTekst::RowPoses, TEXT("Turn") } };
		const TArray<FMenyFigur>& Figures = MenyFigurer::All();
		if (Menu && Figures.IsValidIndex(Menu->GetShownFigure()) && !Figures[Menu->GetShownFigure()].bUndecided)
		{
			Row.Add({ FigurSider::Abilities, SideTekst::RowFilm, TEXT("Play") });
			Row.Add({ FigurSider::Story, SideTekst::RowStory, TEXT("Book") });
			Row.Add({ FigurSider::Bond, SideTekst::RowBond, TEXT("Heart") });
			if (MenyFigurer::GetElements(UHordeSelection::Get(Menu), Menu->GetShownFigure()).Num() > 1) { Row.Add({ FigurSider::Element, SideTekst::Element, TEXT("Wheel") }); }
		}
		Row.Add({ FigurSider::Weapons, SideTekst::Weapons, TEXT("Arc") });
		Row.Add({ FigurSider::Collection, SideTekst::Collection, TEXT("Grid") });
		return Row;
	}

	TSharedRef<SWidget> BuildRow(AMenyActor& Menu)
	{
		// Raden bygges hver gang Characters aapnes, saa her tennes ogsaa rommet.
		URomScene::Get(Menu);
		const TWeakObjectPtr<AMenyActor> Owner(&Menu);
		return SNew(SFigurrad, MakeShared<FFigurrad>([Owner] { return GetRow(Owner.Get()); }, [Owner](FName Page) { if (Owner.IsValid()) { Owner->OpenPage(Page); } }));
	}

	/** Bildet av en side, aapnet fra Characters med figuren framme. */
	FMenyBilde Photo(const TCHAR* Name, FName Page, int32 Figure, float Wait = 2.f)
	{
		return FMenyBilde{ .Id = Name, .Wait = Wait, .Before = [Page, Figure](AMenyActor& Menu)
			{
				if (Menu.GetFlow().GetSide() != EMenyside::Main)
				{
					if (Menu.GetFlow().GetDepth() > 0) { Menu.Back(); }
					return false;
				}
				Menu.Choose(EMenyvalg::Characters);
				Menu.ShowFigure(Figure);
				if (!Page.IsNone()) { Menu.OpenPage(Page); }
				return true;
			} };
	}
}

FSidefigur FigurSider::GetShown(const AMenyActor& Menu) { return ReadFigure(UHordeSelection::Get(&Menu), GetFigure(Menu)); }

TSharedPtr<FVaapensyn> FigurSider::GetInspection() { return OpenInspection.Pin(); }

FName FigurSider::GetHelper(const AMenyActor& Menu, int32 Slot)
{
	const TSharedPtr<FEktePreparespill> Game = OpenPrepare.Pin();
	return Game ? Game->GetHelper(Slot) : FName();
}

static const TMeldt<FMenySide> MeldtPrepare(FMenySide{ .Id = FigurSider::Prepare, .Title = SideTekst::Prepare, .Build = &BuildPrepare,
	.View = [](AMenyActor&) { return FMenyUtsnitt{ FigurSider::PrepareShot, 0.f }; } });
static const TMeldt<FMenySide> MeldtPoses(FMenySide{ .Id = FigurSider::Poses, .Title = SideTekst::Poses, .Build = &BuildPoses,
	.View = [](AMenyActor&)
	{
		FMenyUtsnitt View;
		if (const TSharedPtr<FPositurside> Page = OpenPoses.Pin())
		{
			View.Shot = Page->GetTurning().GetShot();
			View.Shot.Y = Page->GetPlace();
			View.Yaw = Page->GetTurning().GetYaw();
		}
		return View;
	} });
static const TMeldt<FMenySide> MeldtAbilities(FMenySide{ .Id = FigurSider::Abilities, .Title = SideTekst::Abilities, .Build = &BuildAbilities, .View = &LookAway });
static const TMeldt<FMenySide> MeldtStory(FMenySide{ .Id = FigurSider::Story, .Title = SideTekst::RowStory, .Build = &BuildStory, .View = &LookAway });
static const TMeldt<FMenySide> MeldtBond(FMenySide{ .Id = FigurSider::Bond, .Title = SideTekst::RowBond, .Build = &BuildBond, .View = &LookAway });
static const TMeldt<FMenySide> MeldtElement(FMenySide{ .Id = FigurSider::Element, .Title = SideTekst::Element, .Build = &BuildElement, .View = &LookAway });
static const TMeldt<FMenySide> MeldtWeapons(FMenySide{ .Id = FigurSider::Weapons, .Title = SideTekst::Weapons, .Build = &BuildWeapons, .View = &LookAway });
static const TMeldt<FMenySide> MeldtCollection(FMenySide{ .Id = FigurSider::Collection, .Title = SideTekst::Collection, .Build = &BuildCollection, .View = &LookAway });
static const TMeldt<FMenySide> MeldtShowcase(FMenySide{ .Id = FigurSider::Showcase, .Title = SideTekst::RowShow, .Build = &BuildShowcase, .View = &LookAway });
static const TMeldt<FMenySide> MeldtPlayStyle(FMenySide{ .Id = FigurSider::PlayStyle, .Title = SideTekst::PlayStyle, .Build = &BuildPlayStyle, .View = &LookAway });
static const TMeldt<FMenySide> MeldtInspect(FMenySide{ .Id = FigurSider::Inspect, .Title = SideTekst::Inspect, .Build = &BuildInspect,
	.View = [](AMenyActor&)
	{
		const TSharedPtr<FVaapensyn> Page = OpenInspection.Pin();
		return FMenyUtsnitt{ FVector(Page ? Page->GetDistance() : FVaapensyn::FarAway, 0.0, UVaapenScene::Height), 0.f };
	} });
static const TMeldt<FMenyTillegg> MeldtRow(FMenyTillegg{ .Id = TEXT("figure-row"), .Side = EMenyside::Characters, .Build = &BuildRow });

static const TMeldt<FMenyBilde> PhotoRow(Photo(TEXT("22_figure_row"), FName(), 0));
static const TMeldt<FMenyBilde> PhotoPoses(Photo(TEXT("22_poses"), FigurSider::Poses, 0, 3.f));
static const TMeldt<FMenyBilde> PhotoAbilities(Photo(TEXT("22_abilities"), FigurSider::Abilities, 0, 1.1f));
static const TMeldt<FMenyBilde> PhotoStory(Photo(TEXT("22_story"), FigurSider::Story, 2));
static const TMeldt<FMenyBilde> PhotoBond(Photo(TEXT("22_bond"), FigurSider::Bond, 1));
static const TMeldt<FMenyBilde> PhotoElement(Photo(TEXT("22_element"), FigurSider::Element, 0));
static const TMeldt<FMenyBilde> PhotoWeapons(Photo(TEXT("22_weapons"), FigurSider::Weapons, 0));
static const TMeldt<FMenyBilde> PhotoCollection(Photo(TEXT("22_collection"), FigurSider::Collection, 0));
static const TMeldt<FMenyBilde> PhotoRoomFire(Photo(TEXT("24_room_aurora"), FName(), 0, 3.f));
static const TMeldt<FMenyBilde> PhotoRoomSound(Photo(TEXT("24_room_lyric"), FName(), 1, 3.f));
static const TMeldt<FMenyBilde> PhotoRoomBloom(Photo(TEXT("24_room_juniper"), FName(), 2, 3.f));
static const TMeldt<FMenyBilde> PhotoShowcase(Photo(TEXT("24_showcase"), FigurSider::Showcase, 1));
static const TMeldt<FMenyBilde> PhotoPlayStyle(Photo(TEXT("24_playstyle"), FigurSider::PlayStyle, 0));
/** Kameraet skal rekke fram til vaapenet. */
static FMenyBilde InspectPhoto(const TCHAR* Name, const TCHAR* Weapon, int32 Figure)
{
	FMenyBilde Taken = Photo(Name, FigurSider::Inspect, Figure, 3.5f);
	Taken.Before = [Open = Taken.Before, Weapon](AMenyActor& Menu)
	{
		const FHordeWeapon* Known = UHordeRoster::Get().FindWeapon(FName(Weapon));
		Inspected = FStativvaapen();
		Inspected.Id = FName(Weapon);
		Inspected.Name = Known ? Known->Name : FString();
		Inspected.Stars = Known ? Known->Rarity : 5;
		return Open(Menu);
	};
	return Taken;
}
static const TMeldt<FMenyBilde> PhotoInspectGuitar(InspectPhoto(TEXT("24_inspect_heartbreaker"), TEXT("heartbreaker"), 1));
static const TMeldt<FMenyBilde> PhotoInspectSword(InspectPhoto(TEXT("24_inspect_first_light"), TEXT("first-light"), 0));
static const TMeldt<FMenyBilde> PhotoPrepare(FMenyBilde{ .Id = TEXT("23_prepare"), .Wait = 4.f, .Before = [](AMenyActor& Menu)
	{
		if (Menu.GetFlow().GetSide() != EMenyside::Main)
		{
			if (Menu.GetFlow().GetDepth() > 0) { Menu.Back(); }
			return false;
		}
		// Hele laget skal vaere med paa bildet.
		if (UHordeSelection* Selection = UHordeSelection::Get(&Menu))
		{
			for (const TCHAR* Id : { TEXT("lyric"), TEXT("juniper") }) { if (!Selection->GetHelpers().Contains(FName(Id))) { Selection->ToggleHelper(FName(Id)); } }
		}
		Menu.OpenPage(FigurSider::Prepare);
		return true;
	} });
