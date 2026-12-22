// Endless: beskjeden naar horden laerer noe nytt.
#include "../BossManager.h"
#include "../Fiender/StageSim.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "HudLag.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

namespace TrinnLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	struct FTrinnTekst
	{
		const TCHAR* Title;
		const TCHAR* Icon;
	};

	const FTrinnTekst Texts[StageRules::Num] = {
		{ GameText::StageMoreEnemies, TEXT("Skull") },
		{ GameText::StageTwoBosses, TEXT("Bell") },
		{ GameText::StageFaster, TEXT("Charge") },
	};

	class FTrinnLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
			Shown = 0.f;
			if (!Horde || Source.GameMode.GetTraining()) { return; }
			Reached = Horde->GetStages().GetReached();
			Shown = Reached > 0 ? Horde->GetStages().GetNotice() * (Bosses ? 1.f - Bosses->GetMoments().GetTakeover() : 1.f) : 0.f;
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			// Under en bosskamp staar livet til bossene oeverst, og da vises bare teksten, uten rekken.
			const bool bBoss = View.Boss.Shown > 0.f;
			const float X = Pen.W * 0.5f;
			const float Top = bBoss ? 350.f : 218.f;
			const float Tall = bBoss ? 190.f : 360.f;
			const FLinearColor Dark = Ink(0.6f * Faded.Fade);
			DrawGradient(Faded.Out, Faded.Layer, Faded.Geometry, FVector2f(X - 620.f, Top - 50.f), FVector2f(620.f, Tall), Ink(0.f), Dark, true);
			DrawGradient(Faded.Out, Faded.Layer, Faded.Geometry, FVector2f(X, Top - 50.f), FVector2f(620.f, Tall), Dark, Ink(0.f), true);
			const FTrinnTekst& Now = Texts[Reached - 1];
			Faded.Layer += 1;
			Put(Faded, GameText::Minutes(FMath::RoundToInt32(StageRules::GetStart(Reached - 1) / 60.f)), Body(30.f, EWeight::SemiBold), X, Top, EAlign::Center, Gold());
			Put(Faded, Now.Title, Heading(72.f, 20), X, Top + 76.f, EAlign::Center, Cream());
			if (bBoss) { return; }

			const FLinearColor Red(FColor(0xFF, 0x6B, 0x63));
			constexpr float Apart = 110.f;
			const float Row = Top + 212.f;
			for (int32 Index = 0; Index < StageRules::NumShown; ++Index)
			{
				const bool bReached = Index < Reached;
				const bool bNow = Index == Reached - 1;
				const float Radius = bNow ? 50.f : 39.f;
				const FVector2f Center(X + Apart * (static_cast<float>(Index) - 0.5f * static_cast<float>(StageRules::NumShown - 1)), Row);
				const FLinearColor Line = bNow ? Red.CopyWithNewOpacity(Faded.Fade) : bReached ? Gold(Faded.Fade) : Cream(0.35f * Faded.Fade);
				if (bNow) { DrawDiamond(Faded.Out, Faded.Layer, Faded.Geometry, Center, Radius + 14.f, Red.CopyWithNewOpacity(0.3f * Faded.Fade)); }
				DrawDiamond(Faded.Out, Faded.Layer + 1, Faded.Geometry, Center, Radius, Ink(0.92f * Faded.Fade));
				DrawDiamondLine(Faded.Out, Faded.Layer + 2, Faded.Geometry, Center, Radius, Line, bNow ? 3.f : 2.f);
				// Det som kommer, er ikke roept.
				if (bReached) { DrawIcon(Faded, Texts[Index].Icon, Center, Radius * 0.42f, Line, bNow ? 3.f : 2.2f); }
				Put(Faded, RundeTekst::Countdown(FMath::RoundToInt32(StageRules::GetStart(Index))), Body(19.f, EWeight::Medium), Center.X, Row + 74.f, EAlign::Center, Cream(bReached ? 1.f : 0.6f));
			}
		}

	private:
		float Shown = 0.f;
		int32 Reached = 0;
	};

	static const TMeldt<FRundeLag> StagePart(FRundeLag{ .Id = TEXT("stages"), .Order = 61, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FTrinnLag>(); } });
}
