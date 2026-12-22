#include "SBossLag.h"

#include "../BossManager.h"
#include "../ChestManager.h"
#include "../Fiender/EnemyText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../IldriPawn.h"
#include "Engine/Texture2D.h"
#include "MenyStil.h"
#include "Misc/App.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

namespace BossLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	constexpr float ChestSight = 900.f;
	constexpr float ToughSight = 1500.f;

	void DrawPicture(const FPen& Pen, int32 Layer, const FSlateBrush& Picture, const FVector2f& Center, float Tall, const FLinearColor& Tint)
	{
		if (!Picture.GetResourceObject()) { return; }
		const FVector2f Size(Tall * Picture.ImageSize.X / FMath::Max(1.f, Picture.ImageSize.Y), Tall);
		FSlateDrawElement::MakeBox(Pen.Out, Pen.Layer + Layer, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5f)), &Picture, ESlateDrawEffect::None, Tint);
	}

	void DrawArrival(const FPen& Pen, const FBossLagVisning& View, const FSlateBrush& Picture)
	{
		const float In = View.Arrival;
		const float Bar = 130.f * In;
		const FVector2f Middle(Pen.W * 0.73f, Pen.H * 0.52f);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Ink(0.3f * In));
		DrawRays(Pen.Out, Pen.Layer + 1, Pen.Geometry, Middle, 900.f, View.Clock * 0.15f, Gold(0.16f * In));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Bar), Ink(In));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Pen.H - Bar), FVector2f(Pen.W, Bar), Ink(In));
		const float Y = Pen.H * 0.44f;
		DrawGradient(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(0.f, Y), FVector2f(Pen.W * 0.66f, 300.f), Ink(0.96f * In), Ink(0.f), true);
		// Glir litt inn fra siden.
		const float Slide = 60.f * (1.f - In);
		DrawPicture(Pen, 4, Picture, Middle + FVector2f(Slide, 0.f), 840.f, FLinearColor(1.f, 1.f, 1.f, In));
		const FPen Text{ Pen.Out, Pen.Layer + 5, Pen.Geometry, Pen.W, Pen.H, In };
		Put(Text, GameText::Boss, Body(24.f, EWeight::SemiBold, 60), 118.f - Slide, Y + 48.f, EAlign::Left, Gold());
		Put(Text, EnemyText::GetName(View.Boss), Heading(92.f, 20), 114.f - Slide, Y + 142.f, EAlign::Left, Cream());
		Put(Text, EnemyText::GetHint(View.Boss, 0), Body(27.f), 118.f - Slide, Y + 240.f, EAlign::Left, Cream());
	}

	void DrawDefeat(const FPen& Pen, const FBossLagVisning& View, const FSlateBrush& Picture)
	{
		const float In = View.Defeat;
		const float X = Pen.W * 0.5f;
		const float Y = Pen.H * 0.56f;
		DrawRays(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(X, Y - 150.f), 950.f, View.Clock * 0.12f, Gold(0.13f * In));
		DrawPicture(Pen, 1, Picture, FVector2f(X, Y - 180.f), 420.f, FLinearColor(0.12f, 0.12f, 0.14f, 0.95f * In));
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Y), FVector2f(X, 270.f), Ink(0.f), Ink(0.95f * In), true);
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Y), FVector2f(X, 270.f), Ink(0.95f * In), Ink(0.f), true);
		const FPen Text{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, In };
		Put(Text, GameText::BossDefeatedTitle, Heading(84.f, 20), X, Y + 76.f, EAlign::Center, Gold());
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(X - 330.f, Y + 139.f), FVector2f(660.f, 2.f), Gold(0.5f * In));
		DrawDiamond(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(X, Y + 140.f), 8.f, Gold(In));
		Put(Text, GameText::BossTime(EnemyText::GetName(View.Boss), RundeTekst::Countdown(FMath::RoundToInt32(View.FightTime))), Body(30.f, EWeight::Medium), X, Y + 182.f, EAlign::Center, Cream());
		Put(Text, GameText::BossReward(EnemyKinds::Get(View.Boss).Exp), Body(23.f), X, Y + 226.f, EAlign::Center, Gold());
	}

	/** En ruter med tegn, navnet og tallet. */
	void DrawEffect(const FPen& Pen, float X, const FString& Element, const TCHAR* Name, const FString& Value, const FLinearColor& Tint)
	{
		constexpr float Y = 168.f;
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y), 33.f, Ink(0.92f * Pen.Fade));
		DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Y), 31.f, Element, Tint.CopyWithNewOpacity(Pen.Fade));
		Put(Pen, Name, Heading(22.f, 20), X + 44.f, Y - 13.f, EAlign::Left, Cream());
		Put(Pen, Value, Body(21.f, EWeight::SemiBold), X + 44.f, Y + 15.f, EAlign::Left, Tint);
	}

	void DrawBossEffects(const FPen& Pen, const FBossLagVisning& View)
	{
		const int32 Num = (View.Burn > 0.f ? 1 : 0) + (View.Charges > 0 ? 1 : 0) + (View.Root > 0.f ? 1 : 0);
		constexpr float Apart = 230.f;
		float X = Pen.W * 0.5f - 60.f - Apart * 0.5f * static_cast<float>(Num - 1);
		if (View.Burn > 0.f)
		{
			DrawEffect(Pen, X, TEXT("Fire"), GameText::Burning, GameText::SecondsLeft(FMath::CeilToInt32(View.Burn)), FLinearColor(FColor(0xFF, 0x8A, 0x4C)));
			X += Apart;
		}
		if (View.Charges > 0)
		{
			DrawEffect(Pen, X, TEXT("Sound"), GameText::Resonance, FString::Printf(TEXT("%d / %d"), View.Charges, ElementEffects::MaxCharges), FLinearColor(FColor(0xF0, 0x6A, 0xC0)));
			X += Apart;
		}
		if (View.Root > 0.f) { DrawEffect(Pen, X, TEXT("Bloom"), GameText::Rooted, GameText::SecondsLeft(FMath::CeilToInt32(View.Root)), FLinearColor(FColor(0x8C, 0xE0, 0x8A))); }
	}

	void DrawTough(const FPen& Pen, const FBossLagVisning::FTough& Tough)
	{
		constexpr float Width = 170.f;
		const FVector2f Center(Tough.Place.X * Pen.W, Tough.Place.Y * Pen.H);
		const FVector2f Bar = Center - FVector2f(Width * 0.5f - 14.f, 5.f);
		Put(Pen, EnemyText::GetName(Tough.Kind), Heading(19.f, 20), Bar.X + Width * 0.5f, Bar.Y - 15.f, EAlign::Center, Cream());
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Bar - FVector2f(1.5f, 1.5f), FVector2f(Width + 3.f, 13.f), Ink(0.95f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Bar, FVector2f(Width * FMath::Clamp(Tough.Health, 0.f, 1.f), 10.f), FLinearColor(FColor(0xE0, 0x58, 0x54)).CopyWithNewOpacity(Pen.Fade));
		const FVector2f Mark(Bar.X - 24.f, Bar.Y + 5.f);
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Mark, 20.f, Ink(Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Mark, 20.f, Gold(Pen.Fade), 2.f);
		DrawStar(Pen.Out, Pen.Layer + 2, Pen.Geometry, Mark, 9.f, FLinearColor(FColor(0xFF, 0xD2, 0x4A)).CopyWithNewOpacity(Pen.Fade));
	}

	void DrawPanel(const FPen& Pen, const FVector2f& Place, const FVector2f& Size)
	{
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place - FVector2f(2.f, 2.f), Size + FVector2f(4.f, 4.f), Gold(0.85f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, Size, Ink(Pen.Fade));
	}

	void DrawNewEnemy(const FPen& Pen, EHordeKind Kind, const FSlateBrush& Picture)
	{
		const FVector2f Size(560.f, 220.f);
		const FVector2f Place(Pen.W - Size.X - 48.f + 80.f * (1.f - Pen.Fade), 190.f);
		DrawPanel(Pen, Place, Size);
		DrawPicture(Pen, 2, Picture, Place + FVector2f(118.f, 110.f), 190.f, FLinearColor(1.f, 1.f, 1.f, Pen.Fade));
		const float X = Place.X + 236.f;
		Put(Pen, GameText::NewEnemy, Body(17.f, EWeight::SemiBold), X, Place.Y + 38.f, EAlign::Left, Gold());
		Put(Pen, EnemyText::GetName(Kind), Heading(39.f, 20), X, Place.Y + 86.f, EAlign::Left, Cream());
		Put(Pen, EnemyText::GetHint(Kind, 0), Body(21.f), X, Place.Y + 136.f, EAlign::Left, Cream());
		Put(Pen, EnemyText::GetHint(Kind, 1), Body(21.f), X, Place.Y + 166.f, EAlign::Left, Cream());
	}

	void DrawChestOdds(const FPen& Pen, int32 Round)
	{
		const FVector2f Size(400.f, 290.f);
		const FVector2f Place(Pen.W - Size.X - 48.f, Pen.H * 0.5f - Size.Y * 0.5f + 20.f);
		DrawPanel(Pen, Place, Size);
		Put(Pen, GameText::InsideChest, Heading(28.f, 20), Place.X + 30.f, Place.Y + 42.f, EAlign::Left, Gold());
		for (int32 Stars = 3; Stars <= 5; ++Stars)
		{
			const float Y = Place.Y + 104.f + 66.f * static_cast<float>(Stars - 3);
			for (int32 Star = 0; Star < Stars; ++Star) { DrawStar(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Place.X + 42.f + 34.f * Star, Y), 14.f, Rarity(Stars, Pen.Fade)); }
			Put(Pen, GameText::Percent(ChestRules::GetPercent(Round, Stars)), Body(29.f, EWeight::SemiBold), Place.X + Size.X - 30.f, Y, EAlign::Right, Rarity(Stars));
			if (Stars < 5) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Place.X + 30.f, Y + 32.f), FVector2f(Size.X - 60.f, 1.5f), Gold(0.35f * Pen.Fade)); }
		}
	}
}

