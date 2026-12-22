#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "StatVisning.h"

/** Fanene paa Records, fra venstre. */
enum class ERekordfane : uint8 { Records, Statistics, History, FieldGuide, Count };

/** Fanen og det som er markert paa Records. Ren logikk, saa den kan testes. */
struct FRekordValg
{
	/** Figurene som har rekorder. */
	int32 NumFigures = 0;
	/** Rundene som huskes hver for seg. */
	int32 NumRuns = 0;

	ERekordfane GetTab() const { return Tab; }
	int32 GetMarked() const { return Marked; }
	int32 GetNumRows() const
	{
		switch (Tab)
		{
		case ERekordfane::Records: return NumFigures;
		case ERekordfane::Statistics: return FStatVisning::NumGroups;
		case ERekordfane::History: return NumRuns;
		default: return EnemyKinds::Num;
		}
	}
	void ShowTab(ERekordfane NewTab)
	{
		if (Tab == NewTab) { return; }
		Tab = NewTab;
		Marked = 0;
	}
	/** Stopper i endene. */
	void MoveTab(int32 Step) { ShowTab(static_cast<ERekordfane>(FMath::Clamp(static_cast<int32>(Tab) + FMath::Sign(Step), 0, static_cast<int32>(ERekordfane::Count) - 1))); }
	/** Gaar rundt i endene. */
	void Move(int32 Step)
	{
		const int32 Count = GetNumRows();
		if (Count > 0) { Marked = (Marked + FMath::Sign(Step) + Count) % Count; }
	}
	void Mark(int32 Index)
	{
		if (Index >= 0 && Index < GetNumRows()) { Marked = Index; }
	}

private:
	ERekordfane Tab = ERekordfane::Records;
	int32 Marked = 0;
};
