// Danger Level: beskjeden naar horden blir sterkere.
#include "../Fiender/DangerSim.h"
#include "../BossManager.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "HudLag.h"
#include "MenyStil.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "Styling/SlateBrush.h"
#include "ValutaDeler.h"

namespace FareLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	class FFareLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
			Shown = 0.f;
			if (!Horde || Source.GameMode.GetTraining()) { return; }
			const FDangerSim& Danger = Horde->GetDanger();
			Shown = Danger.GetNotice() * (Bosses ? 1.f - Bosses->GetMoments().GetTakeover() : 1.f);
			Level = Danger.GetLevel();
			Reward = Danger.GetReward();
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			const float X = Pen.W * 0.5f;
			// Lavere under en bosskamp, for livet til bossen staar oeverst.
			const float Top = View.Boss.Shown > 0.f ? 300.f : 175.f;
			const FLinearColor Red(FColor(0xFF, 0x6B, 0x63));
			const FLinearColor Deep(FColor(0x5A, 0x1A, 0x26));
			Put(Faded, GameText::Danger, Heading(52.f, 20), X, Top, EAlign::Center, Cream());
			constexpr float Apart = 150.f;
			const float Row = Top + 135.f;
			for (int32 Index = 0; Index < DangerRules::NumLevels; ++Index)
			{
				const bool bReached = Index < Level;
				const bool bNow = Index == Level - 1;
				const float Radius = bNow ? 78.f : 60.f;
				const FVector2f Center(X + Apart * (static_cast<float>(Index) - 0.5f * static_cast<float>(DangerRules::NumLevels - 1)), Row);
				if (bNow) { DrawDiamond(Faded.Out, Faded.Layer, Faded.Geometry, Center, Radius + 16.f, Red.CopyWithNewOpacity(0.3f * Faded.Fade)); }
				DrawDiamond(Faded.Out, Faded.Layer + 1, Faded.Geometry, Center, Radius, (bReached ? Deep : Ink()).CopyWithNewOpacity((bReached ? 0.95f : 0.8f) * Faded.Fade));
				const FLinearColor Line = bReached ? Red.CopyWithNewOpacity(Faded.Fade) : Cream(0.35f * Faded.Fade);
				DrawDiamondLine(Faded.Out, Faded.Layer + 2, Faded.Geometry, Center, Radius, Line, bNow ? 3.5f : 2.5f);
				DrawIcon(Faded, TEXT("Skull"), Center, Radius * 0.42f, Line, bNow ? 4.f : 3.f);
			}
			const float Bottom = Row + 145.f;
			constexpr float Side = 76.f;
			FSlateDrawElement::MakeBox(Faded.Out, Faded.Layer + 2, Faded.Geometry.ToPaintGeometry(FVector2f(Side, Side), FSlateLayoutTransform(FVector2f(X - 98.f, Bottom - Side * 0.5f))), &Star.Get(), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Faded.Fade));
			Put(Faded, GameText::DangerReward(Reward), Body(58.f, EWeight::SemiBold), X + 2.f, Bottom, EAlign::Left, Gold());
		}

	private:
		TSharedRef<FSlateBrush> Star = ValutaDeler::GetBrush(TEXT("starlight_80"));
		float Shown = 0.f;
		int32 Level = 1;
		float Reward = 1.f;
	};

	static const TMeldt<FRundeLag> DangerPart(FRundeLag{ .Id = TEXT("danger"), .Order = 60, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FFareLag>(); } });
}
