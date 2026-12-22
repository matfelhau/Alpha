// Et glimt ved siden av henne naar hun saa vidt slipper forbi en fiende. Reglene staar i NaerBom.h.
#include "../../GameText.h"
#include "../../HordeGameMode.h"
#include "../../HordeManager.h"
#include "../../IldriPawn.h"
#include "../../Lyd/HordeLyd.h"
#include "../HudLag.h"
#include "../MenyStil.h"
#include "../RundeTegning.h"
#include "../RundeVisning.h"
#include "Engine/World.h"
#include "NaerBom.h"
#include "RundeLagLagring.h"

namespace NaerBomLagPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

	/** Buen rundt henne, i cm. */
	constexpr float Around = 85.f;
	constexpr float Height = 95.f;
	constexpr float TextOut = 165.f;
	constexpr int32 Points = 15;
	/** Hele buen, i radianer. */
	constexpr float Sweep = 1.7f;

	class FNaerBomLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			Arc.Reset();
			TextShown = 0.f;
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			const float RunTime = Source.GameMode.GetRunTime();
			if (!Horde || RunTime < LastRunTime || !URundeLagLagring::Get().IsOn(ERundedel::NearMiss))
			{
				Rules.Reset();
				LastHealth = 0.f;
				LastRunTime = RunTime;
				return;
			}
			LastRunTime = RunTime;

			const FVector Where = Source.Ildri.GetActorLocation();
			const FVector2f Player{ FVector2D(Where) };
			if (Source.DeltaSeconds > 0.f)
			{
				TArray<FNaerFiende, TInlineAllocator<FNaerBom::MaxNear>> Near;
				Horde->GetSim().VisitNear(Player, FNaerBom::Search, [&Near, Horde](int32 Index, float Gap)
				{
					if (Near.Num() >= FNaerBom::MaxNear) { return; }
					const FHordeEnemyState& State = Horde->GetSim().GetState(Index);
					Near.Add({ static_cast<uint32>(State.Kind) << 24 | static_cast<uint32>(State.Slot), Horde->GetSim().GetPosition(Index), Gap });
				});
				const float Health = Source.Ildri.GetHealth();
				const bool bHurt = Health < LastHealth;
				LastHealth = Health;
				if (Rules.Update(Source.DeltaSeconds, Player, bHurt, Near) > 0)
				{
					const UWorld* World = Source.Ildri.GetWorld();
					if (UHordeLyd* Sound = World ? World->GetSubsystem<UHordeLyd>() : nullptr) { Sound->Play(ELyd::NearMiss, Rules.GetChain()); }
				}
			}

			Glint = Rules.GetGlint();
			Chain = Rules.GetChain();
			const FVector2f& Side = Rules.GetSide();
			if (Glint < 1.f)
			{
				// Buen begynner ved fienden og feies bakover, dit den ble av.
				const FVector2f Back = Rules.GetHeading() * -1.f;
				const float Turn = Side.X * Back.Y - Side.Y * Back.X >= 0.f ? 1.f : -1.f;
				const float Head = FMath::Atan2(Side.Y, Side.X) + Turn * Sweep * (FMath::Min(1.f, 1.6f * Glint) - 0.35f);
				const float Long = Sweep * 0.7f * FMath::Sin(UE_PI * FMath::Min(1.f, 0.15f + Glint));
				for (int32 Index = 0; Index < Points; ++Index)
				{
					const float Angle = Head - Turn * Long * Index / (Points - 1);
					FVector2f Place;
					if (!Source.GetPlace(FVector(Where.X + FMath::Cos(Angle) * Around, Where.Y + FMath::Sin(Angle) * Around, Height), Place)) { Arc.Reset(); break; }
					Arc.Add(Place);
				}
			}
			if (Rules.GetTextShown() > 0.f && Source.GetPlace(FVector(Where.X + Side.X * TextOut, Where.Y + Side.Y * TextOut, Height), TextPlace)) { TextShown = Rules.GetTextShown(); }
		}

		virtual void Draw(const FPen& Pen, const FRundeVisning& View) const override
		{
			if (Arc.Num() == Points)
			{
				const float Shown = FMath::Min(1.f, 3.f * (1.f - Glint)) * Pen.Fade;
				TArray<FVector2f> Line;
				Line.Reserve(Points);
				for (const FVector2f& Place : Arc) { Line.Add(FVector2f(Place.X * Pen.W, Place.Y * Pen.H)); }
				Stroke(Pen, Line, FLinearColor(FColor(0x9F, 0xD8, 0xFF)).CopyWithNewOpacity(0.4f * Shown), 11.f);
				// Tynnere mot halen.
				FPen Top = Pen;
				++Top.Layer;
				Stroke(Top, Line, Cream(0.75f * Shown), 3.f);
				Line.SetNum(Points / 2);
				++Top.Layer;
				Stroke(Top, Line, FLinearColor(1.f, 1.f, 1.f, Shown), 5.f);
			}
			if (TextShown > 0.f)
			{
				FPen Top = Pen;
				Top.Layer += 3;
				FSlateFontInfo Font = Heading(22.f, 20);
				Font.OutlineSettings = FFontOutlineSettings(3, Ink(0.9f * TextShown * Pen.Fade));
				const FString Text = Chain > 1 ? FString::Printf(TEXT("%s \u00D7%d"), GameText::NearMiss, Chain) : FString(GameText::NearMiss);
				Put(Top, Text, Font, TextPlace.X * Pen.W, TextPlace.Y * Pen.H, EAlign::Center, Cream(TextShown), false);
			}
		}

	private:
		FNaerBom Rules;
		float LastHealth = 0.f;
		float LastRunTime = 0.f;
		TArray<FVector2f, TInlineAllocator<Points>> Arc;
		FVector2f TextPlace = FVector2f(0.f, 0.f);
		float Glint = 1.f;
		float TextShown = 0.f;
		int32 Chain = 0;
	};

	static const TMeldt<FRundeLag> Part(FRundeLag{ .Id = TEXT("near-miss"), .Order = 25, .bUnder = true, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FNaerBomLag>(); } });
}
