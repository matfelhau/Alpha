#include "Spillestil.h"

#include "Evnefilm.h"
#include "SideTegning.h"
#include "SideTekst.h"

using namespace MenyStil;
using namespace SideTegning;

namespace
{
	const FVector2f Card(540.f, 540.f);
	constexpr float Left = 110.f;
	constexpr float Top = 236.f;
	constexpr float Gap = 40.f;
}

TArray<FSpilletrinn> Spillestil::Find(FName Figure)
{
	struct FKnown { const TCHAR* Figure; FSpilletrinn Steps[NumSteps]; };
	// Loep, slaa, bruk evnen, i den rekkefoelgen som passer henne.
	static const FKnown Known[] = {
		{ TEXT("aurora"), { { TEXT("RadiantArc"), TEXT("Sweep them aside") }, { TEXT("Trail"), TEXT("Leave a trail") }, { TEXT("Burst"), TEXT("Break the ring") } } },
		{ TEXT("lyric"), { { TEXT("PowerChord"), TEXT("Let the chord ring") }, { TEXT("Drop"), TEXT("Drop on the beat") }, { TEXT("Encore"), TEXT("Play the encore") } } },
		{ TEXT("juniper"), { { TEXT("Overgrowth"), TEXT("Leave a trail") }, { TEXT("Reap"), TEXT("Cut them down") }, { TEXT("Harvest"), TEXT("Harvest") } } },
		{ TEXT("tamsin"), { { TEXT("FlareKick"), TEXT("Kick them alight") }, { TEXT("WildfireDash"), TEXT("Dash through") }, { TEXT("Flashpoint"), TEXT("Set it all off") } } },
		{ TEXT("clementine"), { { TEXT("PetalRing"), TEXT("Let the petals fly") }, { TEXT("SafeGarden"), TEXT("Plant a garden") }, { TEXT("GoldenHour"), TEXT("Call the storm") } } },
		{ TEXT("isolde"), { { TEXT("Drizzle"), TEXT("Leave puddles") }, { TEXT("Stillwater"), TEXT("Close the ring") }, { TEXT("FirstFrost"), TEXT("Freeze them all") } } },
		{ TEXT("sable"), { { TEXT("Nightfall"), TEXT("Spread the night") }, { TEXT("BorrowedTime"), TEXT("Save your damage") }, { TEXT("Midnight"), TEXT("Let it all land") } } },
		{ TEXT("odette"), { { TEXT("LongStroke"), TEXT("Paint a wide stroke") }, { TEXT("SecondDraft"), TEXT("Leave a double") }, { TEXT("FinalPage"), TEXT("Cross them out") } } },
	};
	for (const FKnown& Each : Known)
	{
		if (Figure != Each.Figure) { continue; }
		TArray<FSpilletrinn> Steps;
		for (const FSpilletrinn& Step : Each.Steps) { Steps.Add(Step); }
		return Steps;
	}
	return {};
}

int32 FSpillestilside::GetLit() const { return Steps.Num() > 0 ? FMath::FloorToInt32(Clock / 1.6f) % Steps.Num() : INDEX_NONE; }

void FSpillestilside::Draw(const RundeTegning::FPen& Pen) const
{
	using RundeTegning::Put;
	DrawTitle(Pen, SideTekst::HowToPlay(Figure.GetShortName()), Gold());
	for (int32 Index = 0; Index < Steps.Num(); ++Index)
	{
		const FSpilletrinn& Step = Steps[Index];
		const FVector2f Place(Left + (Card.X + Gap) * Index, Top);
		const float Middle = Place.X + Card.X * 0.5f;
		const bool bLit = Index == GetLit();
		if (const FSlateBrush* Picture = SideBilder::FindPlay(Step.Ability, Figure.Element)) { DrawPicture(Pen, *Picture, Place, Card, FVector2f(0.5f, 0.5f)); }
		else if (Evnefilm::Knows(Step.Ability))
		{
			// Bildet er ikke tatt ennaa. Den tegnede filmen starter paa nytt naar det er dette bildets tur.
			const float Time = FMath::Fmod(Clock + Evnefilm::Length * (1.f - static_cast<float>(Index) / Spillestil::NumSteps), Evnefilm::Length);
			DrawInside(Pen, Place, Card, [&] { Evnefilm::Draw(Pen, Step.Ability, Time, Place, Card, Figure.Tint); });
		}
		else { DrawPanel(Pen, Place, Card, 0.f, Figure.Tint); }
		const FPen Up = Above(Pen, 46);
		DrawFrame(Up, Place, Card, bLit ? 3.f : 2.f, Gold(bLit ? 1.f : 0.7f));
		const FVector2f Sign(Middle, Top + Card.Y);
		DrawSign(Up, FName(), Sign, bLit ? 64.f : 58.f, Gold(), bLit);
		Put(Above(Up, 3), FString::FromInt(Index + 1), Body(33.f, EWeight::SemiBold), Middle, Sign.Y, EAlign::Center, Gold());
		Put(Pen, Step.Text, Heading(36.f, 20), Middle, Sign.Y + 106.f, EAlign::Center, Cream());
		Put(Pen, Step.AbilityName, Body(18.f), Middle, Sign.Y + 154.f, EAlign::Center, Gold(0.9f));
	}
	DrawKeys(Pen, { TEXT("Esc"), SideTekst::Back });
}
