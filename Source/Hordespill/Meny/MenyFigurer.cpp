#include "MenyFigurer.h"
#include "../GameText.h"
#include "../Weapons/WeaponSim.h"

namespace
{
	struct FAbilityText
	{
		const TCHAR* Id;
		const TCHAR* Name;
		const TCHAR* Text;
		bool bReady;
	};

	struct FFigureText
	{
		const TCHAR* Id;
		const TCHAR* Tagline;
		TArray<FAbilityText> Abilities;
	};

	const TArray<FFigureText>& GetTexts()
	{
		// Sett bReady naar evnen virker i spillet.
		const FAbilityText Borrowed = { TEXT("Fireball"), TEXT("Fireball"), TEXT("Hurls fire at the nearest enemy."), true };
		static const TArray<FFigureText> Texts = {
			{ TEXT("aurora"), TEXT("Many elements, one will."), {
				{ TEXT("RadiantArc"), TEXT("Radiant Arc"), TEXT("Sweeps an arc of her element through nearby enemies. Every third sweep is wider and stronger."), true },
				{ TEXT("Trail"), TEXT("{Element} Trail"), TEXT("Leaves a trail of her element behind her."), true },
				{ TEXT("Burst"), TEXT("{Element} Burst"), TEXT("Her element bursts out in every direction. Hits harder on enemies it already marks."), true } } },
			{ TEXT("lyric"), TEXT("Play on the beat."), {
				{ TEXT("PowerChord"), TEXT("Power Chord"), TEXT("A ring of sound bursts from her on every beat."), true },
				{ TEXT("Drop"), TEXT("Drop"), TEXT("Hit the beat to build a chain. Every hit makes her rings stronger."), true },
				{ TEXT("Encore"), TEXT("Encore"), TEXT("Replays her latest rings all at once."), true } } },
			{ TEXT("juniper"), TEXT("Grow a garden, then reap it."), {
				{ TEXT("Reap"), TEXT("Reap"), TEXT("Sweeps a wide crescent of Bloom. Enemies it kills turn into flowers."), true },
				{ TEXT("Overgrowth"), TEXT("Overgrowth"), TEXT("Her garden spreads and roots enemies in place."), true },
				{ TEXT("Harvest"), TEXT("Harvest"), TEXT("Every flower explodes in a chain reaction."), true } } },
			{ TEXT("tamsin"), TEXT("A spark in the ashes."), {
				{ TEXT("FlareKick"), TEXT("Flare Kick"), TEXT("Kicks out an arc of fire through enemies in front of her."), true },
				{ TEXT("WildfireDash"), TEXT("Wildfire Dash"), TEXT("Dashes through the horde and sets everything she passes on fire."), true },
				{ TEXT("Flashpoint"), TEXT("Flashpoint"), TEXT("Every Burning enemy explodes. More fires, bigger blast."), true } } },
			{ TEXT("clementine"), TEXT("Sunlight follows her."), {
				{ TEXT("PetalRing"), TEXT("Petal Ring"), TEXT("Petals circle outward. Enemies they defeat turn into flowers."), true },
				{ TEXT("SafeGarden"), TEXT("Safe Garden"), TEXT("Grows a garden that heals her and roots enemies at its edge."), true },
				{ TEXT("GoldenHour"), TEXT("Golden Hour"), TEXT("Every flower joins a golden storm that sweeps through the horde."), true } } },
			{ TEXT("isolde"), TEXT("Calm as the first snow."), {
				{ TEXT("Drizzle"), TEXT("Drizzle"), TEXT("Rain falls on nearby enemies and leaves puddles where she walks."), true },
				{ TEXT("Stillwater"), TEXT("Stillwater"), TEXT("Close a ring of puddles to turn it into a lake that slows everyone inside."), true },
				{ TEXT("FirstFrost"), TEXT("First Frost"), TEXT("Every Soaked enemy freezes and shatters."), true } } },
			{ TEXT("sable"), TEXT("Never seen, always near."), {
				{ TEXT("Nightfall"), TEXT("Nightfall"), TEXT("Dark petals spread in front of her. Part of the damage echoes two seconds later."), true },
				{ TEXT("BorrowedTime"), TEXT("Borrowed Time"), TEXT("For five seconds, her damage is saved instead of dealt, and doubles."), true },
				{ TEXT("Midnight"), TEXT("Midnight"), TEXT("All saved damage lands at once."), true } } },
			{ TEXT("odette"), TEXT("Every line leaves a mark."), {
				{ TEXT("LongStroke"), TEXT("Long Stroke"), TEXT("Paints a wide stroke of ink in front of her. Enemies it touches become Inked."), true },
				{ TEXT("SecondDraft"), TEXT("Second Draft"), TEXT("An ink double lures the horde, then bursts and marks everyone nearby."), true },
				{ TEXT("FinalPage"), TEXT("Final Page"), TEXT("Every Inked enemy freezes into a drawing. One red line strikes them all out."), true } } },
			// Tekstene er forslag. Evnene er ikke bestemt, og angrepet er laant.
			{ TEXT("luna"), TEXT("Never stands still."), { Borrowed } },
			{ TEXT("vesper"), TEXT("Everything falls, given time."), { Borrowed } },
		};
		return Texts;
	}

