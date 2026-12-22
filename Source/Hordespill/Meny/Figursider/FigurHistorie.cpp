#include "FigurHistorie.h"

TConstArrayView<FFigurHistorie> FigurHistorie::All()
{
	static const FFigurHistorie Stories[] = {
		{ TEXT("aurora"), TEXT("Pick a colour. I will do the rest."), TEXT("Sunrise, new songs, long walks"), TEXT("Being told to choose only one"), {
			TEXT("Aurora woke up in the meadow with three elements in her hands and no memory of who gave them to her. She has asked every flower since. None of them will say."),
			TEXT("Fire came first. It scared her, so she held it closer. She says that is how you make friends with most things."),
			TEXT("Sound and Bloom answered only when she stopped shouting for them. Now she listens before every fight, even when there is no time to listen."),
			TEXT("At dawn all three elements shine at once, just for a breath. She thinks somebody is waving at her. One day she will wave back.") } },
		{ TEXT("lyric"), TEXT("If you can hear me, you are already dancing."), TEXT("Loud rooms, late nights, encores"), TEXT("Silence, soft drums"), {
			TEXT("Lyric Valentine played her first show to an empty room. She bowed anyway, and promised the chairs she would be back."),
			TEXT("The night the horde came, her amplifier was the only light left in town. She turned it up, and the shadows took one step back. So she turned it up again."),
			TEXT("Heartbreaker is the third guitar with that name. The first two did not survive the chorus. She keeps one string from each around her wrist."),
			TEXT("There is one song she never plays for a crowd. It is slow and quiet, and it is about the empty room. She will play it for you.") } },
		{ TEXT("juniper"), TEXT("Everything grows back, if you are patient."), TEXT("Rain, quiet mornings"), TEXT("Trampled flowers"), {
			TEXT("Juniper Vale kept a garden at the edge of the woods, and the garden kept her. She knew every root by name."),
			TEXT("The horde crossed it in a single night. In the morning she found one white flower still standing. She put it in her hat and went after them."),
			TEXT("People think Last Harvest is a weapon. She insists it is a garden tool. She has only ever used it on weeds, she says. Some weeds are just taller."),
			TEXT("Wherever she has fought, the meadow is thicker the next spring. She has started leaving a bench in each of them. There is always room for two.") } },
	};
	return Stories;
}

const FFigurHistorie* FigurHistorie::Find(FName Figure)
{
	for (const FFigurHistorie& Story : All())
	{
		if (Figure == Story.Figure) { return &Story; }
	}
	return nullptr;
}
