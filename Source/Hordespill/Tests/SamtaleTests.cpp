#include "../Meny/Figursider/Samtaleside.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SamtaleTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FReplikk Say(const TCHAR* Who, const TCHAR* Text)
	{
		FReplikk Line;
		Line.Figure.Id = Who;
		Line.Text = Text;
		return Line;
	}

	FReplikk Ask(const TCHAR* Who, const TCHAR* Text)
	{
		FReplikk Line = Say(Who, Text);
		Line.Replies = { TEXT("Yes"), TEXT("No") };
		Line.Answers = { TEXT("Good"), TEXT("") };
		return Line;
	}

	/** Det samtalen har meldt fra om. */
	struct FHeard
	{
		TArray<int32> Lines;
		TArray<int32> Choices;
		int32 Done = 0;
		bool bSkipped = false;
	};

	FSamtaleside Make(const TArray<FReplikk>& Lines, FHeard& Heard)
	{
		return FSamtaleside(Lines, [&Heard](int32 Line, int32 Choice) { Heard.Lines.Add(Line); Heard.Choices.Add(Choice); }, [&Heard](bool bSkipped) { ++Heard.Done; Heard.bSkipped = bSkipped; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSamtaleFlowTest, "Hordespill.Samtale.Replikker", SamtaleTest::Flags)
bool FSamtaleFlowTest::RunTest(const FString&)
{
	using namespace SamtaleTest;
	FHeard Heard;
	FSamtaleside Page = Make({ Say(TEXT("juniper"), TEXT("One")), Ask(TEXT("aurora"), TEXT("Two")), Say(TEXT("juniper"), TEXT("Three")) }, Heard);
	TestTrue(TEXT("Den foerste snakker"), Page.GetSpeaker() == FName(TEXT("juniper")) && Page.GetText() == TEXT("One"));
	TestEqual(TEXT("Uten svar er det en knapp"), Page.GetFields().Num(), 1);
	Page.Key(ESidetast::Confirm);
	TestTrue(TEXT("Saa den neste"), Page.GetSpeaker() == FName(TEXT("aurora")));
	TestEqual(TEXT("Begge svarene kan klikkes"), Page.GetFields().Num(), 2);
	Page.Press(Page.GetFields()[0]);
	TestTrue(TEXT("Hun svarer paa valget"), Page.GetText() == TEXT("Good") && Page.GetLine() == 1);
	TestTrue(TEXT("Svaret er meldt en gang"), Heard.Lines == TArray<int32>({ 1 }) && Heard.Choices == TArray<int32>({ 0 }));
	Page.Key(ESidetast::Confirm);
	TestTrue(TEXT("Siste replikk"), Page.GetText() == TEXT("Three") && Heard.Done == 0);
	Page.Key(ESidetast::Confirm);
	Page.Key(ESidetast::Confirm);
	Page.Key(ESidetast::Back);
	TestTrue(TEXT("Ferdig en gang, uten aa hoppe over"), Heard.Done == 1 && !Heard.bSkipped);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSamtaleSkipTest, "Hordespill.Samtale.HoppeOver", SamtaleTest::Flags)
bool FSamtaleSkipTest::RunTest(const FString&)
{
	using namespace SamtaleTest;
	{
		FHeard Heard;
		FSamtaleside Page = Make({ Say(TEXT("juniper"), TEXT("One")), Say(TEXT("juniper"), TEXT("Two")) }, Heard);
		TestTrue(TEXT("Esc hoerer til samtalen"), Page.Key(ESidetast::Back));
		TestTrue(TEXT("Hopper over resten"), Heard.Done == 1 && Heard.bSkipped);
	}
	{
		FHeard Heard;
		FSamtaleside Page = Make({ Ask(TEXT("juniper"), TEXT("One")) }, Heard);
		Page.Key(ESidetast::Back);
		TestTrue(TEXT("Et spoersmaal uten svar er hoppet over, og ingen svar er meldt"), Heard.bSkipped && Heard.Choices.Num() == 0);
	}
	{
		FHeard Heard;
		FSamtaleside Page = Make({ Ask(TEXT("juniper"), TEXT("One")) }, Heard);
		Page.Key(ESidetast::Up);
		Page.Key(ESidetast::Confirm);
		TestTrue(TEXT("Et svar hun ikke sier noe til, gaar rett videre"), Heard.Done == 1 && !Heard.bSkipped && Heard.Choices == TArray<int32>({ 1 }));
	}
	FHeard Heard;
	TArray<FReplikk> Many;
	for (int32 Index = 0; Index < FSamtaleside::MaxLines + 3; ++Index) { Many.Add(Say(TEXT("juniper"), TEXT("More"))); }
	FSamtaleside Page = Make(Many, Heard);
	for (int32 Index = 0; Index < FSamtaleside::MaxLines; ++Index)
	{
		TestEqual(TEXT("Ikke ferdig foer den siste"), Heard.Done, 0);
		Page.Key(ESidetast::Confirm);
	}
	TestEqual(TEXT("Aldri mer enn fire"), Heard.Done, 1);

	FHeard Silent;
	FSamtaleside Empty = Make({}, Silent);
	TestTrue(TEXT("En tom samtale taaler alt"), Empty.GetSpeaker().IsNone() && Empty.GetText().IsEmpty());
	Empty.Key(ESidetast::Confirm);
	TestEqual(TEXT("Og er ferdig"), Silent.Done, 1);
	return true;
}

#endif
