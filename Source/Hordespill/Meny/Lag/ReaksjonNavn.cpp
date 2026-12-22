#include "ReaksjonNavn.h"

#include "../../GameText.h"

float FReaksjonsnavn::GetShown() const
{
	return FMath::Clamp((FReaksjonsliste::Life - Idle) / FReaksjonsliste::FadeSeconds, 0.f, 1.f);
}

float FReaksjonsnavn::GetSize() const
{
	return FMath::Min(1.f + 0.36f * FMath::Log2(static_cast<float>(FMath::Max(1, Count))), FReaksjonsliste::MaxSize);
}

FReaksjonsnavn& FReaksjonsliste::MakeRoom()
{
	if (Names.Num() < MaxShown) { return Names.AddDefaulted_GetRef(); }
	FReaksjonsnavn* Oldest = &Names[0];
	for (FReaksjonsnavn& Name : Names)
	{
		if (Name.Idle > Oldest->Idle) { Oldest = &Name; }
	}
	*Oldest = FReaksjonsnavn();
	return *Oldest;
}

void FReaksjonsliste::Add(TConstArrayView<FHordeReactionEvent> Events)
{
	for (const FHordeReactionEvent& Event : Events)
	{
		if (Event.Reaction == EHordeReaction::None) { continue; }
		FReaksjonsnavn* Joined = nullptr;
		for (FReaksjonsnavn& Name : Names)
		{
			if (Name.Reaction != Event.Reaction || Name.Idle > JoinSeconds || Name.Age > MaxJoinAge) { continue; }
			const FVector2f Middle = Name.Sum * (1.f / static_cast<float>(Name.Count));
			if (FVector2f::DistSquared(Middle, Event.Position) > JoinRadius * JoinRadius) { continue; }
			Joined = &Name;
			break;
		}
		if (!Joined)
		{
			Joined = &MakeRoom();
			Joined->Reaction = Event.Reaction;
			Joined->Position = Event.Position;
		}
		Joined->Sum += Event.Position;
		++Joined->Count;
		Joined->Idle = 0.f;
	}
}

void FReaksjonsliste::Step(float DeltaSeconds)
{
	const float Glide = 1.f - FMath::Exp(-10.f * DeltaSeconds);
	for (int32 Index = Names.Num() - 1; Index >= 0; --Index)
	{
		FReaksjonsnavn& Name = Names[Index];
		Name.Age += DeltaSeconds;
		Name.Idle += DeltaSeconds;
		Name.Position += (Name.Sum * (1.f / static_cast<float>(Name.Count)) - Name.Position) * Glide;
		if (Name.Idle >= Life) { Names.RemoveAt(Index, EAllowShrinking::No); }
	}
}

const TCHAR* ReaksjonText::GetName(EHordeReaction Reaction)
{
	switch (Reaction)
	{
	case EHordeReaction::Wildfire: return GameText::Wildfire;
	case EHordeReaction::Steam: return GameText::Steam;
	default: return TEXT("");
	}
}

FColor ReaksjonText::GetTint(EHordeReaction Reaction)
{
	switch (Reaction)
	{
	case EHordeReaction::Wildfire: return FColor(0xFF, 0x9A, 0x3D);
	case EHordeReaction::Steam: return FColor(0xD6, 0xF1, 0xFF);
	default: return FColor(0xFF, 0xFF, 0xFF);
	}
}
