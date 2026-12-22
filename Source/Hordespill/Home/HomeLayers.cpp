#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../IldriPawn.h"
#include "../Meny/HudLag.h"
#include "../Meny/InnstillingLagring.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyMelding.h"
#include "../PickupManager.h"
#include "../Upgrades/HordeUpgrades.h"
#include "HomeDrawing.h"
#include "HomeKeeper.h"

/** First Steps under runden. Leser det spilleren har gjort, og stopper aldri runden. */
namespace
{
	class FFirstStepsLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			UHomeKeeper* Keeper = UHomeKeeper::Get(&Source.GameMode);
			const APickupManager* Pickups = Source.GameMode.GetPickups();
			const UHordeUpgrades* Upgrades = Source.GameMode.GetUpgrades();
			const AAbilityManager* Abilities = Source.GameMode.GetAbilities();
			if (!Keeper || !Pickups || !Upgrades || !Abilities || Source.Ildri.IsAutopilot()) { return; }
			const float Now = Source.GameMode.GetRunTime();
			const FVector Place = Source.Ildri.GetActorLocation();
			const int32 Done = Keeper->GetHome().Steps;
			if (Now < Time || !bStarted || Done < Steps.GetDone())
			{
				bStarted = true;
				Steps.Start(Done);
				Input = FFirstStepsInput();
				CardsBefore = Upgrades->GetTotalTaken();
				LastPlace = Place;
			}
			Time = Now;
			if (Steps.IsFinished()) { return; }

			Input.Moved += static_cast<float>(FVector::Dist2D(Place, LastPlace));
			LastPlace = Place;
			const FExpProgress& Exp = Pickups->GetProgress();
			Input.Exp = Exp.GetExp() + Exp.GetLevel() - 1;
			Input.Cards = Upgrades->GetTotalTaken() - CardsBefore;
			Input.bHasAbility = false;
			const FMenyTaster& Chosen = UInnstillingLagring::GetCurrentKeys();
			Keys = { Chosen.GetName(EMenytast::Up, false), Chosen.GetName(EMenytast::Left, false), Chosen.GetName(EMenytast::Down, false), Chosen.GetName(EMenytast::Right, false),
				Chosen.GetName(Abilities->GetSlot(0).IsUsed() ? EMenytast::Ability1 : EMenytast::Ability2, false) };
			for (int32 Slot = 0; Slot < AAbilityManager::NumSlots; ++Slot)
			{
				const AAbilityManager::FSlot& Each = Abilities->GetSlot(Slot);
				const bool bReady = Each.Cooldown.IsReady();
				if (Each.IsUsed()) { Input.bHasAbility = true; }
				if (Each.IsUsed() && bWasReady[Slot] && !bReady) { ++Input.Abilities; }
				bWasReady[Slot] = bReady;
			}
			if (Steps.Update(Source.DeltaSeconds, Input))
			{
				FHomeBook Home = Keeper->GetHome();
				Home.Steps = Steps.GetDone();
				Keeper->SetHome(Home);
			}
		}

		virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const override
		{
			// Rett til hoeyre for spilleren, der blikket alt er.
			const RundeTegning::FPen Part{ Pen.Out, Pen.Layer, Pen.Geometry.MakeChild(FVector2f(HomeDrawing::StepWidth, HomeDrawing::StepHeight), FSlateLayoutTransform(FVector2f(Pen.W * 0.5f + 150.f, Pen.H * 0.5f - 300.f))), HomeDrawing::StepWidth, HomeDrawing::StepHeight, Pen.Fade };
			HomeDrawing::DrawStep(Part, Steps, Keys);
		}

	private:
		FFirstSteps Steps;
		FFirstStepsInput Input;
		HomeDrawing::FStepKeys Keys;
		FVector LastPlace = FVector::ZeroVector;
		float Time = 0.f;
		int32 CardsBefore = 0;
		bool bWasReady[AAbilityManager::NumSlots] = {};
		bool bStarted = false;
	};

	const TMeldt<FRundeLag> Layer(FRundeLag{ .Id = TEXT("first-steps"), .Order = 70, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FFirstStepsLag>(); } });

	void SetSteps(AMenyActor& Menu, int32 Done)
	{
		UHomeKeeper* Keeper = UHomeKeeper::Get(&Menu);
		if (!Keeper) { return; }
		FHomeBook Home = Keeper->GetHome();
		Home.Steps = Done;
		Keeper->SetHome(Home);
	}
	const TMeldt<FMenyBilde> StepsPhoto(FMenyBilde{ .Id = TEXT("07_run_first_steps"), .After = TEXT("07_run"), .Wait = 1.5f, .Before = [](AMenyActor& Menu) { SetSteps(Menu, 0); return true; } });
	// Rydder opp etter det forrige, saa hintet ikke ligger over resten av bildene.
	const TMeldt<FMenyBilde> QuestPhoto(FMenyBilde{ .Id = TEXT("07_run_quest"), .After = TEXT("07_run_first_steps"), .Wait = 1.f, .Before = [](AMenyActor& Menu) { SetSteps(Menu, MAX_int32); return true; } });
}
