#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../Home/HomeKeeper.h"
#include "../Home/SHomeSide.h"
#include "../IldriPawn.h"
#include "../Meny/HudLag.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyDeler.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/ValutaDeler.h"
#include "GoalDrawing.h"
#include "GoalText.h"
#include "NextGoal.h"
#include "SGoalSide.h"
#include "SNextGoals.h"
#include "Widgets/SOverlay.h"

/** Milestones, «Almost there» i hovedmenyen, og maalet som en quest under runden. */
namespace
{
	using FOwner = TWeakObjectPtr<AMenyActor>;

	/** Maalet Milestones skal aapnes paa. */
	FName Wanted;

	FGoalSideVisning ReadGoals(const FOwner& Owner)
	{
		FGoalSideVisning View;
		if (const UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get())) { View.Rows = GoalRules::GetMilestones(Keeper->GetFacts(), Keeper->GetGoals()); }
		return View;
	}

	int32 FindRow(const TArray<FGoalStatus>& Rows, FName Id)
	{
		return Rows.IndexOfByPredicate([Id](const FGoalStatus& Row) { return Row.Goal && FName(Row.Goal->Id) == Id; });
	}

	TSharedRef<SWidget> BuildGoals(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const TSharedRef<int32> Marked = MakeShared<int32>(FMath::Max(0, FindRow(ReadGoals(Owner).Rows, Wanted)));
		Wanted = FName();
		auto Read = [Owner, Marked]
		{
			FGoalSideVisning View = ReadGoals(Owner);
			View.Marked = *Marked = FMath::Clamp(*Marked, 0, FMath::Max(0, View.Rows.Num() - 1));
			return View;
		};
		auto Claim = [Owner](FName Id) { if (UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get())) { Keeper->Claim(Id); } };
		auto Pin = [Owner](FName Id) { if (UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get())) { Keeper->TogglePin(Id); } };
		return SNew(SHomeSide)
			.Keys([Read, Marked, Claim, Pin](const FKeyEvent& Event)
			{
				const FKey Key = Event.GetKey();
				if (HomeKeys::IsUp(Key)) { --*Marked; return true; }
				if (HomeKeys::IsDown(Key)) { ++*Marked; return true; }
				if (Event.IsRepeat()) { return false; }
				const bool bPin = Key == EKeys::P || Key == EKeys::Gamepad_FaceButton_Left;
				if (!bPin && !HomeKeys::IsConfirm(Key)) { return false; }
				const FGoalSideVisning View = Read();
				if (!View.Rows.IsValidIndex(View.Marked)) { return true; }
				const FName Id(View.Rows[View.Marked].Goal->Id);
				if (bPin) { Pin(Id); }
				else { Claim(Id); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					MenyDeler::Frame(Menu, GoalText::Milestones,
						SNew(SGoalSide).OnRead_Lambda(Read).OnMark_Lambda([Marked](int32 Row) { *Marked = Row; }).OnClaim_Lambda(Claim).OnPin_Lambda(Pin),
						{ { GameText::KeysUpDown, GameText::HintMove }, { GameText::KeyEnter, GoalText::Claim }, { GoalText::KeyPin, GoalText::Pin } })
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, 100.f, 130.f, 0.f) [ ValutaDeler::Balance(Menu, true) ]
			];
	}

	TSharedRef<SWidget> BuildNext(AMenyActor& Menu)
	{
		// Tallene endres ikke mens hovedmenyen staar oppe, og den bygges paa nytt hver gang den aapnes.
		const TArray<FNextGoal> Next = NextGoals::Pick(NextGoals::FromMilestones(ReadGoals(FOwner(&Menu)).Rows));
		return SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 60.f, 100.f)
			[
				SNew(SNextGoals).OnRead_Lambda([Next] { return Next; }).OnOpen_Lambda([Owner = FOwner(&Menu)](const FNextGoal& Goal)
				{
					if (!Owner.IsValid() || Goal.Place != EGoalPlace::Milestones) { return; }
					Wanted = Goal.Id;
					Owner->OpenPage(News::Milestones);
				})
			];
	}

	class FQuestLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const UHomeKeeper* Keeper = UHomeKeeper::Get(&Source.GameMode);
			const AHordeManager* Horde = Source.GameMode.GetHorde();
			if (!Keeper || !Horde || Source.Ildri.IsAutopilot()) { return; }
			const float Now = Source.GameMode.GetRunTime();
			if (Now < Time || !bStarted)
			{
				bStarted = true;
				Quest.Start(Keeper->GetFacts(), Keeper->GetGoals());
			}
			Time = Now;
			if (!Quest.GetGoal()) { return; }
			FGoalRun Run;
			Run.Seconds = Now;
			for (int32 Index = 0; Index < EnemyKinds::Num; ++Index) { Run.KillsByKind[Index] = Horde->GetKillCount(static_cast<EHordeKind>(Index)); }
			Run.Flowers = Horde->GetFlowerCount();
			Quest.Update(Source.DeltaSeconds, Run);
		}

		virtual bool ShowSample(const UObject*) override
		{
			FGoalBook Book;
			Book.Pinned = TEXT("SkitterHunt");
			Quest.Start(FGoalFacts(), Book);
			FGoalRun Run;
			Run.KillsByKind[static_cast<int32>(EHordeKind::Skitter)] = 24;
			Quest.Update(0.f, Run);
			return Quest.GetGoal() != nullptr;
		}

		virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning& View) const override { GoalDrawing::DrawQuest(Pen, Quest, *Starlight, 250.f); }

	private:
		FGoalQuest Quest;
		TSharedRef<FSlateBrush> Starlight = GoalDrawing::MakeStarlight();
		float Time = 0.f;
		bool bStarted = false;
	};

	const TMeldt<FMenySide> GoalsPage(FMenySide{ .Id = News::Milestones, .Title = GoalText::Milestones, .In = { EMenyside::Main }, .Order = 21, .Build = BuildGoals,
		.View = [](AMenyActor&) { FMenyUtsnitt View; View.bEmpty = true; return View; } });
	const TMeldt<FMenyTillegg> NextPart(FMenyTillegg{ .Id = TEXT("next-goals"), .Side = EMenyside::Main, .Build = BuildNext });
	const TMeldt<FRundeLag> QuestLayer(FRundeLag{ .Id = TEXT("quest"), .Order = 60, .bQuiet = true, .Place = EHudDel::Quest, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FQuestLag>(); } });
}
