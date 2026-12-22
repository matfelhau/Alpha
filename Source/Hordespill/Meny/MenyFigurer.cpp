#include "MenyFigurer.h"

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
		static const TArray<FFigureText> Texts = {
			{ TEXT("aurora"), TEXT("Set the whole field ablaze."), {
				{ TEXT("Fireball"), TEXT("Fireball"), TEXT("Hurls fire at the nearest enemy."), true },
				{ TEXT("FireTrail"), TEXT("Fire Trail"), TEXT("Leaves burning ground behind her."), false },
				{ TEXT("Explosion"), TEXT("Explosion"), TEXT("Blasts everything around her."), false } } },
			{ TEXT("lyric"), TEXT("Play on the beat."), {
				{ TEXT("PowerChord"), TEXT("Power Chord"), TEXT("A ring of sound bursts out on every beat."), false },
				{ TEXT("Drop"), TEXT("Drop"), TEXT("Hit the beat to build a chain of stronger rings."), false },
				{ TEXT("Encore"), TEXT("Encore"), TEXT("Replays the latest rings all at once."), false } } },
			{ TEXT("juniper"), TEXT("Grow a garden, then reap it."), {
				{ TEXT("Reap"), TEXT("Reap"), TEXT("Wide sweeps turn the slain into flowers."), false },
				{ TEXT("Overgrowth"), TEXT("Overgrowth"), TEXT("The garden spreads and holds enemies in place."), false },
				{ TEXT("Harvest"), TEXT("Harvest"), TEXT("Every flower explodes in a chain reaction."), false } } },
		};
		return Texts;
	}

	FString GetWeaponKind(const FString& Name)
	{
		if (Name == TEXT("Heartbreaker")) { return TEXT("Guitar axe"); }
		if (Name == TEXT("Last Harvest")) { return TEXT("Scythe"); }
		return FString();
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
			if (UHordeRoster::HasWeaponModel(Character)) { Figure.WeaponMesh = Character.Weapon.Model; }
			const FFigureText* Words = GetTexts().FindByPredicate([&Character](const FFigureText& Entry) { return Character.Id == Entry.Id; });
			if (!Words)
			{
				// En ny figur vises med navnene fra listen til teksten er skrevet.
				for (const FName& Ability : Character.Abilities) { Figure.Abilities.Add({ FName::NameToDisplayString(Ability.ToString(), false), FString(), Figure.bPlayable }); }
				continue;
			}
			Figure.Tagline = Words->Tagline;
			for (const FAbilityText& Ability : Words->Abilities) { Figure.Abilities.Add({ Ability.Name, Ability.Text, Ability.bReady }); }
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

FString MenyFigurer::GetElementName(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Sound: return TEXT("Sound");
	case EHordeElement::Bloom: return TEXT("Bloom");
	default: return TEXT("Fire");
	}
}

FLinearColor MenyFigurer::GetTint(EHordeElement Element)
{
	switch (Element)
	{
	case EHordeElement::Sound: return FLinearColor(FColor(0xFF, 0x7E, 0xBE));
	case EHordeElement::Bloom: return FLinearColor(FColor(0x9B, 0xE3, 0x86));
	default: return FLinearColor(FColor(0xFF, 0x96, 0x55));
	}
}

// Figurlisten har ett fast element og ett fast vaapen. Valgene kobles til UHordeSelection her naar den kan bytte dem.

EHordeElement MenyFigurer::GetElement(const UObject* WorldContext, int32 Figure)
{
	const FHordeCharacter* Character = FindCharacter(Figure);
	return Character ? Character->Element : EHordeElement::Fire;
}

TArray<EHordeElement> MenyFigurer::GetElements(const UObject* WorldContext, int32 Figure)
{
	return { GetElement(WorldContext, Figure) };
}

bool MenyFigurer::SetElement(const UObject* WorldContext, int32 Figure, EHordeElement Element)
{
	return FindCharacter(Figure) && GetElement(WorldContext, Figure) == Element;
}

TArray<FMenyVaapen> MenyFigurer::GetWeapons(const UObject* WorldContext, int32 Figure)
{
	TArray<FMenyVaapen> Weapons;
	const FHordeCharacter* Character = FindCharacter(Figure);
	if (Character && !Character->Weapon.Name.IsEmpty())
	{
		Weapons.Add({ FName(*Character->Weapon.Name), Character->Weapon.Name, GetWeaponKind(Character->Weapon.Name), true });
	}
	return Weapons;
}

bool MenyFigurer::EquipWeapon(const UObject* WorldContext, int32 Figure, FName Weapon)
{
	return GetWeapons(WorldContext, Figure).ContainsByPredicate([Weapon](const FMenyVaapen& Entry) { return Entry.Id == Weapon && Entry.bEquipped; });
}
