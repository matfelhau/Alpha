#include "RundeVisning.h"

#include "../GameText.h"

void FRundeTidslinje::Update(float InRunTime, TConstArrayView<FRundeBoss> Upcoming)
{
	// Ny runde, eller nye bosser etter en pause: linjen begynner her. Flyttes bare tidspunktet, blir starten staaende.
	if (InRunTime < RunTime || Bosses.Num() == 0) { Start = InRunTime; }
	RunTime = InRunTime;
	// Navnene er som regel like fra rute til rute, saa ingenting settes av paa nytt.
	Bosses.SetNum(Upcoming.Num(), EAllowShrinking::No);
	for (int32 Index = 0; Index < Upcoming.Num(); ++Index)
	{
		if (Bosses[Index].Name != Upcoming[Index].Name) { Bosses[Index].Name = Upcoming[Index].Name; }
		Bosses[Index].Time = Upcoming[Index].Time;
	}
}

const FRundeBoss* FRundeTidslinje::GetNext() const
{
	for (const FRundeBoss& Boss : Bosses)
	{
		if (Boss.Time > RunTime) { return &Boss; }
	}
	return Bosses.Num() > 0 ? &Bosses.Last() : nullptr;
}

int32 FRundeTidslinje::GetSecondsToNext() const
{
	const FRundeBoss* Next = GetNext();
	return Next ? FMath::Max(0, FMath::CeilToInt32(Next->Time - RunTime)) : 0;
}

float FRundeTidslinje::GetPlace(float Time) const
{
	if (Bosses.Num() == 0) { return 0.f; }
	const float Length = Bosses.Last().Time - Start;
	return Length > 0.f ? FMath::Clamp((Time - Start) / Length, 0.f, 1.f) : 1.f;
}

FString RundeTekst::Clock(float Seconds)
{
	const int32 Total = FMath::Max(0, FMath::FloorToInt32(Seconds));
	return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
}

FString RundeTekst::Countdown(int32 Seconds)
{
	const int32 Total = FMath::Max(0, Seconds);
	return FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
}

int32 RundeTekst::Health(float Now, float Max)
{
	return FMath::Clamp(FMath::CeilToInt32(Now), 0, FMath::RoundToInt32(Max));
}

FString RundeTekst::Grouped(int32 Number)
{
	FString Digits = FString::FromInt(FMath::Max(0, Number));
	for (int32 Place = Digits.Len() - 3; Place > 0; Place -= 3) { Digits.InsertAt(Place, TEXT(',')); }
	return Digits;
}

FString FRundeHjelper::GetStatus() const
{
	return Ability.IsReady() ? FString(GameText::HelperReady) : GameText::HelperWait(Ability.GetSeconds());
}

TArray<FVector2f> RundeForm::GetBorder(const FVector2f& Center, float Radius, float Fraction)
{
	const FVector2f Corners[] = { FVector2f(0.f, -Radius), FVector2f(Radius, 0.f), FVector2f(0.f, Radius), FVector2f(-Radius, 0.f), FVector2f(0.f, -Radius) };
	TArray<FVector2f> Points;
	const float Sides = FMath::Clamp(Fraction, 0.f, 1.f) * 4.f;
	if (Sides <= 0.f) { return Points; }
	Points.Add(Center + Corners[0]);
	for (int32 Side = 0; Side < 4 && Sides > Side; ++Side)
	{
		Points.Add(Center + FMath::Lerp(Corners[Side], Corners[Side + 1], FMath::Min(1.f, Sides - Side)));
	}
	return Points;
}

void FRundeBosslinje::Update(float InHealth, TConstArrayView<float> InMarks, float DeltaSeconds)
{
	if (Shown <= 0.f) { Trail = 0.f; }
	if (Marks.Num() != InMarks.Num()) { Marks = TArray<float>(InMarks); }
	Shown = FMath::Min(1.f, Shown + DeltaSeconds * 1.6f);
	Health = FMath::Min(InHealth, Shown);
	Trail = FMath::Max(Health, FMath::Lerp(Trail, Health, 1.f - FMath::Exp(-3.5f * DeltaSeconds)));
	Percent = FMath::Clamp(FMath::CeilToInt32(InHealth * 100.f - 0.001f), 1, 100);
	Phase = 1;
	for (const float Mark : Marks) { if (InHealth < Mark) { ++Phase; } }
}

void FRundeBosslinje::Hide()
{
	Shown = 0.f;
	AttackShown = 0.f;
}
