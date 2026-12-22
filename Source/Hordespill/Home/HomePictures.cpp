#include "HomePictures.h"

#include "Engine/Texture2D.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/SlateBrush.h"

namespace
{
	TUniquePtr<FSlateBrush> Load(const FString& File)
	{
		// -HordeReserve er til bilder som kan deles.
		static const bool bHidden = FParse::Param(FCommandLine::Get(), TEXT("HordeReserve"));
		FImage Image;
		if (bHidden || !FPaths::FileExists(File) || !FImageUtils::LoadImage(*File, Image)) { return nullptr; }
		UTexture2D* Texture = FImageUtils::CreateTexture2DFromImage(Image);
		if (!Texture) { return nullptr; }
		// Slate holder ikke paa teksturen selv.
		Texture->AddToRoot();
		TUniquePtr<FSlateBrush> Brush = MakeUnique<FSlateBrush>();
		Brush->SetResourceObject(Texture);
		Brush->ImageSize = FVector2f(static_cast<float>(Image.SizeX), static_cast<float>(Image.SizeY));
		Brush->DrawAs = ESlateBrushDrawType::Image;
		return Brush;
	}

	const FSlateBrush* Find(const FString& Name)
	{
		static TMap<FString, TUniquePtr<FSlateBrush>> Loaded;
		if (const TUniquePtr<FSlateBrush>* Known = Loaded.Find(Name)) { return Known->Get(); }
		return Loaded.Add(Name, Load(FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Meny") / Name))).Get();
	}
}

const FSlateBrush* HomePictures::FindPortrait(FName Character)
{
	if (Character.IsNone()) { return nullptr; }
	const FSlateBrush* Large = Find(TEXT("Portrett/") + Character.ToString() + TEXT("_large.png"));
	return Large ? Large : Find(TEXT("Portrett/") + Character.ToString() + TEXT(".png"));
}

const FSlateBrush* HomePictures::FindVersion(const FString& Version)
{
	return Version.IsEmpty() ? nullptr : Find(TEXT("Nytt/") + Version + TEXT(".jpg"));
}

const FSlateBrush* HomePictures::FindStory(const TCHAR* Name)
{
	return Find(FString(TEXT("Story/")) + Name + TEXT(".jpg"));
}
