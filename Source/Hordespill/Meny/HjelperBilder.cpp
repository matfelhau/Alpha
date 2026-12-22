#include "../Evner/TeamManager.h"
#include "../HordeGameMode.h"
#include "HudLag.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Portrett.h"
#include "RundeVisning.h"

namespace
{
	constexpr float Radius = 78.f;
	/** Nederst til hoeyre, under kartet og det som plukkes opp, og over EXP-linja med tallet sitt. */
	constexpr float FromBottom = 222.f;
	constexpr float FromRight = 138.f;
	constexpr float Step = 232.f;

	/** Hjelperne paa laget. Kanten fylles til evnen er klar, og bildet lyser mens hun hjelper til. */
	class FHjelperBilder : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const ATeamManager* Team = Source.GameMode.GetTeam();
			Helpers = Team ? Team->GetShown(FMath::Max(0.01f, Source.GameMode.GetFactors().AttackSpeed)) : TArray<FRundeHjelper>();
		}
		virtual bool ShowSample(const UObject*) override
		{
			const TArray<FMenyFigur>& All = MenyFigurer::All();
			for (const int32 Figure : { 1, 2 })
			{
				if (!All.IsValidIndex(Figure)) { continue; }
				FRundeHjelper& Helper = Helpers.AddDefaulted_GetRef();
				Helper.Id = All[Figure].Id;
				Helper.Element = MenyFigurer::GetElement(nullptr, Figure);
				Helper.AbilityName = All[Figure].Abilities.IsValidIndex(1) ? All[Figure].Abilities[1].Name : All[Figure].Name;
				Helper.Ability.Icon = Figure == 1 ? TEXT("Drop") : TEXT("Overgrowth");
				Helper.Ability.Key = Figure == 1 ? TEXT("F") : TEXT("C");
				Helper.Ability.Cooldown = 20.f;
				Helper.Ability.Left = Figure == 1 ? 0.f : 8.f;
			}
			return Helpers.Num() > 0;
		}
		virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const override;

	private:
		TArray<FRundeHjelper> Helpers;
	};

	const TMeldt<FRundeLag> Meldt(FRundeLag{ .Id = TEXT("hjelpere"), .Order = 30, .Place = EHudDel::Helpers, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FHjelperBilder>(); } });
}

void FHjelperBilder::Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const
{
	using namespace MenyStil;
	using namespace RundeTegning;
	for (int32 Index = 0; Index < Helpers.Num(); ++Index)
	{
		const FRundeHjelper& Helper = Helpers[Index];
		const bool bReady = Helper.Ability.IsReady();
		const FLinearColor Tint = MenyFigurer::GetTint(Helper.Element);
		const FVector2f Center(Pen.W - FromRight - Step * (Helpers.Num() - 1 - Index), Pen.H - FromBottom);
		const float Size = Radius * (1.f + 0.08f * Helper.Helping);

		// Skinnet bak bildet mens hun hjelper til.
		for (int32 Ring = 1; Helper.Helping > 0.f && Ring <= 3; ++Ring)
		{
			DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Size + 11.f * Ring, Tint.CopyWithNewOpacity(0.24f * Helper.Helping * Pen.Fade));
		}
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Size, Ink(0.94f * Pen.Fade));
		const bool bLit = bReady || Helper.Helping > 0.f;
		if (!Portrett::Draw(Pen.Out, Pen.Layer + 2, Pen.Geometry, Helper.Id, Center, Size - 2.f, bLit ? 1.f : 0.6f, Pen.Fade))
		{
			DrawIcon(Pen, Helper.Ability.Icon, Center, Size * 0.4f, Tint.CopyWithNewOpacity((bLit ? 1.f : 0.45f) * Pen.Fade), 3.4f);
		}
		DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Size, bReady ? Tint.CopyWithNewOpacity(Pen.Fade) : Cream(0.35f * Pen.Fade), 4.f);
		if (!bReady)
		{
			FPen Above = Pen;
			Above.Layer += 2;
			const TArray<FVector2f> Border = RundeForm::GetBorder(Center, Size, Helper.Ability.GetProgress());
			if (Border.Num() > 1) { Stroke(Above, Border, Tint.CopyWithNewOpacity(Pen.Fade), 5.f); }
		}

		const FVector2f Key = Center + FVector2f(-Size * 0.72f, -Size * 0.72f);
		DrawKey(Pen, Helper.Ability.Key, Key);
		Put(Pen, Helper.AbilityName, Heading(24.f, 20), Center.X, Center.Y + Radius + 24.f, EAlign::Center, Cream());
		Put(Pen, Helper.GetStatus(), Body(17.f, EWeight::SemiBold), Center.X, Center.Y + Radius + 50.f, EAlign::Center, Tint);
	}
}
