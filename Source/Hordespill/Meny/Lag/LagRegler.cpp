#include "LagRegler.h"

// --- Rekken ---

void FDrapsrekke::Update(float RunTime, int32 Kills)
{
	if (RunTime < Now || Kills < LastKills) { *this = FDrapsrekke(); }
	Now = RunTime;
	const int32 New = Kills - LastKills;
	LastKills = Kills;
	// Foerst, saa et drap etter en lang pause begynner paa nytt.
	if (Count > 0 && Now - LastKill > Window)
	{
		Ended = Count;
		EndTime = Now;
		Count = 0;
	}
	if (New <= 0) { return; }
	Count += New;
	LastKill = Now;
	Best = FMath::Max(Best, Count);
}

float FDrapsrekke::GetShown() const
{
	if (Count > 0) { return Count >= MinShown ? 1.f : 0.f; }
	return Ended >= MinShown ? FMath::Clamp(1.f - (Now - EndTime) / FadeSeconds, 0.f, 1.f) : 0.f;
}

// --- Nedtellingen ---

void FNedtelling::Update(float DeltaSeconds, bool bWanted, bool bHeld, bool bPaused, bool bInRun, float RunTime)
{
	if (!bWanted || !bInRun)
	{
		Left = 0.f;
		bWasHeld = false;
		bHolding = false;
		return;
	}
	if (bHeld)
	{
		// Aapnes pausen midt i kortvalget, er det kortene som lukkes til slutt.
		if (!bHolding) { HeldAt = RunTime; }
		bHolding = true;
		bWasHeld = bPaused;
		Left = 0.f;
		return;
	}
	bHolding = false;
	if (bWasHeld)
	{
		bWasHeld = false;
		Left = RunTime >= HeldAt ? Steps * StepSeconds : 0.f;
		return;
	}
	Left = FMath::Max(0.f, Left - DeltaSeconds);
}

// --- Plukklisten ---

float FPlukkrad::GetShown() const
{
	return FMath::Min(FMath::Clamp(Age / 0.12f, 0.f, 1.f), FMath::Clamp(1.f - Leaving / FPlukkliste::FadeSeconds, 0.f, 1.f));
}

void FPlukkliste::Add(EPlukk Kind, int32 Amount)
{
	for (FPlukkrad& Row : Rows)
	{
		if (Row.Kind != Kind || Row.Leaving > 0.f) { continue; }
		Row.Amount += Amount;
		Row.Idle = 0.f;
		return;
	}
	if (Rows.Num() >= MaxRows) { Rows.RemoveAt(0); }
	FPlukkrad& Row = Rows.AddDefaulted_GetRef();
	Row.Kind = Kind;
	Row.Amount = Amount;
}

void FPlukkliste::Step(float DeltaSeconds)
{
	for (int32 Index = Rows.Num() - 1; Index >= 0; --Index)
	{
		FPlukkrad& Row = Rows[Index];
		Row.Age += DeltaSeconds;
		Row.Idle += DeltaSeconds;
		if (Row.Leaving > 0.f || Row.Idle > IdleSeconds || Row.Age > MaxSeconds) { Row.Leaving += DeltaSeconds; }
		if (Row.Leaving >= FadeSeconds) { Rows.RemoveAt(Index); }
	}
}

// --- Kartet ---

void FHordeKart::Begin(const FVector2f& InCenter, float Yaw)
{
	for (float& Count : Counts) { Count = 0.f; }
	Center = InCenter;
	Forward = FVector2f(FMath::Cos(Yaw), FMath::Sin(Yaw));
	Right = FVector2f(-Forward.Y, Forward.X);
}

FVector2f FHordeKart::ToMap(const FVector2f& Where) const
{
	const FVector2f Off = (Where - Center) * (1.f / Range);
	return FVector2f(Off.X * Right.X + Off.Y * Right.Y, -(Off.X * Forward.X + Off.Y * Forward.Y));
}

void FHordeKart::Add(const FVector2f& Where, int32 Count)
{
	// Nettet foelger kantene av ruteren: (-1, -1) er venstre spiss, (1, 1) er hoeyre.
	const FVector2f Map = ToMap(Where);
	const float U = (Map.X + Map.Y + 1.f) * 0.5f * (Side - 1);
	const float V = (Map.X - Map.Y + 1.f) * 0.5f * (Side - 1);
	const int32 X = FMath::FloorToInt(U);
	const int32 Y = FMath::FloorToInt(V);
	// Delt paa de fire naermeste punktene, saa flekkene glir i stedet for aa hoppe.
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const int32 AtX = X + Corner % 2;
		const int32 AtY = Y + Corner / 2;
		if (AtX < 0 || AtY < 0 || AtX >= Side || AtY >= Side) { continue; }
		Counts[AtY * Side + AtX] += Count * (1.f - FMath::Abs(U - AtX)) * (1.f - FMath::Abs(V - AtY));
	}
}

float FHordeKart::GetShade(int32 X, int32 Y) const
{
	// Tre fiender paa samme sted synes godt, og flere gjoer det bare litt moerkere.
	return 1.f - FMath::Exp(-Counts[Y * Side + X] / 3.f);
}

FVector2f FHordeKart::GetPoint(int32 X, int32 Y)
{
	const float U = 2.f * X / (Side - 1) - 1.f;
	const float V = 2.f * Y / (Side - 1) - 1.f;
	return FVector2f((U + V) * 0.5f, (U - V) * 0.5f);
}

FVector2f FHordeKart::GetPlace(const FVector2f& Where) const
{
	const FVector2f Map = ToMap(Where);
	const float Far = FMath::Abs(Map.X) + FMath::Abs(Map.Y);
	return Far > 1.f ? Map * (1.f / Far) : Map;
}

// --- Replikkene ---

void FReplikkstyring::Reset()
{
	*this = FReplikkstyring();
}

bool FReplikkstyring::Ask(EReplikk NewEvent, float RunTime)
{
	if (NewEvent == EReplikk::Count) { return false; }
	if (NewEvent != EReplikk::BossComes && RunTime - Started < Gap) { return false; }
	if (NewEvent == EReplikk::LowHealth)
	{
		if (RunTime - LastLow < LowHealthGap) { return false; }
		LastLow = RunTime;
	}
	Event = NewEvent;
	Turn = Times[static_cast<int32>(NewEvent)]++;
	Started = RunTime;
	return true;
}

float FReplikkstyring::GetShown(float RunTime) const
{
	const float Age = RunTime - Started;
	if (Event == EReplikk::Count || Age < 0.f || Age > ShownSeconds) { return 0.f; }
	return FMath::Min(FMath::Clamp(Age / 0.2f, 0.f, 1.f), FMath::Clamp((ShownSeconds - Age) / 0.4f, 0.f, 1.f));
}