void SBossLag::Construct(const FArguments& Args)
{
	SetVisibility(EVisibility::HitTestInvisible);
}

void SBossLag::SetPictures(const TArray<TObjectPtr<UTexture2D>>& Textures)
{
	for (int32 Kind = 0; Kind < FMath::Min(Textures.Num(), EnemyKinds::Num); ++Kind)
	{
		UTexture2D* Texture = Textures[Kind];
		if (!Texture) { continue; }
		Pictures[Kind].SetResourceObject(Texture);
		Pictures[Kind].ImageSize = FVector2f(static_cast<float>(Texture->GetSizeX()), static_cast<float>(Texture->GetSizeY()));
		Pictures[Kind].DrawAs = ESlateBrushDrawType::Image;
	}
}

void SBossLag::Read(const AHordeGameMode& GameMode, float Shown, const FVector2f& Screen, TFunctionRef<FVector(const FVector&)> Project)
{
	const float Real = static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1));
	View.Shown = Shown;
	View.Clock = FMath::Fmod(View.Clock + Real, 1000.f);
	View.Tough.Reset();
	const AHordeManager* Horde = GameMode.GetHorde();
	const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
	const AIldriPawn* Player = GameMode.GetIldri();
	if (!Bosses || !Player || Screen.X < 1.f || Screen.Y < 1.f) { return; }
	if (GameMode.GetRunTime() < LastRunTime) { View.Cards.Clear(); }
	LastRunTime = GameMode.GetRunTime();

	const FBossMoments& Moments = Bosses->GetMoments();
	View.Boss = Moments.GetKind();
	View.Arrival = Moments.GetArrival();
	View.Defeat = Moments.GetDefeat();
	View.FightTime = Moments.GetFightTime();

	FString Ignored;
	float Health = 0.f;
	View.BossShown = Bosses->GetBossBar(Ignored, Health) ? 1.f - View.Arrival : 0.f;
	const FHordeEffects& On = Bosses->GetBossEffects();
	View.Burn = On.Burn;
	View.Root = On.Root;
	View.Charges = On.Charges;

	for (int32 Kind = 0; Kind < EnemyKinds::Num; ++Kind)
	{
		if (Horde->IsOut(static_cast<EHordeKind>(Kind))) { View.Cards.See(static_cast<EHordeKind>(Kind)); }
	}
	// Tiden for kortet staar stille mens menyene er oppe.
	View.Cards.Step(Shown > 0.5f ? Real : 0.f, !Moments.IsArriving() && !Moments.IsCalm());

	const FVector Place = Player->GetActorLocation();
	const FHordeSim& Sim = Horde->GetSim();
	for (const int32 Index : Horde->GetTough())
	{
		if (View.Tough.Num() >= 8 || Index >= Sim.Num() || !Sim.IsAlive(Index)) { continue; }
		const FVector2f At = Sim.GetPosition(Index);
		if ((At - FVector2f(FVector2D(Place))).SizeSquared() > FMath::Square(BossLagPriv::ToughSight)) { continue; }
		const FVector Seen = Project(FVector(At.X, At.Y, 235.0));
		if (Seen.Z <= 0.0) { continue; }
		const FHordeEnemyState& State = Sim.GetState(Index);
		FBossLagVisning::FTough& Tough = View.Tough.AddDefaulted_GetRef();
		Tough.Kind = State.Kind;
		Tough.Place = FVector2f(static_cast<float>(Seen.X) / Screen.X, static_cast<float>(Seen.Y) / Screen.Y);
		Tough.Health = State.Health / FMath::Max(1.f, State.MaxHealth);
	}

	// Den naermeste kisten avgjoer hva som staar.
	float Nearest = BossLagPriv::ChestSight;
	if (const AChestManager* Chests = Horde->GetChests())
	{
		for (const FHordeChest& Chest : Chests->GetChests())
		{
			const float Distance = (Chest.Position - FVector2f(FVector2D(Place))).Size();
			if (Distance >= Nearest) { continue; }
			Nearest = Distance;
			View.ChestRound = Chest.Round;
		}
	}
	const bool bChest = Nearest < BossLagPriv::ChestSight && !Moments.IsCalm() && !Moments.IsArriving();
	View.ChestShown = FMath::Clamp(View.ChestShown + (bChest ? 5.f : -5.f) * Real, 0.f, 1.f);
}

