#include "VareTegning.h"

#include "MenyStil.h"
#include "Styling/SlateBrush.h"
#include <initializer_list>

FLinearColor VareTegning::GetWarm() { return FLinearColor(FColor(242, 208, 138)); }
FLinearColor VareTegning::GetFire() { return FLinearColor(FColor(255, 138, 76)); }
FLinearColor VareTegning::GetShard() { return FLinearColor(FColor(130, 160, 255)); }
FLinearColor VareTegning::GetMoon() { return FLinearColor(FColor(116, 214, 226)); }

void VareTegning::DrawFrame(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint, float Strength, const FLinearColor& Line, float Thickness, float Fade)
{
	using namespace MenyStil;
	DrawBox(Out, Layer, Geometry, Place, Size, FLinearColor(FColor(24, 25, 46)).CopyWithNewOpacity(Fade));
	DrawGradient(Out, Layer + 1, Geometry, Place, FVector2f(Size.X, Size.Y * 0.62f), Tint.CopyWithNewOpacity(Strength * Fade), Tint.CopyWithNewOpacity(0.f), false);
	const FLinearColor Edge = Line.CopyWithNewOpacity(Line.A * Fade);
	DrawBox(Out, Layer + 2, Geometry, Place, FVector2f(Size.X, Thickness), Edge);
	DrawBox(Out, Layer + 2, Geometry, Place + FVector2f(0.f, Size.Y - Thickness), FVector2f(Size.X, Thickness), Edge);
	DrawBox(Out, Layer + 2, Geometry, Place + FVector2f(0.f, Thickness), FVector2f(Thickness, Size.Y - 2.f * Thickness), Edge);
	DrawBox(Out, Layer + 2, Geometry, Place + FVector2f(Size.X - Thickness, Thickness), FVector2f(Thickness, Size.Y - 2.f * Thickness), Edge);
}

void VareTegning::DrawHalo(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint)
{
	// Flater oppaa hverandre blir sterkest naermest kortet.
	constexpr int32 Steps = 9;
	for (int32 Step = 1; Step <= Steps; ++Step)
	{
		const FVector2f Reach(4.f * Step, 4.f * Step);
		MenyStil::DrawBox(Out, Layer, Geometry, Place - Reach, Size + 2.f * Reach, Tint.CopyWithNewOpacity(Tint.A / Steps));
	}
}

void VareTegning::DrawMotif(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Fade)
{
	using namespace MenyStil;
	DrawDiamond(Out, Layer, Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.16f * Fade));
	DrawDiamond(Out, Layer, Geometry, Center, Radius * 0.88f, Tint.CopyWithNewOpacity(0.08f * Fade));
	DrawDiamondLine(Out, Layer + 1, Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.45f * Fade), 1.5f);
}

void VareTegning::DrawPicture(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FSlateBrush& Brush, const FVector2f& Center, float Size, const FLinearColor& Tint)
{
	const FVector2f Side(Size, Size);
	FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Side, FSlateLayoutTransform(Center - Side * 0.5f)), &Brush, ESlateDrawEffect::None, Tint);
}

VareTegning::FMoons VareTegning::GetMoons(int32 Count, const FVector2f& Center)
{
	FMoons Moons;
	auto Lay = [&Moons, &Center](float Radius, std::initializer_list<FVector2f> Steps)
	{
		Moons.Radius = Radius;
		for (const FVector2f& Step : Steps) { Moons.Centers.Add(Center + Step * (Radius + 1.5f)); }
	};
	if (Count <= 1) { Lay(102.f, { FVector2f(0.f, 0.f) }); }
	else if (Count == 2) { Lay(84.f, { FVector2f(-1.f, 0.f), FVector2f(1.f, 0.f) }); }
	else if (Count == 3) { Lay(73.f, { FVector2f(-1.f, -0.5f), FVector2f(1.f, -0.5f), FVector2f(0.f, 0.5f) }); }
	else { Lay(68.f, { FVector2f(-1.5f, -0.5f), FVector2f(-0.5f, 0.5f), FVector2f(0.5f, -0.5f), FVector2f(1.5f, 0.5f) }); }
	return Moons;
}

VareTegning::FPrice VareTegning::GetPrice(const FVector2f& Card, float Glow)
{
	const float Side = 28.f - 5.f * Glow;
	return { FVector2f(Side, Card.Y - 88.f + 5.f * Glow), FVector2f(Card.X - 2.f * Side, 62.f + 6.f * Glow) };
}