	FString GetWeaponKind(EHordeHold Hold)
	{
		switch (Hold)
		{
		case EHordeHold::Guitar: return TEXT("Axe Guitar");
		case EHordeHold::Pole: return TEXT("Scythe");
		case EHordeHold::Staff: return TEXT("Staff");
		case EHordeHold::TwinBlades: return TEXT("Twin Sabres");
		case EHordeHold::Fan: return TEXT("War Fan");
		case EHordeHold::Parasol: return TEXT("Parasol");
		case EHordeHold::Quill: return TEXT("Quill");
		default: return TEXT("Sword");
		}
	}

	const FHordeCharacter* FindCharacter(int32 Figure)
	{
		const TArray<FMenyFigur>& Figures = MenyFigurer::All();
		return Figures.IsValidIndex(Figure) ? UHordeRoster::Get().Find(Figures[Figure].Id) : nullptr;
	}

	TArray<FMenyFigur> Build()
	{
		TArray<FMenyFigur> List;
		for (const FHordeCharacter& Character : UHordeRoster::Get().GetCharacters())
		{
			FMenyFigur& Figure = List.AddDefaulted_GetRef();
			Figure.Id = Character.Id;
			Figure.Name = Character.Name;
			Figure.bPlayable = UHordeRoster::IsPlayable(Character);
			Figure.bUndecided = Character.bUndecided;
			const FFigureText* Words = GetTexts().FindByPredicate([&Character](const FFigureText& Entry) { return Character.Id == Entry.Id; });
			if (!Words)
			{
				// En ny figur vises med navnene fra listen til teksten er skrevet.
				for (const FName& Ability : Character.Abilities) { Figure.Abilities.Add({ FName::NameToDisplayString(Ability.ToString(), false), FString(), Figure.bPlayable, Ability }); }
				continue;
			}
			Figure.Tagline = Words->Tagline;
			for (const FAbilityText& Ability : Words->Abilities) { Figure.Abilities.Add({ Ability.Name, Ability.Text, Ability.bReady, Ability.Id }); }
		}
		if (List.Num() == 0) { List.AddDefaulted(); }
		return List;
	}
}

const TArray<FMenyFigur>& MenyFigurer::All()
{
	static const TArray<FMenyFigur> List = Build();
	return List;
}

int32 MenyFigurer::GetSelected(const UObject* WorldContext)
{
	const UHordeSelection* Selection = UHordeSelection::Get(WorldContext);
	const FName Id = Selection ? Selection->GetSelected().Id : NAME_None;
	const int32 Index = All().IndexOfByPredicate([Id](const FMenyFigur& Figure) { return Figure.Id == Id; });
	return FMath::Max(Index, 0);
}

int32 MenyFigurer::GetCover()
{
	const FHordeCharacter* Character = UHordeRoster::Get().Find(UHordeRoster::Get().GetCover());
	if (!Character || !UHordeRoster::HasModel(*Character)) { return INDEX_NONE; }
	return All().IndexOfByPredicate([Character](const FMenyFigur& Figure) { return Figure.Id == Character->Id; });
}

FString MenyFigurer::GetElementName(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Sound: return TEXT("Sound");
	case EHordeElement::Bloom: return TEXT("Bloom");
	case EHordeElement::Water: return TEXT("Water");
	case EHordeElement::Time: return TEXT("Time");
	case EHordeElement::Gravity: return TEXT("Gravity");
	case EHordeElement::Magnetism: return TEXT("Magnetism");
	case EHordeElement::Ink: return TEXT("Ink");
	default: return TEXT("Fire");
	}
}

const TCHAR* MenyFigurer::GetEffectName(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Sound: return GameText::Resonance;
	case EHordeElement::Bloom: return GameText::Rooted;
	case EHordeElement::Water: return GameText::Soaked;
	case EHordeElement::Time: return GameText::Echo;
	case EHordeElement::Gravity: return GameText::Crushed;
	case EHordeElement::Magnetism: return GameText::Magnetized;
	case EHordeElement::Ink: return GameText::Inked;
	default: return GameText::Burning;
	}
}

FLinearColor MenyFigurer::GetTint(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Sound: return FLinearColor(FColor(0xFF, 0x7E, 0xBE));
	case EHordeElement::Bloom: return FLinearColor(FColor(0x9B, 0xE3, 0x86));
	case EHordeElement::Water: return FLinearColor(FColor(0x6F, 0xC8, 0xFF));
	case EHordeElement::Time: return FLinearColor(FColor(0xBB, 0x9A, 0xFF));
	case EHordeElement::Gravity: return FLinearColor(FColor(0x8C, 0x7B, 0xD9));
	case EHordeElement::Magnetism: return FLinearColor(FColor(0x62, 0xE3, 0xCF));
	case EHordeElement::Ink: return FLinearColor(FColor(0xF0, 0x5A, 0x66));
	default: return FLinearColor(FColor(0xFF, 0x96, 0x55));
	}
}

