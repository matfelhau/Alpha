#include "KortTegning.h"

#include "../GameText.h"
#include "KortOeyeblikk.h"
#include "MenyActor.h"
#include "MenyStil.h"
#include "RundeTegning.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace
{
	/** Kommer litt for stort og setter seg. */
	float Pop(float Part) { return 1.f + 0.5f * (1.f - Part); }
}

void KortTegning::DrawMaxed(const FPen& Pen, const FMenyKort& Card, const FKortOeyeblikk& Moment)
{
	const float Fade = Pen.Fade * Moment.GetPart(0.f, 0.15f) * (1.f - Moment.GetPart(KortTider::Maxed - 0.2f, KortTider::Maxed));
	if (!Moment.IsOn() || Fade <= 0.f) { return; }
	const FVector2f Center(Pen.W * 0.5f, Pen.H * 0.4f);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.35f * Fade));
	const float FilledAt = KortTider::MaxedFirst + 4.f * KortTider::MaxedBetween;
	const float Full = Moment.GetPart(FilledAt, FilledAt + 0.25f);
	DrawRays(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, 900.f * (0.6f + 0.4f * Full), Moment.GetTime() * 0.08f, Gold((0.15f + 0.3f * Full) * Fade));
	DrawUpgrade(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 222.f * Pop(Moment.GetPart(0.f, 0.2f)), Card.Icon, Gold(Fade), Full);
	for (int32 Pip = 0; Pip < 5; ++Pip)
	{
		const FVector2f Place(Center.X + 100.f * (Pip - 2), Center.Y + 285.f);
		const float From = KortTider::MaxedFirst + KortTider::MaxedBetween * Pip;
		const float Part = Moment.GetPart(From, From + 0.15f);
		DrawDiamondLine(Pen.Out, Pen.Layer + 5, Pen.Geometry, Place, 34.f, Gold(0.7f * Fade), 2.f);
		if (Part > 0.f) { DrawDiamond(Pen.Out, Pen.Layer + 5, Pen.Geometry, Place, 32.f * Pop(Part), Gold(Part * Fade)); }
	}
	const FPen Words{ Pen.Out, Pen.Layer + 6, Pen.Geometry, Pen.W, Pen.H, Fade };
	Put(Words, GameText::Maxed(Card.Name), Heading(78.f, 30), Center.X, Center.Y + 420.f, EAlign::Center, Gold());
	Put(Words, Card.Text, Body(30.f, EWeight::Medium), Center.X, Center.Y + 505.f, EAlign::Center, Cream());
}

void KortTegning::DrawRevealRays(const FPen& Pen, const FKortOeyeblikk& Moment)
{
	if (!Moment.IsOn()) { return; }
	const float Turned = Moment.GetPart(KortTider::RevealTurn, KortTider::RevealTurned);
	const float Strength = (0.12f + 0.33f * Turned) * (1.f - Moment.GetPart(KortTider::Reveal - 0.3f, KortTider::Reveal));
	DrawRays(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W, Pen.H) * 0.5f, 500.f + 400.f * Turned, Moment.GetTime() * 0.1f, Gold(Strength * Pen.Fade));
}

void KortTegning::DrawRevealStars(const FPen& Pen, const FKortOeyeblikk& Moment)
{
	if (!Moment.IsOn()) { return; }
	const float Fade = Pen.Fade * (1.f - Moment.GetPart(KortTider::Reveal - 0.3f, KortTider::Reveal));
	for (int32 Star = 0; Star < 5; ++Star)
	{
		const float From = KortTider::RevealTurned + KortTider::RevealBetween * Star;
		const float Part = Moment.GetPart(From, From + 0.15f);
		if (Part > 0.f) { DrawStar(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Pen.W * 0.5f + 84.f * (Star - 2), Pen.H + 66.f), 34.f * Pop(Part), Gold(Part * Fade)); }
	}
}
