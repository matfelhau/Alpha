#include "MenyTaster.h"

namespace
{
	/** Navnene i filen. Kan ikke endres uten at spilleren mister valgene sine. */
	const TCHAR* const ActionNames[FMenyTaster::Num] = { TEXT("Up"), TEXT("Left"), TEXT("Down"), TEXT("Right"), TEXT("Ability1"), TEXT("Ability2"), TEXT("Helper1"), TEXT("Helper2"), TEXT("Training"), TEXT("Pause"), TEXT("Restart") };
	const TCHAR* const PadPrefix = TEXT("Pad");
}

FMenyTaster::FMenyTaster()
{
	const FKey Defaults[Num][2] = {
		{ EKeys::W, EKeys::Invalid },
		{ EKeys::A, EKeys::Invalid },
		{ EKeys::S, EKeys::Invalid },
		{ EKeys::D, EKeys::Invalid },
		{ EKeys::Q, EKeys::Gamepad_LeftShoulder },
		{ EKeys::E, EKeys::Gamepad_RightShoulder },
		{ EKeys::F, EKeys::Gamepad_LeftTrigger },
		{ EKeys::C, EKeys::Gamepad_RightTrigger },
		{ EKeys::T, EKeys::Gamepad_Special_Left },
		{ EKeys::Escape, EKeys::Gamepad_Special_Right },
		{ EKeys::R, EKeys::Gamepad_DPad_Down },
	};
	for (int32 Action = 0; Action < Num; ++Action)
	{
		for (int32 Device = 0; Device < 2; ++Device) { Keys[Action][Device] = Defaults[Action][Device]; }
	}
}

bool FMenyTaster::CanUse(EMenytast Action, bool bPad, const FKey& Key)
{
	if (Action >= EMenytast::Count || !CanRebind(Action, bPad)) { return false; }
	if (!Key.IsValid() || Key.IsGamepadKey() != bPad || Key.IsMouseButton() || Key.IsTouch() || Key.IsAxis1D() || Key.IsAxis2D() || Key.IsAxis3D()) { return false; }
	// Alt og Windows-tasten tilhoerer vinduet, og stikkene er bevegelse.
	if (Key == EKeys::LeftAlt || Key == EKeys::RightAlt || Key == EKeys::LeftCommand || Key == EKeys::RightCommand || Key.ToString().Contains(TEXT("Stick_"))) { return false; }
	// Esc pauser alltid, og kan ikke bety noe annet i tillegg.
	return Key != EKeys::Escape || Action == EMenytast::Pause;
}

bool FMenyTaster::Set(EMenytast Action, bool bPad, const FKey& Key)
{
	if (!CanUse(Action, bPad, Key)) { return false; }
	const int32 Device = bPad ? 1 : 0;
	const int32 Mine = static_cast<int32>(Action);
	for (int32 Other = 0; Other < Num; ++Other)
	{
		if (Other == Mine || Keys[Other][Device] != Key) { continue; }
		if (!CanUse(static_cast<EMenytast>(Other), bPad, Keys[Mine][Device])) { return false; }
		Keys[Other][Device] = Keys[Mine][Device];
	}
	Keys[Mine][Device] = Key;
	return true;
}

bool FMenyTaster::IsUsed(const FKey& Key) const
{
	for (const FKey (&Pair)[2] : Keys)
	{
		if (Pair[0] == Key || Pair[1] == Key) { return true; }
	}
	return false;
}

bool FMenyTaster::IsDefault() const
{
	return Save().Num() == 0;
}

FString FMenyTaster::GetName(const FKey& Key)
{
	struct FShort
	{
		FKey Key;
		const TCHAR* Name;
	};
	static const FShort Shorts[] = {
		{ EKeys::Escape, TEXT("Esc") },
		{ EKeys::SpaceBar, TEXT("Space") },
		{ EKeys::Gamepad_LeftShoulder, TEXT("LB") },
		{ EKeys::Gamepad_RightShoulder, TEXT("RB") },
		{ EKeys::Gamepad_LeftTrigger, TEXT("LT") },
		{ EKeys::Gamepad_RightTrigger, TEXT("RT") },
		{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A") },
		{ EKeys::Gamepad_FaceButton_Right, TEXT("B") },
		{ EKeys::Gamepad_FaceButton_Left, TEXT("X") },
		{ EKeys::Gamepad_FaceButton_Top, TEXT("Y") },
		{ EKeys::Gamepad_Special_Right, TEXT("Menu") },
		{ EKeys::Gamepad_Special_Left, TEXT("View") },
		{ EKeys::Gamepad_LeftThumbstick, TEXT("LS") },
		{ EKeys::Gamepad_RightThumbstick, TEXT("RS") },
		{ EKeys::Gamepad_DPad_Up, TEXT("D-pad up") },
		{ EKeys::Gamepad_DPad_Down, TEXT("D-pad down") },
		{ EKeys::Gamepad_DPad_Left, TEXT("D-pad left") },
		{ EKeys::Gamepad_DPad_Right, TEXT("D-pad right") },
	};
	if (!Key.IsValid()) { return FString(); }
	for (const FShort& Short : Shorts) { if (Short.Key == Key) { return Short.Name; } }
	return Key.GetDisplayName(false).ToString();
}

FString FMenyTaster::GetMoveNames() const
{
	FString Together;
	FString Apart;
	bool bShort = true;
	for (const EMenytast Action : { EMenytast::Up, EMenytast::Left, EMenytast::Down, EMenytast::Right })
	{
		const FString Name = GetName(Action, false);
		bShort &= Name.Len() == 1;
		Together += Name;
		Apart += Apart.IsEmpty() ? Name : TEXT(" ") + Name;
	}
	return bShort ? Together : Apart;
}

TArray<FString> FMenyTaster::Save() const
{
	TArray<FString> Lines;
	static const FMenyTaster Defaults;
	for (int32 Action = 0; Action < Num; ++Action)
	{
		for (int32 Device = 0; Device < 2; ++Device)
		{
			if (Keys[Action][Device] == Defaults.Keys[Action][Device]) { continue; }
			Lines.Add(FString::Printf(TEXT("%s%s=%s"), Device == 1 ? PadPrefix : TEXT(""), ActionNames[Action], *Keys[Action][Device].GetFName().ToString()));
		}
	}
	return Lines;
}

void FMenyTaster::Load(const TArray<FString>& Lines)
{
	*this = FMenyTaster();
	FMenyTaster Read = *this;
	for (const FString& Line : Lines)
	{
		FString Name;
		FString Value;
		if (!Line.Split(TEXT("="), &Name, &Value)) { continue; }
		const bool bPad = Name.RemoveFromStart(PadPrefix);
		for (int32 Action = 0; Action < Num; ++Action)
		{
			if (Name != ActionNames[Action]) { continue; }
			const FKey Key(*Value);
			if (CanUse(static_cast<EMenytast>(Action), bPad, Key)) { Read.Keys[Action][bPad ? 1 : 0] = Key; }
		}
	}
	// To like taster kan bare komme av at filen er redigert for haand. Da gjelder standarden.
	for (int32 Device = 0; Device < 2; ++Device)
	{
		for (int32 A = 0; A < Num; ++A)
		{
			for (int32 B = A + 1; B < Num; ++B)
			{
				if (Read.Keys[A][Device].IsValid() && Read.Keys[A][Device] == Read.Keys[B][Device]) { return; }
			}
		}
	}
	*this = Read;
}
