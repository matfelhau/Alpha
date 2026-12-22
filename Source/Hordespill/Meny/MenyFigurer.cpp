#include "MenyFigurer.h"

namespace
{
	int32 Selected = 0;

	TArray<FMenyFigur> Build()
	{
		TArray<FMenyFigur> List;
		FMenyFigur& Aurora = List.AddDefaulted_GetRef();
		Aurora.Id = TEXT("aurora");
		Aurora.Name = TEXT("Aurora");
		Aurora.Element = TEXT("Fire");
			Aurora.Tagline = TEXT("Set the whole field ablaze.");
		Aurora.Tint = FLinearColor(FColor(0xFF, 0x8A, 0x45));
		Aurora.bPlayable = true;
		Aurora.Abilities = {
			{ TEXT("Fireball"), TEXT("Hurls fire at the nearest enemy on her own."), true },
			{ TEXT("Fire Trail"), TEXT("Leaves burning ground behind her."), false },
			{ TEXT("Explosion"), TEXT("Blasts everything around her."), false },
		};

		FMenyFigur& Lyric = List.AddDefaulted_GetRef();
		Lyric.Id = TEXT("lyric");
		Lyric.Name = TEXT("Lyric Valentine");
		Lyric.Element = TEXT("Sound");
		Lyric.Weapon = TEXT("Heartbreaker, guitar axe");
		Lyric.Tagline = TEXT("Play on the beat.");
		Lyric.Tint = FLinearColor(FColor(0xFF, 0x6F, 0xB5));
		Lyric.WeaponMesh = TEXT("/Game/Figur/Vaapen/Heartbreaker");
		Lyric.Abilities = {
			{ TEXT("Power Chord"), TEXT("A ring of sound bursts out on every beat."), false },
			{ TEXT("Drop"), TEXT("Hit the beat to build a chain of stronger rings."), false },
			{ TEXT("Encore"), TEXT("Replays the latest rings all at once."), false },
		};

		FMenyFigur& Juniper = List.AddDefaulted_GetRef();
		Juniper.Id = TEXT("juniper");
		Juniper.Name = TEXT("Juniper Vale");
		Juniper.Element = TEXT("Bloom");
		Juniper.Weapon = TEXT("Last Harvest, scythe");
		Juniper.Tagline = TEXT("Grow a garden, then reap it.");
		Juniper.Tint = FLinearColor(FColor(0x8E, 0xDB, 0x7A));
		Juniper.WeaponMesh = TEXT("/Game/Figur/Vaapen/LastHarvest");
		Juniper.Abilities = {
			{ TEXT("Reap"), TEXT("Wide sweeps that turn the slain into flowers."), false },
			{ TEXT("Overgrowth"), TEXT("The garden spreads and holds enemies in place."), false },
			{ TEXT("Harvest"), TEXT("Every flower explodes in a chain reaction."), false },
		};
		return List;
	}
}

const TArray<FMenyFigur>& MenyFigurer::All()
{
	static const TArray<FMenyFigur> List = Build();
	return List;
}

int32 MenyFigurer::GetSelected()
{
	return Selected;
}

bool MenyFigurer::Select(int32 Index)
{
	if (!All().IsValidIndex(Index) || !All()[Index].bPlayable) { return false; }
	Selected = Index;
	return true;
}
