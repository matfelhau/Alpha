#include "HudPlass.h"

namespace
{
	/** Navnene i filen. Kan ikke endres uten at spilleren mister plassene sine. */
	const TCHAR* const PartNames[FHudPlass::Num] = { TEXT("Cluster"), TEXT("Exp"), TEXT("Powerups"), TEXT("Clock"), TEXT("Kills"), TEXT("Map"), TEXT("Streak"), TEXT("Helpers"), TEXT("Callouts"), TEXT("Quest") };

	FBox2f MakeBox(float X, float Y, float Width, float Height) { return FBox2f(FVector2f(X, Y), FVector2f(X + Width, Y + Height)); }

	/** Midten av en del holdes saa langt inne at hele synes. Er den stoerre enn skjermen, staar den i midten. */
	float KeepIn(float Middle, float Half, float Whole) { return 2.f * Half >= Whole ? Whole * 0.5f : FMath::Clamp(Middle, Half, Whole - Half); }
}

FBox2f FHudPlass::GetHome(EHudDel Part, const FVector2f& Screen)
{
	const float W = Screen.X;
	const float H = Screen.Y;
	// Foelger maalene i SRundeHud, LagTegning, HjelperBilder og GoalDrawing.
	switch (Part)
	{
	case EHudDel::Cluster: return MakeBox(W * 0.5f - 368.f, H - 226.f, 736.f, 148.f);
	case EHudDel::Exp: return MakeBox(40.f, H - 74.f, W - 80.f, 72.f);
	case EHudDel::Powerups: return MakeBox(26.f, 16.f, 560.f, 116.f);
	case EHudDel::Clock: return MakeBox(W * 0.5f - 290.f, 10.f, 580.f, 140.f);
	case EHudDel::Kills: return MakeBox(W - 200.f, 34.f, 164.f, 52.f);
	case EHudDel::Map: return MakeBox(W - 322.f, 90.f, 284.f, 284.f);
	case EHudDel::Streak: return MakeBox(W - 340.f, 384.f, 330.f, 330.f);
	case EHudDel::Helpers: return MakeBox(W - 460.f, H - 312.f, 412.f, 234.f);
	case EHudDel::Quest: return MakeBox(0.f, 250.f, 560.f, 462.f);
	default: return MakeBox(44.f, H - 300.f, 556.f, 220.f);
	}
}

FBox2f FHudPlass::GetBox(EHudDel Part, const FVector2f& Screen) const
{
	const FHudDelplass& Place = Get(Part);
	const FBox2f Home = GetHome(Part, Screen);
	const FVector2f Half = (Home.Max - Home.Min) * (0.5f * GetScale(Part));
	const FVector2f Middle = (Home.Min + Home.Max) * 0.5f + FVector2f(Place.Move.X * Screen.X, Place.Move.Y * Screen.Y);
	const FVector2f Kept(KeepIn(Middle.X, Half.X, Screen.X), KeepIn(Middle.Y, Half.Y, Screen.Y));
	return FBox2f(Kept - Half, Kept + Half);
}

FVector2f FHudPlass::GetShift(EHudDel Part, const FVector2f& Screen) const
{
	return GetBox(Part, Screen).Min - GetHome(Part, Screen).Min * GetScale(Part);
}

bool FHudPlass::IsDefault() const
{
	for (const FHudDelplass& Part : Parts) { if (!(Part == FHudDelplass())) { return false; } }
	return true;
}

void FHudPlass::Move(EHudDel Part, const FVector2f& Step, const FVector2f& Screen)
{
	if (Screen.X < 1.f || Screen.Y < 1.f) { return; }
	const FBox2f Box = GetBox(Part, Screen);
	const FVector2f Half = (Box.Max - Box.Min) * 0.5f;
	const FVector2f Middle = Box.Min + Half + Step;
	const FBox2f Home = GetHome(Part, Screen);
	const FVector2f From = (Home.Min + Home.Max) * 0.5f;
	Get(Part).Move = FVector2f((KeepIn(Middle.X, Half.X, Screen.X) - From.X) / Screen.X, (KeepIn(Middle.Y, Half.Y, Screen.Y) - From.Y) / Screen.Y);
}

EHudDel FHudPlass::Find(const FVector2f& Point, const FVector2f& Screen) const
{
	EHudDel Best = EHudDel::Count;
	float Smallest = 0.f;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const FBox2f Box = GetBox(static_cast<EHudDel>(Index), Screen);
		if (Point.X < Box.Min.X || Point.Y < Box.Min.Y || Point.X > Box.Max.X || Point.Y > Box.Max.Y) { continue; }
		const float Area = (Box.Max.X - Box.Min.X) * (Box.Max.Y - Box.Min.Y);
		if (Best != EHudDel::Count && Area >= Smallest) { continue; }
		Best = static_cast<EHudDel>(Index);
		Smallest = Area;
	}
	return Best;
}

TArray<FString> FHudPlass::Save() const
{
	TArray<FString> Lines;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const FHudDelplass& Part = Parts[Index];
		if (Part == FHudDelplass()) { continue; }
		Lines.Add(FString::Printf(TEXT("%s=%.4f,%.4f,%d,%d"), PartNames[Index], Part.Move.X, Part.Move.Y, Part.Size, Part.Opacity));
	}
	return Lines;
}

void FHudPlass::Load(const TArray<FString>& Lines)
{
	*this = FHudPlass();
	for (const FString& Line : Lines)
	{
		FString Name;
		FString Rest;
		if (!Line.Split(TEXT("="), &Name, &Rest)) { continue; }
		TArray<FString> Values;
		Rest.ParseIntoArray(Values, TEXT(","));
		if (Values.Num() != 4) { continue; }
		for (int32 Index = 0; Index < Num; ++Index)
		{
			if (Name != PartNames[Index]) { continue; }
			const EHudDel Part = static_cast<EHudDel>(Index);
			// Utenfor -1 til 1 er den uansett utenfor skjermen.
			Get(Part).Move = FVector2f(FMath::Clamp(FCString::Atof(*Values[0]), -1.f, 1.f), FMath::Clamp(FCString::Atof(*Values[1]), -1.f, 1.f));
			SetSize(Part, FCString::Atoi(*Values[2]));
			SetOpacity(Part, FCString::Atoi(*Values[3]));
		}
	}
}
