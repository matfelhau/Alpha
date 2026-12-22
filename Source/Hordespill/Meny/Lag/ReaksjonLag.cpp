// Navnet paa reaksjonen spretter ut av fiendene som reagerte. Reglene staar i ReaksjonNavn.h.
#include "../../HordeGameMode.h"
#include "../../HordeManager.h"
#include "../HudLag.h"
#include "../MenyStil.h"
#include "../RundeTegning.h"
#include "../RundeVisning.h"
#include "ReaksjonNavn.h"
#include "RundeLagLagring.h"

namespace ReaksjonLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	/** Over hodet paa fiendene, i cm. */
	constexpr float Height = 190.f;

	struct FVist
	{
		const TCHAR* Name = TEXT("");
		FLinearColor Tint = FLinearColor::White;
		FVector2f Place = FVector2f(0.f, 0.f);
		int32 Count = 0;
		float Size = 1.f;
		float Shown = 0.f;
		float Pop = 0.f;
		float Rise = 0.f;
	};

	class FReaksjonLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			Names.Reset();
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			if (!Horde || !URundeLagLagring::Get().IsOn(ERundedel::Reactions)) { return; }
			for (const FReaksjonsnavn& Name : Horde->GetReactionNames())
			{
				FVector2f Place;
				if (!Source.GetPlace(FVector(Name.Position.X, Name.Position.Y, Height), Place) || Place.X < 0.f || Place.Y < 0.f || Place.X > 1.f || Place.Y > 1.f) { continue; }
				FVist& Out = Names.AddDefaulted_GetRef();
				Out.Name = ReaksjonText::GetName(Name.Reaction);
				Out.Tint = FLinearColor(ReaksjonText::GetTint(Name.Reaction));
				Out.Place = Place;
				Out.Count = Name.Count;
				Out.Size = Name.GetSize();
				Out.Shown = Name.GetShown();
				Out.Pop = Name.GetPop();
				Out.Rise = Name.Age;
			}
			// De stoerste oeverst.
			Names.Sort([](const FVist& A, const FVist& B) { return A.Count < B.Count; });
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			for (const FVist& Name : Names)
			{
				const FVector2f Center(Name.Place.X * Pen.W, Name.Place.Y * Pen.H - 26.f * FMath::Min(1.f, Name.Rise));
				// Litt paa skraa, rundt sitt eget midtpunkt.
				const FVector2f Page(Pen.W, Pen.H);
				const FGeometry Tilted = Pen.Geometry.MakeChild(Page, FSlateLayoutTransform(), FSlateRenderTransform(FQuat2D(-0.07f)), Center / Page);
				const FPen Own{ Pen.Out, Pen.Layer, Tilted, Pen.W, Pen.H, Pen.Fade };
				// Skriften lages i hele stoerrelser, saa den ikke bygges paa nytt i hver rute.
				const float Size = 2.f * FMath::RoundToFloat(15.f * Name.Size * (1.f + 0.22f * Name.Pop));
				FSlateFontInfo Big = Heading(Size, 10);
				FSlateFontInfo Small = Body(FMath::Max(18.f, 2.f * FMath::RoundToFloat(0.25f * Size)), EWeight::SemiBold);
				Big.OutlineSettings = FFontOutlineSettings(4, Ink(0.92f * Name.Shown * Own.Fade));
				Small.OutlineSettings = FFontOutlineSettings(3, Ink(0.92f * Name.Shown * Own.Fade));
				float Tall = 0.f;
				const float Wide = Measure(Name.Name, Big, Tall);
				Put(Own, Name.Name, Big, Center.X, Center.Y, EAlign::Center, Name.Tint.CopyWithNewOpacity(Name.Shown), false);
				if (Name.Count > 1) { Put(Own, FString::Printf(TEXT("\u00D7%d"), Name.Count), Small, Center.X + Wide * 0.5f + 12.f, Center.Y + 0.12f * Size, EAlign::Left, Cream(Name.Shown), false); }
			}
		}

	private:
		TArray<FVist, TInlineAllocator<FReaksjonsliste::MaxShown>> Names;
	};

	static const TMeldt<FRundeLag> Part(FRundeLag{ .Id = TEXT("reactions"), .Order = 20, .bUnder = true, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FReaksjonLag>(); } });
}
