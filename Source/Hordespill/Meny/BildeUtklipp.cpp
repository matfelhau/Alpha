#include "BildeUtklipp.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

FDelebilde FDelebilde::Crop(const FIntRect& Area) const
{
	FDelebilde Out;
	const int32 Left = FMath::Clamp(Area.Min.X, 0, Width);
	const int32 Top = FMath::Clamp(Area.Min.Y, 0, Height);
	const int32 Right = FMath::Clamp(Area.Max.X, 0, Width);
	const int32 Bottom = FMath::Clamp(Area.Max.Y, 0, Height);
	if (!IsValid() || Right <= Left || Bottom <= Top) { return Out; }
	Out.Width = Right - Left;
	Out.Height = Bottom - Top;
	Out.Pixels.Reserve(Out.Width * Out.Height);
	for (int32 Y = Top; Y < Bottom; ++Y) { Out.Pixels.Append(Pixels.GetData() + Y * Width + Left, Out.Width); }
	for (FColor& Pixel : Out.Pixels) { Pixel.A = 255; }
	return Out;
}

bool BildeUtklipp::Copy(const FDelebilde& Image)
{
#if PLATFORM_WINDOWS
	if (!Image.IsValid()) { return false; }
	const SIZE_T PixelBytes = static_cast<SIZE_T>(Image.Pixels.Num()) * sizeof(FColor);
	HGLOBAL Memory = ::GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + PixelBytes);
	if (!Memory) { return false; }
	uint8* Data = static_cast<uint8*>(::GlobalLock(Memory));
	if (!Data)
	{
		::GlobalFree(Memory);
		return false;
	}
	BITMAPINFOHEADER Header = {};
	Header.biSize = sizeof(BITMAPINFOHEADER);
	Header.biWidth = Image.Width;
	Header.biHeight = Image.Height;
	Header.biPlanes = 1;
	Header.biBitCount = 32;
	Header.biCompression = BI_RGB;
	FMemory::Memcpy(Data, &Header, sizeof(Header));
	// Windows vil ha den nederste raden foerst. FColor ligger alt som blaa, groenn, roed.
	uint8* Row = Data + sizeof(Header);
	const SIZE_T RowBytes = static_cast<SIZE_T>(Image.Width) * sizeof(FColor);
	for (int32 Y = Image.Height - 1; Y >= 0; --Y, Row += RowBytes) { FMemory::Memcpy(Row, Image.Pixels.GetData() + Y * Image.Width, RowBytes); }
	::GlobalUnlock(Memory);
	if (!::OpenClipboard(::GetActiveWindow()))
	{
		::GlobalFree(Memory);
		return false;
	}
	::EmptyClipboard();
	// Gaar det bra, eier Windows minnet etterpaa.
	const bool bDone = ::SetClipboardData(CF_DIB, Memory) != nullptr;
	::CloseClipboard();
	if (!bDone) { ::GlobalFree(Memory); }
	return bDone;
#else
	return false;
#endif
}
