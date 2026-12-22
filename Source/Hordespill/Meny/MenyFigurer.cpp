#include "MenyFigurer.h"

#include "../HordeRoster.h"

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
		const TCHAR* WeaponKind;
		TArray<FAbilityText> Abilities;
	};

	const TArray<FFigureText>& GetTexts()
	{
		// Sett bReady naar evnen virker i spillet.
		static const TArray<FFigureText> Texts = {
			{ TEXT("aurora"), TEXT("Set the whole field ablaze."), TEXT(""), {
				{ TEXT("Fireball"), TEXT("Fireball"), TEXT("Hurls fire at the nearest enemy."), true },
				{ TEXT("FireTrail"), TEXT("Fire Trail"), TEXT("Leaves burning ground behind her."), false },
				{ TEXT("Explosion"), TEXT("Explosion"), TEXT("Blasts everything around her."), false } } },
			{ TEXT("lyric"), TEXT("Play on the beat."), TEXT("guitar axe"), {
				{ TEXT("PowerChord"), TEXT("Power Chord"), TEXT("A ring of sound bursts out on every beat."), false },
				{ TEXT("Drop"), TEXT("Drop"), TEXT("Hit the beat to build a chain of stronger rings."), false },
				{ TEXT("Encore"), TEXT("Encore"), TEXT("Replays the latest rings all at once."), false } } },
			{ TEXT("juniper"), TEXT("Grow a garden, then reap it."), TEXT("scythe"), {
				{ TEXT("Reap"), TEXT("Reap"), TEXT("Wide sweeps turn the slain into flowers."), false },
				{ TEXT("Overgrowth"), TEXT("Overgrowth"), TEXT("The garden spreads and holds enemies in place."), false },
				{ TEXT("Harvest"), TEXT("Harvest"), TEXT("Every flower explodes in a chain reaction."), false } } },
		};
		return Texts;
	}

	TArray<FMenyFigur> Build()
	{
		TArray<FMenyFigur> List;
		for (const FHordeCharacter& Character : UHordeRoster::Get().GetCharacters())
		{
			FMenyFigur& Figure = List.AddDefaulted_GetRef();
			Figure.Id = Character.Id;
			Figure.Name = Character.Name;
			Figure.Weapon = Character.Weapon.Name;
			Figure.bPlayable = UHordeRoster::IsPlayable(Character);
			if (UHordeRoster::HasWeaponModel(Character)) { Figure.WeaponMesh = Character.Weapon.Model; }
			switch (Character.Element)
			{
			case EHordeElement::Sound: Figure.Element = TEXT("Sound"); Figure.Tint = FLinearColor(FColor(0xFF, 0x7E, 0xBE)); break;
			case EHordeElement::Bloom: Figure.Element = TEXT("Bloom"); Figure.Tint = FLinearColor(FColor(0x9B, 0xE3, 0x86)); break;
			default: Figure.Element = TEXT("Fire"); Figure.Tint = FLinearColor(FColor(0xFF, 0x96, 0x55)); break;
			}
			const FFigureText* Words = GetTexts().FindByPredicate([&Character](const FFigureText& Entry) { return Character.Id == Entry.Id; });
			if (!Words)
			{
				// En ny figur vises med navnene fra listen til teksten er skrevet.
				for (const FName& Ability : Character.Abilities) { Figure.Abilities.Add({ FName::NameToDisplayString(Ability.ToString(), false), FString(), Figure.bPlayable }); }
				continue;
			}
			Figure.Tagline = Words->Tagline;
			if (!Figure.Weapon.IsEmpty() && *Words->WeaponKind) { Figure.Weapon += FString(TEXT(", ")) + Words->WeaponKind; }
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
