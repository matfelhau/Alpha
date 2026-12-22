// Lagene om bosser og fiender: ankomst, siste treff og seier, linjen som velter bossen, effekter paa bossen, nye fiender, livlinjer paa de toeffe, og sjansene i en kiste.
#include "../BossManager.h"
#include "../ChestManager.h"
#include "../Fiender/BossMoments.h"
#include "../Fiender/EnemyText.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "Engine/Texture2D.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "HudLag.h"
#include "RundeTegning.h"
#include "RundeVisning.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

namespace BossLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	constexpr float ChestSight = 900.f;
	constexpr float ToughSight = 1500.f;

	/** Den ekte tiden, for i ankomsten gaar spillet sakte. 0 naar runden staar stille. */
	float GetReal(const FRundeLagKilde& Source)
	{
		return Source.DeltaSeconds > 0.f ? static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1)) : 0.f;
	}

	const FBossMoments* GetMoments(const FRundeLagKilde& Source)
	{
		const AHordeManager* Horde = Source.GameMode.GetHorde();
		const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
		return Bosses ? &Bosses->GetMoments() : nullptr;
	}

	/** Bildene av fiendene ligger sammen med modellene, utenfor git. Uten bilde vises bare teksten. */
	class FFiendeBilder
	{
	public:
		FFiendeBilder()
		{
			for (int32 Kind = 0; Kind < EnemyKinds::Num; ++Kind)
			{
				FString Name = EnemyText::GetName(static_cast<EHordeKind>(Kind));
				Name.RemoveFromStart(TEXT("The "));
				Name.RemoveSpacesInline();
				const FString Package = FString::Printf(TEXT("/Game/Monstre/%s/T_%s_Bilde"), *Name, *Name);
				UTexture2D* Texture = FPackageName::DoesPackageExist(Package) ? LoadObject<UTexture2D>(nullptr, *Package) : nullptr;
				if (!Texture) { continue; }
				Textures[Kind].Reset(Texture);
				Brushes[Kind].SetResourceObject(Texture);
				Brushes[Kind].ImageSize = FVector2f(static_cast<float>(Texture->GetSizeX()), static_cast<float>(Texture->GetSizeY()));
				Brushes[Kind].DrawAs = ESlateBrushDrawType::Image;
			}
		}

		const FSlateBrush& Get(EHordeKind Kind) const { return Brushes[FMath::Min(static_cast<int32>(Kind), EnemyKinds::Num - 1)]; }

	private:
		TStrongObjectPtr<UTexture2D> Textures[EnemyKinds::Num];
		FSlateBrush Brushes[EnemyKinds::Num];
	};

	void DrawPicture(const FPen& Pen, int32 Layer, const FSlateBrush& Picture, const FVector2f& Center, float Tall, const FLinearColor& Tint)
	{
		if (!Picture.GetResourceObject()) { return; }
		const FVector2f Size(Tall * Picture.ImageSize.X / FMath::Max(1.f, Picture.ImageSize.Y), Tall);
		FSlateDrawElement::MakeBox(Pen.Out, Pen.Layer + Layer, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5f)), &Picture, ESlateDrawEffect::None, Tint);
	}

	void DrawArrival(const FPen& Pen, EHordeKind Boss, bool bPair, float In, float Clock, const FSlateBrush& Picture)
	{
		const float Bar = 130.f * In;
		const FVector2f Middle(Pen.W * 0.73f, Pen.H * 0.52f);
		DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Pen.H), Ink(0.3f * In));
		DrawRays(Pen.Out, Pen.Layer + 1, Pen.Geometry, Middle, 900.f, Clock * 0.15f, Gold(0.16f * In));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Bar), Ink(In));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Pen.H - Bar), FVector2f(Pen.W, Bar), Ink(In));
		const float Y = Pen.H * 0.44f;
		DrawGradient(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(0.f, Y), FVector2f(Pen.W * 0.66f, 300.f), Ink(0.96f * In), Ink(0.f), true);
		// Glir litt inn fra siden.
		const float Slide = 60.f * (1.f - In);
		DrawPicture(Pen, 4, Picture, Middle + FVector2f(Slide, 0.f), 840.f, FLinearColor(1.f, 1.f, 1.f, In));
		const FPen Text{ Pen.Out, Pen.Layer + 5, Pen.Geometry, Pen.W, Pen.H, In };
		Put(Text, bPair ? GameText::TwoBosses : GameText::Boss, Body(24.f, EWeight::SemiBold, 60), 118.f - Slide, Y + 48.f, EAlign::Left, Gold());
		Put(Text, EnemyText::GetName(Boss), Heading(92.f, 20), 114.f - Slide, Y + 142.f, EAlign::Left, Cream());
		if (bPair) { Put(Text, GameText::BossPartner(EnemyText::GetName(EnemyKinds::OtherBoss(Boss))), Heading(46.f, 20), 118.f - Slide, Y + 240.f, EAlign::Left, Gold()); }
		else { Put(Text, EnemyText::GetHint(Boss, 0), Body(27.f), 118.f - Slide, Y + 240.f, EAlign::Left, Cream()); }
	}

	void DrawDefeat(const FPen& Pen, EHordeKind Boss, float In, float FightTime, float Clock, const FSlateBrush& Picture)
	{
		const float X = Pen.W * 0.5f;
		const float Y = Pen.H * 0.56f;
		DrawRays(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(X, Y - 150.f), 950.f, Clock * 0.12f, Gold(0.13f * In));
		DrawPicture(Pen, 1, Picture, FVector2f(X, Y - 180.f), 420.f, FLinearColor(0.12f, 0.12f, 0.14f, 0.95f * In));
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(0.f, Y), FVector2f(X, 270.f), Ink(0.f), Ink(0.95f * In), true);
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Y), FVector2f(X, 270.f), Ink(0.95f * In), Ink(0.f), true);
		const FPen Text{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, In };
		Put(Text, GameText::BossDefeatedTitle, Heading(84.f, 20), X, Y + 76.f, EAlign::Center, Gold());
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(X - 330.f, Y + 139.f), FVector2f(660.f, 2.f), Gold(0.5f * In));
		DrawDiamond(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(X, Y + 140.f), 8.f, Gold(In));
		Put(Text, GameText::BossTime(EnemyText::GetName(Boss), RundeTekst::Countdown(FMath::RoundToInt32(FightTime))), Body(30.f, EWeight::Medium), X, Y + 182.f, EAlign::Center, Cream());
		Put(Text, GameText::BossReward(EnemyKinds::Get(Boss).Exp), Body(23.f), X, Y + 226.f, EAlign::Center, Gold());
	}

	/** Et sveip av lys tvers over skjermen. Reach 0..1 er hvor langt det er kommet. */
	void DrawBlade(const FPen& Pen, float Reach, float In)
	{
		const FVector2f Start(Pen.W * 0.05f, Pen.H * 0.83f);
		const FVector2f End(Pen.W * 0.94f, Pen.H * 0.09f);
		const FVector2f Middle = (Start + End) * 0.5f;
		// Streker side om side mellom overkanten og eggen fyller bladet.
		constexpr int32 Strips = 9;
		constexpr int32 Steps = 28;
		for (int32 Strip = 0; Strip < Strips; ++Strip)
		{
			const bool bEdge = Strip == Strips - 1;
			const FVector2f Bend = Middle + FVector2f(0.42f, 0.9f) * (40.f + 30.f * static_cast<float>(Strip));
			TArray<FVector2f> Points;
			Points.Reserve(Steps + 1);
			for (int32 Step = 0; Step <= Steps; ++Step)
			{
				const float T = Reach * static_cast<float>(Step) / static_cast<float>(Steps);
				Points.Add(Start * ((1.f - T) * (1.f - T)) + Bend * (2.f * T * (1.f - T)) + End * (T * T));
			}
			Stroke(Pen, Points, bEdge ? Gold(In) : Cream(0.3f * In), bEdge ? 5.f : 17.f);
		}
	}

	/** Place er bossen, som andel av skjermen. */
	void DrawFinal(const FPen& Pen, float In, float Reach, int32 Damage, const FVector2f& Place)
	{
		const float Bar = 90.f * In;
		DrawRays(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Place.X * Pen.W, Place.Y * Pen.H), 1100.f, 0.2f, Cream(0.3f * In));
		DrawBlade(Pen, Reach, In);
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(0.f, 0.f), FVector2f(Pen.W, Bar), Ink(In));
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(0.f, Pen.H - Bar), FVector2f(Pen.W, Bar), Ink(In));
		const FPen Text{ Pen.Out, Pen.Layer, Pen.Geometry, Pen.W, Pen.H, In };
		Put(Text, RundeTekst::Grouped(Damage), Body(150.f, EWeight::SemiBold), Pen.W * 0.22f, Pen.H * 0.31f, EAlign::Center, Gold());
	}

	/** Linjen under livet, mellom fasen og prosenten. */
	void DrawBreak(const FPen& Pen, const FBossBreak& Break, const FVector2f* Place, float Clock)
	{
		constexpr float Width = 440.f;
		constexpr float Tall = 8.f;
		constexpr float Top = 116.f;
		const float Left = (Pen.W - Width) * 0.5f;
		const bool bLoud = Break.IsBroken() || Break.IsAlmost();
		const float Pulse = bLoud ? 0.75f + 0.25f * FMath::Sin(Clock * 9.f) : 0.f;
		const FLinearColor Ice(FColor(0x9F, 0xDC, 0xFF));
		if (bLoud) { DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Left - 7.f, Top - 7.f), FVector2f(Width + 14.f, Tall + 14.f), Ice.CopyWithNewOpacity(0.3f * Pulse * Pen.Fade)); }
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 2.f, Top - 2.f), FVector2f(Width + 4.f, Tall + 4.f), Ice.CopyWithNewOpacity(0.6f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width, Tall), Ink(Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width * FMath::Clamp(Break.GetShown(), 0.f, 1.f), Tall), Ice.CopyWithNewOpacity(Pen.Fade), Cream(Pen.Fade), true);
		if (!bLoud) { return; }
		Put(Pen, Break.IsBroken() ? GameText::Broken : GameText::AboutToBreak, Heading(30.f, 20), Pen.W * 0.5f, 228.f, EAlign::Center, Ice);
		if (!Place) { return; }
		// Sprekker paa bossen.
		const FVector2f Middle(Place->X * Pen.W, Place->Y * Pen.H);
		const FVector2f Crack[] = { FVector2f(-22.f, -62.f), FVector2f(14.f, -20.f), FVector2f(-16.f, 10.f), FVector2f(20.f, 58.f) };
		for (const FVector2f& Aside : { FVector2f(-120.f, 20.f), FVector2f(5.f, -45.f), FVector2f(115.f, 15.f) })
		{
			TArray<FVector2f> Points;
			for (const FVector2f& Corner : Crack) { Points.Add(Middle + Aside + FVector2f(Aside.X > 50.f ? -Corner.X : Corner.X, Corner.Y)); }
			Stroke(Pen, Points, FLinearColor(1.f, 1.f, 1.f, Pulse * Pen.Fade), 5.f);
		}
	}

	/** En ruter med tegn, navnet og tallet. */
	void DrawEffect(const FPen& Pen, float X, EHordeElement Element, const TCHAR* Name, const FString& Value)
	{
		constexpr float Y = 168.f;
		const FLinearColor Tint = MenyFigurer::GetTint(Element);
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y), 33.f, Ink(0.92f * Pen.Fade));
		DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, Y), 31.f, MenyFigurer::GetElementName(Element), Tint.CopyWithNewOpacity(Pen.Fade));
		Put(Pen, Name, Heading(22.f, 20), X + 44.f, Y - 13.f, EAlign::Left, Cream());
		Put(Pen, Value, Body(21.f, EWeight::SemiBold), X + 44.f, Y + 15.f, EAlign::Left, Tint);
	}

	void DrawBossEffects(const FPen& Pen, const FHordeEffects& On, int32 MaxCharges)
	{
		struct FTimed
		{
			EHordeElement Element;
			const TCHAR* Name;
			float Left;
		};
		const FTimed Timed[] = {
			{ EHordeElement::Fire, GameText::Burning, On.Burn },
			{ EHordeElement::Bloom, GameText::Rooted, On.Root },
			{ EHordeElement::Water, GameText::Soaked, On.Soak },
			{ EHordeElement::Time, GameText::Echo, On.Echo },
			{ EHordeElement::Gravity, GameText::Crushed, On.Crush },
			{ EHordeElement::Magnetism, GameText::Magnetized, On.Magnet },
			{ EHordeElement::Ink, GameText::Inked, On.Ink },
		};
		int32 Num = On.Charges > 0 ? 1 : 0;
		for (const FTimed& Each : Timed) { Num += Each.Left > 0.f ? 1 : 0; }
		constexpr float Apart = 230.f;
		float X = Pen.W * 0.5f - 60.f - Apart * 0.5f * static_cast<float>(Num - 1);
		if (On.Charges > 0)
		{
			DrawEffect(Pen, X, EHordeElement::Sound, GameText::Resonance, FString::Printf(TEXT("%d / %d"), On.Charges, MaxCharges));
			X += Apart;
		}
		for (const FTimed& Each : Timed)
		{
			if (Each.Left <= 0.f) { continue; }
			DrawEffect(Pen, X, Each.Element, Each.Name, GameText::SecondsLeft(FMath::CeilToInt32(Each.Left)));
			X += Apart;
		}
	}

	struct FTough
	{
		EHordeKind Kind = EHordeKind::Count;
		/** Andel av skjermen. */
		FVector2f Place = FVector2f(0.f, 0.f);
		float Health = 1.f;
	};

	void DrawTough(const FPen& Pen, const FTough& Tough)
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
		// Til venstre, for kartet og rekken staar til hoeyre.
		const FVector2f Place(48.f - 80.f * (1.f - Pen.Fade), 190.f);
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
		const FVector2f Place(48.f, 440.f);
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

	/** Ankomsten og seieren. */
	class FBossMomentLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			Clock = FMath::Fmod(Clock + GetReal(Source), 1000.f);
			const FBossMoments* Moments = GetMoments(Source);
			Arrival = Moments ? Moments->GetArrival() : 0.f;
			// Paa Training Ground er det ingen premie aa vise.
			Defeat = Moments && !Source.GameMode.GetTraining() ? Moments->GetDefeat() : 0.f;
			Final = Moments ? Moments->GetFinal() : 0.f;
			if (!Moments) { return; }
			if (Final > 0.f)
			{
				Reach = FMath::Max(Moments->GetCloseUp(), Reach);
				Damage = FMath::Max(1, FMath::RoundToInt32(Moments->GetFinalDamage()));
				// Kameraet staar rett paa den naar det er helt inne.
				BossPlace = FVector2f(0.5f, 0.5f);
				const AHordeManager* Horde = Source.GameMode.GetHorde();
				FVector2f Place;
				if (Horde && Horde->GetBosses() && Source.GetPlace(Horde->GetBosses()->GetLastPlace(), Place)) { BossPlace = Place; }
			}
			else { Reach = 0.f; }
			Boss = Moments->GetKind();
			bPair = Moments->IsPair();
			FightTime = Moments->GetFightTime();
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Final > 0.f) { DrawFinal(Pen, Final * Pen.Fade, Reach, Damage, BossPlace); }
			if (Defeat > 0.f) { DrawDefeat(Pen, Boss, Defeat * Pen.Fade, FightTime, Clock, Pictures.Get(Boss)); }
			if (Arrival > 0.f) { DrawArrival(Pen, Boss, bPair, Arrival * Pen.Fade, Clock, Pictures.Get(Boss)); }
		}

	private:
		FFiendeBilder Pictures;
		EHordeKind Boss = EHordeKind::Count;
		bool bPair = false;
		float Arrival = 0.f;
		float Defeat = 0.f;
		float Final = 0.f;
		float Reach = 0.f;
		int32 Damage = 0;
		FVector2f BossPlace = FVector2f(0.5f, 0.5f);
		float FightTime = 0.f;
		float Clock = 0.f;
	};

	/** Elementeffektene paa bossen, under livlinja. */
	class FBossEffektLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
			FString Name;
			float Health = 0.f;
			Shown = Bosses && Bosses->GetBossBar(Name, Health) ? 1.f - Bosses->GetMoments().GetArrival() : 0.f;
			if (Shown > 0.f)
			{
				On = Bosses->GetBossEffects();
				MaxCharges = Horde->GetSim().GetMaxCharges();
			}
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			DrawBossEffects(Faded, On, MaxCharges);
		}

	private:
		FHordeEffects On;
		int32 MaxCharges = ElementEffects::MaxCharges;
		float Shown = 0.f;
	};

	/** Linjen som velter bossen. */
	class FBruddLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			Clock = FMath::Fmod(Clock + GetReal(Source), 1000.f);
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
			EHordeKind Kind = EHordeKind::Count;
			FVector2f Position;
			Shown = Bosses && Bosses->GetBossPlace(Kind, Position) ? 1.f - Bosses->GetMoments().GetArrival() : 0.f;
			if (Shown <= 0.f) { return; }
			Break = Bosses->GetBreak();
			bPlaced = Source.GetPlace(Bosses->GetLastPlace(), Place);
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			DrawBreak(Faded, Break, bPlaced ? &Place : nullptr, Clock);
		}

	private:
		FBossBreak Break;
		FVector2f Place = FVector2f(0.5f, 0.5f);
		bool bPlaced = false;
		float Shown = 0.f;
		float Clock = 0.f;
	};

	/** Livet og bruddlinjen til den andre bossen, under den foerste. */
	class FAndreBossLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
			const ABossManager* Second = Bosses ? Bosses->GetSecond() : nullptr;
			Shown = Second && Second->GetBossBar(Name, Health) ? 1.f - Bosses->GetMoments().GetArrival() : 0.f;
			if (Shown > 0.f) { Break = Second->GetBreak(); }
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			constexpr float Width = 340.f;
			constexpr float Top = 292.f;
			const float Left = (Pen.W - Width) * 0.5f;
			Put(Faded, Name, Heading(22.f, 20), Pen.W * 0.5f, Top - 19.f, EAlign::Center, Cream());
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 2.f, Top - 2.f), FVector2f(Width + 4.f, 13.f), Gold(0.7f * Faded.Fade));
			DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width, 9.f), Ink(Faded.Fade));
			DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width * FMath::Clamp(Health, 0.f, 1.f), 9.f), Gold(Faded.Fade));
			const FLinearColor Ice = FLinearColor(FColor(0x9F, 0xDC, 0xFF)).CopyWithNewOpacity(Faded.Fade);
			DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Top + 16.f), FVector2f(Width, 5.f), Ink(0.9f * Faded.Fade));
			DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Top + 16.f), FVector2f(Width * FMath::Clamp(Break.GetShown(), 0.f, 1.f), 5.f), Ice);
			if (Break.IsBroken()) { Put(Faded, GameText::Broken, Heading(20.f, 20), Left + Width + 16.f, Top + 5.f, EAlign::Left, Ice); }
		}

	private:
		FString Name;
		float Health = 0.f;
		FBossBreak Break;
		float Shown = 0.f;
	};

	/** Kortet foerste gang en fiende dukker opp i runden. */
	class FNyFiendeLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			if (Source.GameMode.GetRunTime() < LastRunTime) { Cards.Clear(); }
			LastRunTime = Source.GameMode.GetRunTime();
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const FBossMoments* Moments = GetMoments(Source);
			// Paa Training Ground har man selv valgt dem.
			if (!Horde || !Moments || Source.GameMode.GetTraining()) { return; }
			for (int32 Kind = 0; Kind < EnemyKinds::Num; ++Kind)
			{
				if (Horde->IsOut(static_cast<EHordeKind>(Kind))) { Cards.See(static_cast<EHordeKind>(Kind)); }
			}
			// Tiden for kortet staar stille mens menyene er oppe.
			Cards.Step(GetReal(Source), !Moments->IsArriving() && !Moments->IsCalm());
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Cards.GetShown() <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Cards.GetShown();
			DrawNewEnemy(Faded, Cards.GetKind(), Pictures.Get(Cards.GetKind()));
		}

	private:
		FFiendeBilder Pictures;
		FNewEnemyCards Cards;
		float LastRunTime = 0.f;
	};

	/** Navn og liv over de toeffe. */
	class FToeffLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			Shown.Reset();
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const FBossMoments* Moments = GetMoments(Source);
			if (!Horde || !Moments) { return; }
			Quiet = 1.f - Moments->GetTakeover();
			const FVector2f Player{ FVector2D(Source.Ildri.GetActorLocation()) };
			const FHordeSim& Sim = Horde->GetSim();
			for (const int32 Index : Horde->GetTough())
			{
				if (Shown.Num() >= Most) { break; }
				if (Index >= Sim.Num() || !Sim.IsAlive(Index)) { continue; }
				const FVector2f At = Sim.GetPosition(Index);
				FVector2f Place;
				if ((At - Player).SizeSquared() > FMath::Square(ToughSight) || !Source.GetPlace(FVector(At.X, At.Y, 235.0), Place)) { continue; }
				const FHordeEnemyState& State = Sim.GetState(Index);
				FTough& Tough = Shown.AddDefaulted_GetRef();
				Tough.Kind = State.Kind;
				Tough.Place = Place;
				Tough.Health = State.Health / FMath::Max(1.f, State.MaxHealth);
			}
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			FPen Faded = Pen;
			Faded.Fade *= Quiet;
			for (const FTough& Tough : Shown) { DrawTough(Faded, Tough); }
		}

	private:
		static constexpr int32 Most = 8;
		TArray<FTough, TInlineAllocator<Most>> Shown;
		float Quiet = 1.f;
	};

	/** Sjansene i den naermeste kisten. */
	class FKistesjanseLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const AChestManager* Chests = Horde ? Horde->GetChests() : nullptr;
			const FBossMoments* Moments = GetMoments(Source);
			if (!Chests || !Moments) { return; }
			const FVector2f Player{ FVector2D(Source.Ildri.GetActorLocation()) };
			float Nearest = ChestSight;
			for (const FHordeChest& Chest : Chests->GetChests())
			{
				const float Distance = (Chest.Position - Player).Size();
				if (Distance >= Nearest) { continue; }
				Nearest = Distance;
				Round = Chest.Round;
			}
			const bool bShow = Nearest < ChestSight && !Moments->IsCalm() && !Moments->IsArriving();
			Shown = FMath::Clamp(Shown + (bShow ? 5.f : -5.f) * GetReal(Source), 0.f, 1.f);
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Shown <= 0.f) { return; }
			FPen Faded = Pen;
			Faded.Fade *= Shown;
			DrawChestOdds(Faded, Round);
		}

	private:
		float Shown = 0.f;
		int32 Round = 0;
	};

	template <typename T>
	FRundeLag MakePart(FName Id, int32 Order, bool bUnder = false)
	{
		return FRundeLag{ .Id = Id, .Order = Order, .bUnder = bUnder, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<T>(); } };
	}

	static const TMeldt<FRundeLag> ToughPart(MakePart<FToeffLag>(TEXT("tough"), 10, true));
	static const TMeldt<FRundeLag> EffectsPart(MakePart<FBossEffektLag>(TEXT("boss-effects"), 30));
	static const TMeldt<FRundeLag> BreakPart(MakePart<FBruddLag>(TEXT("boss-break"), 35));
	static const TMeldt<FRundeLag> SecondPart(MakePart<FAndreBossLag>(TEXT("boss-second"), 36));
	static const TMeldt<FRundeLag> OddsPart(MakePart<FKistesjanseLag>(TEXT("chest-odds"), 40));
	static const TMeldt<FRundeLag> NewEnemyPart(MakePart<FNyFiendeLag>(TEXT("new-enemy"), 50));
	// Oeverst, for ankomsten fyller hele skjermen.
	static const TMeldt<FRundeLag> MomentPart(MakePart<FBossMomentLag>(TEXT("boss-moment"), 900));
}
