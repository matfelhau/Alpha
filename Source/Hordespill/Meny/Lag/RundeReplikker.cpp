#include "LagRegler.h"

namespace RundeReplikkerPriv
{
	constexpr int32 PerEvent = 2;

	struct FVoice
	{
		const TCHAR* Figure;
		const TCHAR* Lines[static_cast<int32>(EReplikk::Count)][PerEvent];
	};

	/** Den foerste gjelder alle som ikke har egne. Rekkefoelgen er bossen kommer, lite liv, bossen falt. */
	const FVoice Voices[] = {
		{ TEXT(""), {
			{ TEXT("Something big is coming."), TEXT("Here comes another one.") },
			{ TEXT("That was too close."), TEXT("I need some room.") },
			{ TEXT("It's down. Keep moving."), TEXT("One less to worry about.") } } },
		{ TEXT("aurora"), {
			{ TEXT("Something big is coming.\nStay close to me."), TEXT("I can feel it from here.\nGet ready.") },
			{ TEXT("Not yet. I can still\nhold them."), TEXT("I've had worse mornings.") },
			{ TEXT("And that's the dawn."), TEXT("See? Nothing the light\ncan't handle.") } } },
		{ TEXT("lyric"), {
			{ TEXT("Here comes the headliner."), TEXT("Big entrance.\nLet's see if it can play.") },
			{ TEXT("Okay, that hit was\noff-beat."), TEXT("I'm not done\nwith this set.") },
			{ TEXT("Thank you, goodnight!"), TEXT("No encore for you.") } } },
		{ TEXT("juniper"), {
			{ TEXT("Something heavy is\ntrampling my garden."), TEXT("Oh, you'll make\nlovely compost.") },
			{ TEXT("Careful. I bruise easily."), TEXT("A little trim never\nhurt anyone. Ow.") },
			{ TEXT("Rest now. Something\nprettier will grow here."), TEXT("A fine harvest.") } } },
	};
}

const TCHAR* RundeReplikker::Get(const TCHAR* Figure, EReplikk Event, int32 Turn)
{
	using namespace RundeReplikkerPriv;
	if (Event == EReplikk::Count) { return TEXT(""); }
	const FVoice* Voice = &Voices[0];
	for (const FVoice& Other : Voices)
	{
		if (FCString::Stricmp(Other.Figure, Figure) == 0) { Voice = &Other; }
	}
	return Voice->Lines[static_cast<int32>(Event)][FMath::Max(0, Turn) % PerEvent];
}
