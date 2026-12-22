#include "../Meny/MenyPeker.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPekerBilderTest, "Hordespill.Meny.Musepeker", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FPekerBilderTest::RunTest(const FString&)
{
	struct FScale
	{
		const TCHAR* Suffix;
		int32 Size;
	};
	const FScale Scales[] = { { TEXT(""), 48 }, { TEXT("@1.25x"), 60 }, { TEXT("@1.5x"), 72 }, { TEXT("@2x"), 96 } };
	for (const TCHAR* Name : { MenyPeker::Dark, MenyPeker::Bright })
	{
		for (const FScale& Scale : Scales)
		{
			const FString File = FPaths::ProjectContentDir() / FString(Name) + Scale.Suffix + TEXT(".png");
			TArray<uint8> Bytes;
			// En peker fra Git LFS som ikke er hentet, er en liten tekstfil.
			if (!TestTrue(File + TEXT(" finnes"), FFileHelper::LoadFileToArray(Bytes, *File) && Bytes.Num() > 24 && Bytes[1] == 'P' && Bytes[2] == 'N' && Bytes[3] == 'G')) { continue; }
			TestEqual(File + TEXT(" har riktig bredde"), Bytes[18] * 256 + Bytes[19], Scale.Size);
			TestEqual(File + TEXT(" har riktig hoeyde"), Bytes[22] * 256 + Bytes[23], Scale.Size);
		}
	}
	TestFalse(TEXT("Den ene er ikke starten paa den andre"), FString(MenyPeker::Bright).StartsWith(MenyPeker::Dark) || FString(MenyPeker::Dark).StartsWith(MenyPeker::Bright));
	TestTrue(TEXT("Klikket treffer inne i bildet"), MenyPeker::HotSpot.X > 0.0 && MenyPeker::HotSpot.X < 0.5 && MenyPeker::HotSpot.Y > 0.0 && MenyPeker::HotSpot.Y < 0.5);
	return true;
}

#endif
