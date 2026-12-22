#pragma once

#include "CoreMinimal.h"

/** Delene av skjermen under runden som kan flyttes. Navnene lagres, se HudPlass.cpp. */
enum class EHudDel : uint8 { Cluster, Exp, Powerups, Clock, Kills, Map, Streak, Helpers, Callouts, Quest, Count };

/** Hvor spilleren vil ha en del. Slik den staar her, er den der den hoerer til. */
struct FHudDelplass
{
	/** Flyttet saa langt, som andel av skjermen. */
	FVector2f Move = FVector2f(0.f, 0.f);
	/** Prosent. */
	int32 Size = 100;
	int32 Opacity = 100;

	bool operator==(const FHudDelplass& Other) const { return Move.X == Other.Move.X && Move.Y == Other.Move.Y && Size == Other.Size && Opacity == Other.Opacity; }
};

/** Plassen til alle delene. Uten Slate og lagring, saa den kan testes. Maalene er ved 1080 i hoeyden, og Screen er stoerrelsen etter skalering. */
struct HORDESPILL_API FHudPlass
{
	static constexpr int32 Num = static_cast<int32>(EHudDel::Count);
	static constexpr int32 MinSize = 60;
	static constexpr int32 MaxSize = 140;
	/** Helt borte kan den ikke bli, for da finner ingen den igjen. */
	static constexpr int32 MinOpacity = 20;

	FHudDelplass Parts[Num];

	FHudDelplass& Get(EHudDel Part) { return Parts[static_cast<int32>(Part)]; }
	const FHudDelplass& Get(EHudDel Part) const { return Parts[static_cast<int32>(Part)]; }
	bool IsDefault() const;

	/** Rammen til en del der den hoerer til, og der den er naa. Den siste er alltid innenfor skjermen. */
	static FBox2f GetHome(EHudDel Part, const FVector2f& Screen);
	FBox2f GetBox(EHudDel Part, const FVector2f& Screen) const;
	/** Et punkt P i delen tegnes paa P * GetScale + GetShift. */
	float GetScale(EHudDel Part) const { return Get(Part).Size / 100.f; }
	FVector2f GetShift(EHudDel Part, const FVector2f& Screen) const;

	/** Flytter i piksler, og stopper i kanten. */
	void Move(EHudDel Part, const FVector2f& Step, const FVector2f& Screen);
	void SetSize(EHudDel Part, int32 Percent) { Get(Part).Size = FMath::Clamp(Percent, MinSize, MaxSize); }
	void SetOpacity(EHudDel Part, int32 Percent) { Get(Part).Opacity = FMath::Clamp(Percent, MinOpacity, 100); }
	/** Den minste delen under et punkt. Count naar det ikke er noen der. */
	EHudDel Find(const FVector2f& Point, const FVector2f& Screen) const;

	/** Bare det som er endret, som «Map=-0.1,0,120,80». */
	TArray<FString> Save() const;
	/** Ukjente og oedelagte linjer hoppes over. */
	void Load(const TArray<FString>& Lines);
};