EHordeElement MenyFigurer::GetElement(UHordeSelection* Selection, int32 Figure)
{
	const FHordeCharacter* Character = FindCharacter(Figure);
	if (!Character) { return EHordeElement::Fire; }
	return Selection ? Selection->GetElement(Character->Id) : Character->Element;
}

TArray<EHordeElement> MenyFigurer::GetElements(UHordeSelection* Selection, int32 Figure)
{
	const FHordeCharacter* Character = FindCharacter(Figure);
	if (!Character) { return {}; }
	return Selection ? Selection->GetElementsFor(Character->Id) : TArray<EHordeElement>{ Character->Element };
}

bool MenyFigurer::SetElement(UHordeSelection* Selection, int32 Figure, EHordeElement Element)
{
	const FHordeCharacter* Character = FindCharacter(Figure);
	return Character && Selection && Selection->SetElement(Character->Id, Element);
}

FString MenyFigurer::GetAbilityName(FName Id)
{
	const FString Wanted = Id.ToString();
	for (const FFigureText& Figure : GetTexts())
	{
		for (const FAbilityText& Ability : Figure.Abilities)
		{
			if (Wanted == Ability.Id) { return FString(Ability.Name).Replace(TEXT("{Element} "), TEXT("")); }
		}
	}
	return FString();
}

TArray<FMenyEvne> MenyFigurer::GetAbilities(UHordeSelection* Selection, int32 Figure)
{
	if (!All().IsValidIndex(Figure)) { return {}; }
	TArray<FMenyEvne> Abilities = All()[Figure].Abilities;
	const FString Element = GetElementName(GetElement(Selection, Figure));
	for (FMenyEvne& Ability : Abilities) { Ability.Name.ReplaceInline(TEXT("{Element}"), *Element); }
	return Abilities;
}

FString MenyFigurer::GetAbilityName(UHordeSelection* Selection, FName Ability)
{
	const TArray<FMenyEvne> Abilities = GetAbilities(Selection, GetSelected(Selection));
	const FMenyEvne* Found = Abilities.FindByPredicate([Ability](const FMenyEvne& Entry) { return Entry.Id == Ability; });
	return Found ? Found->Name : FString();
}

TArray<FMenyVaapen> MenyFigurer::GetWeapons(UHordeSelection* Selection, int32 Figure)
{
	TArray<FMenyVaapen> List;
	const FHordeCharacter* Character = FindCharacter(Figure);
	if (!Character) { return List; }
	const FHordeWeapon* InHand = Selection ? Selection->GetWeapon(Character->Id) : UHordeRoster::Get().FindWeapon(Character->DefaultWeapon);
	TArray<const FHordeWeapon*> Usable;
	if (Selection) { Usable = Selection->GetWeaponsFor(Character->Id); }
	else if (InHand) { Usable.Add(InHand); }
	for (const FHordeWeapon* Weapon : Usable)
	{
		FMenyVaapen& Entry = List.AddDefaulted_GetRef();
		Entry.Id = Weapon->Id;
		Entry.Name = Weapon->Name;
		Entry.Kind = GetWeaponKind(Weapon->Hold);
		Entry.bEquipped = Weapon == InHand;
		Entry.Passive = WeaponRules::GetText(WeaponRules::GetEffect(Weapon->Id));
		Entry.Rarity = Weapon->Rarity;
		Entry.bSignature = Weapon->SignatureOf == Character->Id;
		const FString Extra = Entry.bSignature ? WeaponRules::GetSignatureText(WeaponRules::GetEffect(Weapon->Id), Character->Name) : FString();
		if (!Extra.IsEmpty()) { Entry.Passive += TEXT("\n") + Extra; }
		Entry.Stats = Selection ? Selection->GetWeaponStats(Character->Id, Weapon->Id) : Weapon->Stats;
		if (UHordeRoster::HasWeaponModel(*Weapon)) { Entry.Model = Weapon->Model; }
	}
	return List;
}

FMenyVaapen MenyFigurer::GetEquipped(UHordeSelection* Selection, int32 Figure)
{
	const TArray<FMenyVaapen> Weapons = GetWeapons(Selection, Figure);
	const FMenyVaapen* Equipped = Weapons.FindByPredicate([](const FMenyVaapen& Weapon) { return Weapon.bEquipped; });
	return Equipped ? *Equipped : FMenyVaapen();
}

bool MenyFigurer::EquipWeapon(UHordeSelection* Selection, int32 Figure, FName Weapon)
{
	// Et ukjent vaapen ville ellers tatt vaapenet ut av haanden.
	const bool bUsable = GetWeapons(Selection, Figure).ContainsByPredicate([Weapon](const FMenyVaapen& Entry) { return Entry.Id == Weapon; });
	return Selection && bUsable && Selection->EquipWeapon(MenyFigurer::All()[Figure].Id, Weapon);
}
