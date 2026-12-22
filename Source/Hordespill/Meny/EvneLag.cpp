// Det som vises naar spilleren bruker en evne: navnet i fargen til elementet, og naerbildet av figuren ved den sterkeste.
#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "Figursider/SideTegning.h"
#include "HudLag.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RundeTegning.h"

namespace EvneLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	/** Bunnen av baandet til hoeyre. */
	const FLinearColor Dusk(0.035f, 0.012f, 0.09f);

	/** Hva navnet og naerbildet viser. Leses bare naar en ny evne er brukt. */
	struct FBruktEvne
	{
		FName Figure;
		FString FigureName;
		FString Element;
		FString Name;
		FLinearColor Tint = FLinearColor::White;

		void Read(const FRundeLagKilde& Source, FName Ability)
		{
			UHordeSelection* Selection = UHordeSelection::Get(&Source.GameMode);
			const FMenyFigur& Shown = MenyFigurer::All()[MenyFigurer::GetSelected(&Source.GameMode)];
			Figure = Shown.Id;
			FigureName = Shown.Name.ToUpper();
			Element = MenyFigurer::GetElementName(Source.Ildri.GetElement());
			Tint = MenyFigurer::GetTint(Source.Ildri.GetElement());
			Name = MenyFigurer::GetAbilityName(Selection, Ability);
		}
	};

	/** Skriften gjoeres mindre til navnet faar plass. */
	float PutFitted(const FPen& Pen, const FString& Line, float Size, float Most, float X, float Y, const FLinearColor& Tint)
	{
		float Height = 0.f;
		const float Width = Measure(Line, Heading(Size), Height);
		return Put(Pen, Line, Heading(Width > Most ? Size * Most / Width : Size), X, Y, EAlign::Left, Tint);
	}

	const FAbilityMoments* GetMoments(const FRundeLagKilde& Source)
	{
		const AAbilityManager* Abilities = Source.GameMode.GetAbilities();
		return Abilities ? &Abilities->GetMoments() : nullptr;
	}

	/** Smalt baand fra venstre kant, saa horden midt paa skjermen er fri. */
	class FEvnenavnLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const FAbilityMoments* Moments = GetMoments(Source);
			Shown = Moments ? Moments->GetNameShown() : 0.f;
			if (Shown <= 0.f || Moments->GetCount() == LastCount) { return; }
			LastCount = Moments->GetCount();
			Used.Read(Source, Moments->GetAbility());
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f || Used.Name.IsEmpty()) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			const float Y = Pen.H * 0.46f;
			const float Slide = -40.f * (1.f - Shown);
			const FVector2f Size(640.f, 96.f);
			DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Y - Size.Y * 0.5f), Size, Ink(0.72f * Faded.Fade), Ink(0.f), true);
			for (const float Edge : { -0.5f, 0.5f })
			{
				DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Y + Edge * Size.Y - 1.f), FVector2f(Size.X, 2.f), Used.Tint.CopyWithNewOpacity(0.7f * Faded.Fade), Used.Tint.CopyWithNewOpacity(0.f), true);
			}
			SideTegning::DrawElementSign(SideTegning::Above(Faded, 1), Used.Element, FVector2f(92.f + Slide, Y), 27.f, Used.Tint);
			PutFitted(SideTegning::Above(Faded, 4), Used.Name, 46.f, 440.f, 142.f + Slide, Y, Used.Tint);
		}

	private:
		FBruktEvne Used;
		int32 LastCount = 0;
		float Shown = 0.f;
	};

	/** Skraatt baand over hele skjermen. Horden staar stille bak til det er borte. */
	class FNaerbildeLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const FName Selected = MenyFigurer::All()[MenyFigurer::GetSelected(&Source.GameMode)].Id;
			if (Selected != Loaded)
			{
				Loaded = Selected;
				Portrait = SideBilder::FindPortrait(Selected, true);
				Warming = 3;
			}
			else { Warming = FMath::Max(0, Warming - 1); }
			const FAbilityMoments* Moments = GetMoments(Source);
			Shown = Moments ? Moments->GetCloseUp() : 0.f;
			if (Shown <= 0.f) { return; }
			Part = Moments->GetCloseUpPart();
			if (Moments->GetCount() == LastCount) { return; }
			LastCount = Moments->GetCount();
			Used.Read(Source, Moments->GetAbility());
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f)
			{
				// Bildet leses fra disk foerste gang det tegnes. Det skal ikke skje midt i oeyeblikket.
				if (Warming > 0 && Portrait) { SideTegning::DrawPicture(Pen, *Portrait, FVector2f(0.f, 0.f), FVector2f(1.f, 1.f), FVector2f(0.5f, 0.5f), 1.f, 0.f); }
				return;
			}
			const float Half = 215.f * FMath::InterpEaseOut(0.f, 1.f, Shown, 2.f);
			DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Ink(0.5f * Shown * Pen.Fade));

			// Baandet: fargen til elementet til venstre, natt til hoeyre.
			const FLinearColor Left = FMath::Lerp(Dusk, Used.Tint, 0.5f);
			DrawBand(Pen, 1, 0.f, Pen.W * 0.62f, -Half, Half, Left, Dusk);
			DrawBand(Pen, 1, Pen.W * 0.62f, Pen.W, -Half, Half, Dusk, Dusk);
			for (int32 Line = 0; Line < 7; ++Line)
			{
				// Fartsstrekene ligger fast i baandet og glir mot venstre.
				const float Seed = FMath::Frac(0.37f + Line * 0.618f);
				const float Y = Half * (1.8f * Seed - 0.9f);
				const float From = Pen.W * (FMath::Frac(0.23f + Line * 0.41f) - 0.35f * Part);
				const float Wide = 300.f + 420.f * Seed;
				const FLinearColor Streak = FMath::Lerp(Used.Tint, FLinearColor::White, 0.4f);
				DrawBand(Pen, 2, From, From + Wide, Y - 1.5f, Y + 1.5f, Streak.CopyWithNewOpacity(0.55f), Streak.CopyWithNewOpacity(0.f));
			}

			if (Portrait)
			{
				// Ansiktet fyller baandet og glir sakte, saa det ikke ser ut som et stillbilde.
				const float Tall = 760.f;
				const float X = Pen.W * 0.76f + 160.f * (1.f - Shown) - 26.f * Part;
				const FVector2f Place(X - Tall * 0.5f, GetMiddle(Pen, X) - Tall * 0.42f);
				const FLinearColor Lit = FMath::Lerp(FLinearColor::White, Used.Tint, 0.12f);
				const float Soft = Tall * 0.24f;
				DrawFace(Pen, Place, Tall, Place.X, Place.X + Soft, Half, Lit.CopyWithNewOpacity(0.f), Lit);
				DrawFace(Pen, Place, Tall, Place.X + Soft, Place.X + Tall - Soft, Half, Lit, Lit);
				DrawFace(Pen, Place, Tall, Place.X + Tall - Soft, Place.X + Tall, Half, Lit, Lit.CopyWithNewOpacity(0.f));
			}
			for (const float Edge : { -1.f, 1.f })
			{
				DrawBand(Pen, 4, 0.f, Pen.W, Edge * Half - 3.f, Edge * Half + 3.f, Used.Tint, Used.Tint.CopyWithNewOpacity(0.5f));
			}

			FPen Text = SideTegning::Above(Pen, 5);
			Text.Fade *= Shown;
			const float X = 150.f - 90.f * (1.f - Shown) + 20.f * Part;
			const float Y = GetMiddle(Pen, X + 330.f);
			PutFitted(Text, Used.Name, 104.f, Pen.W * 0.45f, X, Y - 26.f, Cream());
			Put(Text, Used.FigureName, Body(27.f, EWeight::SemiBold, 260), X + 6.f, Y + 74.f, EAlign::Left, FMath::Lerp(Used.Tint, FLinearColor::White, 0.75f));
		}

	private:
		/** Midten av baandet, som stiger mot hoeyre. */
		static float GetMiddle(const FPen& Pen, float X) { return Pen.H * 0.48f - 0.1f * (X - Pen.W * 0.5f); }

		static TArray<FVector2f> GetCorners(const FPen& Pen, float From, float To, float Top, float Bottom)
		{
			return { FVector2f(From, GetMiddle(Pen, From) + Top), FVector2f(To, GetMiddle(Pen, To) + Top), FVector2f(To, GetMiddle(Pen, To) + Bottom), FVector2f(From, GetMiddle(Pen, From) + Bottom) };
		}

		static void DrawBand(const FPen& Pen, int32 Layer, float From, float To, float Top, float Bottom, const FLinearColor& Start, const FLinearColor& End)
		{
			SideTegning::DrawSlice(SideTegning::Above(Pen, Layer), nullptr, FVector2f(0.f, 0.f), FVector2f(1.f, 1.f), GetCorners(Pen, From, To, Top, Bottom), { Start, End, End, Start });
		}

		void DrawFace(const FPen& Pen, const FVector2f& Place, float Tall, float From, float To, float Half, const FLinearColor& Start, const FLinearColor& End) const
		{
			SideTegning::DrawSlice(SideTegning::Above(Pen, 3), Portrait, Place, FVector2f(Tall, Tall), GetCorners(Pen, From, To, -Half, Half), { Start, End, End, Start });
		}

		FBruktEvne Used;
		/** null naar bildet mangler. Da staar bare navnet i baandet. */
		const FSlateBrush* Portrait = nullptr;
		FName Loaded;
		int32 Warming = 0;
		int32 LastCount = 0;
		float Shown = 0.f;
		float Part = 0.f;
	};

	static const TMeldt<FRundeLag> NamePart(FRundeLag{ .Id = TEXT("ability-name"), .Order = 60, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FEvnenavnLag>(); } });
	// Under ankomsten til en boss (900), over alt annet.
	static const TMeldt<FRundeLag> CloseUpPart(FRundeLag{ .Id = TEXT("ability-close-up"), .Order = 890, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FNaerbildeLag>(); } });
}
