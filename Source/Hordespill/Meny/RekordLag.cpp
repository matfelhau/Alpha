#include "../BossManager.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeHUD.h"
#include "../HordeManager.h"
#include "../Shop/HordeProgress.h"
#include "HudLag.h"
#include "MenyStil.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rekordtid.h"
#include "RundeVisning.h"

using namespace MenyStil;

/** «New best time» midt i runden. */
class FRekordLag : public IRundeLag
{
public:
	virtual void Read(const FRundeLagKilde& Source) override
	{
		float Best = 0.f;
		const UHordeProgress* Progress = UHordeProgress::Get(&Source.GameMode);
		// Training Ground, historien og Boss Rush teller ikke.
		if (Progress && !Source.GameMode.GetTraining() && Source.GameMode.IsEndless()) { Best = Progress->GetBestBeforeRun(); }
		// Til bilder: -HordeRekord=20 er en rekord paa 20 sekunder. Lagres ikke.
		static const float Sample = [] { float Seconds = 0.f; FParse::Value(FCommandLine::Get(), TEXT("HordeRekord="), Seconds); return Seconds; }();
		if (Sample > 0.f) { Best = Sample; }

		const AHordeManager* Horde = Source.GameMode.GetHorde();
		const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
		FString Warning;
		Notice.Update(Source.GameMode.GetRunTime(), Best, Source.DeltaSeconds, Bosses && Bosses->GetAnnouncement(Warning) > 0.f);
		Source.Hud.SetHeadline(Notice.GetShown() > 0.f);
	}

	virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const override
	{
		using namespace RundeTegning;
		const float Shown = Notice.GetShown();
		if (Shown <= 0.f) { return; }
		FPen Soft = Pen;
		Soft.Fade *= Shown;
		Soft.Layer += 1;
		const float X = Pen.W * 0.5f;
		constexpr float Y = 222.f;
		// Moerkt bak ordene, og mykt ut til alle kanter.
		constexpr float Half = 340.f;
		constexpr int32 Strips = 12;
		constexpr float Tall = 12.f;
		for (int32 Strip = 0; Strip < Strips; ++Strip)
		{
			const FLinearColor Dark = Ink(0.62f * Soft.Fade * FMath::Sin(UE_PI * (Strip + 0.5f) / Strips));
			const float Top = Y - 50.f + Tall * Strip;
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(X - Half, Top), FVector2f(Half, Tall), Ink(0.f), Dark, true);
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(X, Top), FVector2f(Half, Tall), Dark, Ink(0.f), true);
		}
		Put(Soft, GameText::NewBestTime, Heading(41.f, 40), X, Y, EAlign::Center, Gold());
		DrawGradient(Pen.Out, Soft.Layer, Pen.Geometry, FVector2f(X - 220.f, Y + 37.f), FVector2f(205.f, 1.5f), Gold(0.f), Gold(0.9f * Soft.Fade), true);
		DrawGradient(Pen.Out, Soft.Layer, Pen.Geometry, FVector2f(X + 15.f, Y + 37.f), FVector2f(205.f, 1.5f), Gold(0.9f * Soft.Fade), Gold(0.f), true);
		DrawDiamondLine(Pen.Out, Soft.Layer, Pen.Geometry, FVector2f(X, Y + 38.f), 8.f, Gold(Soft.Fade), 1.5f);
		DrawDiamond(Pen.Out, Soft.Layer, Pen.Geometry, FVector2f(X, Y + 38.f), 3.5f, Gold(Soft.Fade));
		Put(Soft, GameText::OldBest(RundeTekst::Countdown(FMath::FloorToInt32(Notice.GetBeaten()))), Body(17.25f), X, Y + 66.f, EAlign::Center, Cream());
	}

private:
	FRekordvarsel Notice;
};

namespace
{
	const TMeldt<FRundeLag> RecordLayer(FRundeLag{ .Id = TEXT("new-best"), .Order = 60, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FRekordLag>(); } });
}