int32 SBossLag::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace BossLagPriv;
	const FVector2f Size = Geometry.GetLocalSize();
	if (View.Shown <= 0.f || Size.X < 1.f || Size.Y < 1.f) { return Layer; }
	const float Scale = FMath::Clamp(FMath::Min(Size.X / 1920.f, Size.Y / 1080.f), 0.3f, 4.f);
	const FGeometry Page = Geometry.MakeChild(Size / Scale, FSlateLayoutTransform(Scale));
	auto Pen = [&](int32 Above, float Fade) { return FPen{ Out, Layer + Above, Page, Size.X / Scale, Size.Y / Scale, Fade * View.Shown }; };
	const FSlateBrush& Boss = Pictures[FMath::Min(static_cast<int32>(View.Boss), EnemyKinds::Num - 1)];

	const float Quiet = 1.f - View.Arrival;
	for (const FBossLagVisning::FTough& Tough : View.Tough) { DrawTough(Pen(0, Quiet), Tough); }
	if (View.BossShown > 0.f) { DrawBossEffects(Pen(4, View.BossShown), View); }
	if (View.ChestShown > 0.f) { DrawChestOdds(Pen(8, View.ChestShown), View.ChestRound); }
	if (View.Cards.GetShown() > 0.f) { DrawNewEnemy(Pen(8, View.Cards.GetShown()), View.Cards.GetKind(), Pictures[static_cast<int32>(View.Cards.GetKind())]); }
	if (View.Defeat > 0.f) { DrawDefeat(Pen(12, 1.f), View, Boss); }
	if (View.Arrival > 0.f) { DrawArrival(Pen(12, 1.f), View, Boss); }
	return Layer + 20;
}
