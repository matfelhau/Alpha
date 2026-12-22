#pragma once

#include "../GameText.h"
#include "EnemyKinds.h"

/** Navn og korte raad om fiendene, paa engelsk. Raadene sier bare det som er sant i spillet. */
namespace EnemyText
{
	inline const TCHAR* GetName(EHordeKind Kind)
	{
		switch (Kind)
		{
		case EHordeKind::Skitter: return TEXT("Skitter");
		case EHordeKind::Thornback: return TEXT("Thornback");
		case EHordeKind::Lancer: return TEXT("Lancer");
		case EHordeKind::Lampwisp: return TEXT("Lampwisp");
		case EHordeKind::Bellwether: return GameText::Bellwether;
		case EHordeKind::MotherLantern: return GameText::MotherLantern;
		default: return TEXT("Gloamling");
		}
	}

	/** To korte linjer. Bossene har bare den foerste. */
	inline const TCHAR* GetHint(EHordeKind Kind, int32 Line)
	{
		switch (Kind)
		{
		case EHordeKind::Skitter: return Line == 0 ? TEXT("Small and fast.") : TEXT("Never comes alone.");
		case EHordeKind::Thornback: return Line == 0 ? TEXT("Slow and tough.") : TEXT("Hits hard up close.");
		case EHordeKind::Lancer: return Line == 0 ? TEXT("Takes aim, then charges.") : TEXT("Step out of its lane.");
		case EHordeKind::Lampwisp: return Line == 0 ? TEXT("Shoots from a distance.") : TEXT("Keep moving.");
		case EHordeKind::Bellwether: return Line == 0 ? TEXT("Rams everything that stands still") : TEXT("");
		case EHordeKind::MotherLantern: return Line == 0 ? TEXT("Lights up the night with fire") : TEXT("");
		default: return TEXT("");
		}
	}
}
