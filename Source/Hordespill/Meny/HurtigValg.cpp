#include "HurtigValg.h"

EMenyinnstilling FHurtigValg::GetRow(int32 Index)
{
	switch (Index)
	{
	case 0: return EMenyinnstilling::Music;
	case 1: return EMenyinnstilling::Effects;
	case 2: return EMenyinnstilling::ScreenShake;
	case 3: return EMenyinnstilling::DamageNumbers;
	default: return EMenyinnstilling::Count;
	}
}

void FHurtigValg::Move(int32 Step)
{
	if (IsInside()) { Marked = FMath::Clamp(Marked + Step, 0, NumRows - 1); }
}

void FHurtigValg::Change(FMenyInnstillinger& Settings, int32 Step)
{
	if (!IsInside() || Step == 0) { return; }
	const EMenyinnstilling Row = GetRow(Marked);
	if (FMenyInnstillinger::IsPercent(Row)) { Settings.Change(Row, Step, {}); }
	else if ((Settings.DamageNumbers != EMenyskadetall::Off) != (Step > 0)) { Toggle(Settings); }
}

void FHurtigValg::Toggle(FMenyInnstillinger& Settings)
{
	if (Settings.DamageNumbers == EMenyskadetall::Off)
	{
		Settings.DamageNumbers = Shown;
		return;
	}
	Shown = Settings.DamageNumbers;
	Settings.DamageNumbers = EMenyskadetall::Off;
}
