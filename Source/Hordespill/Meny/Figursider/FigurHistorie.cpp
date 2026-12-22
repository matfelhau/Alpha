#include "FigurHistorie.h"

TConstArrayView<FFigurHistorie> FigurHistorie::All()
{
	static const FFigurHistorie Stories[] = {
		{ TEXT("aurora"), TEXT("Pick a colour. I will do the rest."), TEXT("Sunrise, new songs, long walks"), TEXT("Being told to choose only one"), {
			TEXT("Aurora woke up in the meadow with light in her hands and no memory of who gave it to her. She has asked every flower since. None of them will say."),
			TEXT("Fire came first. It scared her, so she held it closer. She says that is how you make friends with most things."),
			TEXT("The other elements answered only when she stopped shouting for them. Now she listens before every fight, even when there is no time to listen."),
			TEXT("At dawn all her elements shine at once, just for a breath. She thinks somebody is waving at her. One day she will wave back.") } },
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
		{ TEXT("tamsin"), TEXT("Stand back. Or do not. Your choice."), TEXT("Bonfires, spicy food, racing"), TEXT("Waiting her turn"), {
			TEXT("Tamsin was the fastest runner in a village that no longer has a name. She remembers it anyway, and says it out loud before every fight."),
			TEXT("When the horde burned the village down, she walked back through the ashes barefoot. One ember was still warm. She has been carrying it ever since."),
			TEXT("She learned to kick because her hands were full. There were children to carry, and a door that would not open. It opened."),
			TEXT("People ask when she will stop running. When everyone is behind me, she says, and nothing is. She slows down only when you walk beside her.") } },
		{ TEXT("clementine"), TEXT("Sit down. The sun is not going anywhere."), TEXT("Honey, open windows, naps"), TEXT("Goodbyes"), {
			TEXT("Maya opens every window she walks past. She says the sun gets lonely if nobody lets it in."),
			TEXT("The horde came to her door once. She had just baked, so she offered them some. They did not say thank you, and she has been a little cross about it ever since."),
			TEXT("Her gardens grow in a circle because that is how friends sit. Anyone tired may step inside. Anything unkind has to wait at the edge."),
			TEXT("She keeps the last hour of a perfect summer day in a small glass jar. She is saving it for someone. Lately she looks at you when she says it.") } },
		{ TEXT("isolde"), TEXT("Listen. The rain is counting for us."), TEXT("Snowfall, long letters, cold tea"), TEXT("Slammed doors"), {
			TEXT("Cinderella left the ball before midnight and never told anyone why. The lake outside had started to sing, and she was the only one who heard it."),
			TEXT("She walked around the water once to listen. When she came back to where she began, the whole lake stood still and waited for her to speak."),
			TEXT("The horde does not frighten her. It is loud, and loud things are easy to find. What she minds is the mud on the hem of her dress."),
			TEXT("She writes a letter every winter and lets the river take it. This year she wrote your name on the front.") } },
		{ TEXT("sable"), TEXT("You are late. So am I."), TEXT("Night trains, dark tea, card games"), TEXT("Mirrors, small talk"), {
			TEXT("Sable owes the night five seconds. She borrowed them once to pull a stranger out of the road, and she has been paying them back ever since."),
			TEXT("She counts under her breath when she fights. Nobody has asked what happens when she reaches five. Everyone has seen it."),
			TEXT("Her watch stopped years ago, and she still wears it. It is right twice a day, she says, which is more than most people."),
			TEXT("She always leaves before you wake. This morning there were two cups on the table, and hers was still warm.") } },
		{ TEXT("odette"), TEXT("Hold still. I am almost done with you."), TEXT("Fresh paper, old maps, rain on the roof"), TEXT("Erasers, unfinished endings"), {
			TEXT("She drew the meadow long before she ever saw it. Every flower was in the right place. Only the horde was missing from the page."),
			TEXT("Her first drawing that moved was a cat. It stayed for a week, ate nothing, and left small black paw prints on every book she owns."),
			TEXT("She keeps a red pen for things that should not be. She does not like to use it. Lately she has had to buy a second one."),
			TEXT("The last page of her book is empty, and she is in no hurry to fill it. She only asked you which side of the bench you prefer.") } },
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
