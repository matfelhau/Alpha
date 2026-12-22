#include "../Evner/TeamSim.h"
#include "../GameText.h"
#include "../HordeRoster.h"
#include "Figursider/SideTegning.h"
#include "Lagharmoni.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "MenyMelding.h"
#include "MenyStil.h"
#include "Portrett.h"
#include "RundeTegning.h"
#include "SMenyTegning.h"

// Team Harmony: laget paa Characters, med linjer mellom dem som gjoer hverandre sterkere.

using namespace MenyStil;
using namespace RundeTegning;

namespace LagLook
{
	constexpr float Width = 560.f;
	constexpr float Height = 610.f;
	constexpr float Radius = 92.f;
	constexpr float BondsTop = 446.f;
	constexpr float BondStep = 58.f;
	/** Den man spiller oeverst, og en hjelper paa hver side under. */
	const FVector2f Places[] = { FVector2f(280.f, 100.f), FVector2f(104.f, 286.f), FVector2f(456.f, 286.f) };
}

namespace
{
	/** Laget slik det er valgt naa, med den man spiller foerst. */
	TArray<FLagmedlem> ReadTeam(const AMenyActor& Menu)
	{
		TArray<FLagmedlem> Team;
		const UHordeSelection* Selection = UHordeSelection::Get(&Menu);
		if (!Selection) { return Team; }
		const FHordeCharacter& Leader = Selection->GetSelected();
		Team.Add({ Leader.Id, Selection->GetElement(Leader.Id), Leader.Abilities, FName() });
		for (const FName& Id : Selection->GetHelpers())
		{
			const FHordeCharacter* Helper = UHordeRoster::Get().Find(Id);
			if (Helper && Team.Num() < static_cast<int32>(UE_ARRAY_COUNT(LagLook::Places))) { Team.Add({ Id, Selection->GetElement(Id), Helper->Abilities, TeamRules::GetAssist(Helper->Abilities) }); }
		}
		return Team;
	}

	FString GetName(FName Id)
	{
		const FMenyFigur* Figure = MenyFigurer::All().FindByPredicate([Id](const FMenyFigur& Each) { return Each.Id == Id; });
		return Figure ? Figure->Name : FString();
	}

	void DrawMember(const FPen& Pen, const FVector2f& Place, const FLagmedlem* Member)
	{
		if (!Member)
		{
			DrawDiamondLine(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, LagLook::Radius, Gold(0.4f * Pen.Fade), 1.5f);
			Put(Pen, GameText::HarmonyEmpty, Body(15.f), Place.X, Place.Y, EAlign::Center, Cream(0.6f));
			return;
		}
		const FLinearColor Tint = MenyFigurer::GetTint(Member->Element);
		// Bunnen dekker linjene som moetes bak bildet.
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, LagLook::Radius, Ink(Pen.Fade));
		if (!Portrett::Draw(Pen.Out, Pen.Layer + 2, Pen.Geometry, Member->Id, Place, LagLook::Radius, 1.f, Pen.Fade))
		{
			SideTegning::DrawElementSign(SideTegning::Above(Pen, 2), MenyFigurer::GetElementName(Member->Element), Place, LagLook::Radius * 0.7f, Tint);
		}
		DrawDiamondLine(Pen.Out, Pen.Layer + 5, Pen.Geometry, Place, LagLook::Radius, Tint.CopyWithNewOpacity(Pen.Fade), 3.f);
		Put(Pen, GetName(Member->Id), Body(16.5f, EWeight::SemiBold), Place.X, Place.Y + LagLook::Radius + 20.f, EAlign::Center, Cream());
	}

	void DrawTeam(const FPen& Pen, const TArray<FLagmedlem>& Team)
	{
		using namespace LagLook;
		const TArray<FLagbaand> Bonds = Lagharmoni::Find(Team);
		for (const FLagbaand& Bond : Bonds)
		{
			const FLinearColor Tint = FMath::Lerp(MenyFigurer::GetTint(Team[Bond.First].Element), MenyFigurer::GetTint(Team[Bond.Second].Element), 0.5f);
			Stroke(Pen, { Places[Bond.First], Places[Bond.Second] }, Tint.CopyWithNewOpacity(0.35f * Pen.Fade), 14.f);
			Stroke(Pen, { Places[Bond.First], Places[Bond.Second] }, Tint.CopyWithNewOpacity(Pen.Fade), 5.f);
		}
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Places)); ++Index) { DrawMember(Pen, Places[Index], Team.IsValidIndex(Index) ? &Team[Index] : nullptr); }

		if (Bonds.Num() == 0)
		{
			Put(Pen, GameText::HarmonyNone, Heading(21.f, 20), Width * 0.5f, BondsTop + 12.f, EAlign::Center, Gold());
			Put(Pen, Team.Num() > 1 ? GameText::HarmonyTry : GameText::HarmonyAdd, Body(16.5f), Width * 0.5f, BondsTop + 44.f, EAlign::Center, Cream(0.85f));
			return;
		}
		for (int32 Index = 0; Index < Bonds.Num(); ++Index)
		{
			const float Top = BondsTop + BondStep * Index;
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Top - 12.f), FVector2f(Width * 0.5f, BondStep - 6.f), Ink(0.f), Ink(0.55f * Pen.Fade), true);
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Width * 0.5f, Top - 12.f), FVector2f(Width * 0.5f, BondStep - 6.f), Ink(0.55f * Pen.Fade), Ink(0.f), true);
			Put(Pen, Bonds[Index].Title, Heading(21.f, 20), Width * 0.5f, Top + 2.f, EAlign::Center, Gold());
			Put(Pen, Bonds[Index].Text, Body(15.f), Width * 0.5f, Top + 27.f, EAlign::Center, Cream());
		}
	}

	TSharedRef<SWidget> BuildTeam(AMenyActor& Menu, int32)
	{
		return SNew(SMenyTegning)
			.Size(FVector2D(LagLook::Width, LagLook::Height))
			.Draw([Owner = TWeakObjectPtr<AMenyActor>(&Menu)](FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)
			{
				if (Owner.IsValid()) { DrawTeam(FPen{ Out, Layer, Geometry, LagLook::Width, LagLook::Height, Fade }, ReadTeam(*Owner)); }
			});
	}
}

static const TMeldt<FMenyFane> MeldtTeam(FMenyFane{ .Id = TEXT("team"), .Title = GameText::Team, .Order = 50, .Build = &BuildTeam });
