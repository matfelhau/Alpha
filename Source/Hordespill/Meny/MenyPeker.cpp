#include "MenyPeker.h"

#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"

bool MenyPeker::Load(UGameViewportClient& Viewport)
{
	const bool bDark = Viewport.SetHardwareCursor(EMouseCursor::Default, FName(Dark), HotSpot);
	const bool bBright = Viewport.SetHardwareCursor(EMouseCursor::Hand, FName(Bright), HotSpot);
	return bDark && bBright;
}

void MenyPeker::Refresh(UGameViewportClient& Viewport)
{
	if (Viewport.Viewport) { Viewport.MouseEnter(Viewport.Viewport, 0, 0); }
}
