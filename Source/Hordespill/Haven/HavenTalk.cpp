#include "HavenTalk.h"

TConstArrayView<FHavenTalk> HavenTalk::All()
{
	using EMoment = EHavenMoment;
	constexpr int32 Library = static_cast<int32>(EHavenPlace::Library);
	constexpr int32 Stage = static_cast<int32>(EHavenPlace::Stage);
	constexpr int32 Workshop = static_cast<int32>(EHavenPlace::Workshop);
	static const FHavenTalk Talks[] =
	{
		{ TEXT("aurora.hello"), TEXT("aurora"), EMoment::Always, 0, TEXT(""), TEXT("You came back. I left the light on, just in case."),
			{ TEXT("I saw it from far away."), TEXT("Which light?") }, { TEXT("Good. Then it works."), TEXT("All of them. I could not choose.") } },
		{ TEXT("aurora.boss"), TEXT("aurora"), EMoment::BossWins, 1, TEXT(""), TEXT("It was so big, and then it was just quiet. Were you scared?"),
			{ TEXT("Terrified."), TEXT("Not with you there.") }, { TEXT("Me too. Let us be scared together next time."), TEXT("Oh. Now I am glowing. Do not look.") } },
		{ TEXT("aurora.wish"), TEXT("aurora"), EMoment::Wish, 0, TEXT("WishAurora1"), TEXT("Five of them! I put a flower down for each one. Is that strange?"),
			{ TEXT("No. It is kind."), TEXT("A little.") }, { TEXT("Somebody has to be."), TEXT("I like a little strange.") } },
		{ TEXT("aurora.close"), TEXT("aurora"), EMoment::RunsWith, 8, TEXT(""), TEXT("I know which way you will run before you do. When did that happen?"),
			{ TEXT("Slowly."), TEXT("You are reading my mind.") }, { TEXT("The best things do."), TEXT("Then think of something nice.") } },

		{ TEXT("lyric.hello"), TEXT("lyric"), EMoment::Always, 0, TEXT(""), TEXT("Be honest. Is it too loud?"),
			{ TEXT("I can still hear you."), TEXT("My ears are ringing.") }, { TEXT("Then it is not finished."), TEXT("That is called harmony.") } },
		{ TEXT("lyric.long"), TEXT("lyric"), EMoment::LongestRun, 300, TEXT(""), TEXT("Five whole minutes out there! That is a real set."),
			{ TEXT("Ready for an encore?"), TEXT("I need to sit down.") }, { TEXT("I was born ready. Two minutes. I need a snack."), TEXT("Sit. I will play you something slow.") } },
		{ TEXT("lyric.wish"), TEXT("lyric"), EMoment::Wish, 0, TEXT("WishLyric1"), TEXT("Two thousand! That is a full house. Nobody clapped, but still."),
			{ TEXT("I clapped."), TEXT("They ran for the door.") }, { TEXT("I heard you. You were off the beat."), TEXT("Best exit music I ever wrote.") } },
		{ TEXT("lyric.stage"), TEXT("lyric"), EMoment::Place, Stage, TEXT(""), TEXT("You built me a stage. An actual stage. With a front row."),
			{ TEXT("Front row is mine."), TEXT("Keep it down after ten.") }, { TEXT("Always. I will put your name on the chair."), TEXT("I will keep it down. Down in the key of G.") } },
		{ TEXT("lyric.close"), TEXT("lyric"), EMoment::RunsWith, 8, TEXT(""), TEXT("I wrote a new one. It has you in the second verse."),
			{ TEXT("Only the second?"), TEXT("Can I hear it?") }, { TEXT("The chorus is about you too. Do not get smug."), TEXT("Tonight. When everybody else is asleep.") } },

		{ TEXT("juniper.hello"), TEXT("juniper"), EMoment::Always, 0, TEXT(""), TEXT("You tracked mud on my lilies."),
			{ TEXT("Sorry. I\u2019ll plant new ones."), TEXT("It was Lyric.") }, { TEXT("I will hold you to that. Bring gloves."), TEXT("Her boots have yellow soles. Try again.") } },
		{ TEXT("juniper.wish"), TEXT("juniper"), EMoment::Wish, 0, TEXT("WishJuniper1"), TEXT("Five hundred flowers. I counted them twice, because I wanted to."),
			{ TEXT("What will you do with them?"), TEXT("I helped a little.") }, { TEXT("Leave them where they are. That is the point."), TEXT("You did. The tall one by the door is yours.") } },
		{ TEXT("juniper.workshop"), TEXT("juniper"), EMoment::Place, Workshop, TEXT(""), TEXT("A workshop. Good. My garden tool has a dent in it."),
			{ TEXT("That is a scythe."), TEXT("What did you hit?") }, { TEXT("It is a garden tool with ambitions."), TEXT("A weed. A very tall weed.") } },
		{ TEXT("juniper.close"), TEXT("juniper"), EMoment::RunsWith, 8, TEXT(""), TEXT("I put a bench under the big tree. It is meant for two."),
			{ TEXT("Is it for us?"), TEXT("Who else is coming?") }, { TEXT("I was hoping you would ask."), TEXT("Nobody. That is why I like it.") } },

		{ TEXT("tamsin.hello"), TEXT("tamsin"), EMoment::Always, 0, TEXT(""), TEXT("Race you to the gate. Loser cooks."),
			{ TEXT("Go!"), TEXT("I would rather cook.") }, { TEXT("Ha! I was already halfway there."), TEXT("Clever. I would have burned it anyway.") } },
		{ TEXT("tamsin.wish"), TEXT("tamsin"), EMoment::Wish, 0, TEXT("WishTamsin1"), TEXT("A thousand. And not one of them got past us."),
			{ TEXT("Nobody gets past you."), TEXT("My legs hurt.") }, { TEXT("That is the whole idea."), TEXT("Good. That means you kept up.") } },
		{ TEXT("tamsin.close"), TEXT("tamsin"), EMoment::RunsWith, 8, TEXT(""), TEXT("I walked here today. Walked. Do not tell anyone."),
			{ TEXT("Your secret is safe."), TEXT("Were you tired?") }, { TEXT("It was nice. I saw things."), TEXT("No. I wanted it to take longer.") } },

		{ TEXT("isolde.hello"), TEXT("isolde"), EMoment::Always, 0, TEXT(""), TEXT("Shut the door gently, please. The rain has just started talking."),
			{ TEXT("What does it say?"), TEXT("Sorry.") }, { TEXT("Mostly your name. It is very dull about it."), TEXT("You are forgiven. Come and listen.") } },
		{ TEXT("isolde.library"), TEXT("isolde"), EMoment::Place, Library, TEXT(""), TEXT("A room where everyone must whisper. You built it for me, did you not?"),
			{ TEXT("Of course."), TEXT("It is for the books.") }, { TEXT("Then I shall read you something. Quietly."), TEXT("The books and I will share.") } },
		{ TEXT("isolde.wish"), TEXT("isolde"), EMoment::Wish, 0, TEXT("WishIsolde1"), TEXT("Forty Thornbacks, and my hem is finally safe. I am in your debt."),
			{ TEXT("No debt at all."), TEXT("It is a very nice hem.") }, { TEXT("Then have some tea. It is only slightly cold."), TEXT("I sewed it myself. You may admire it for a moment.") } },
		{ TEXT("isolde.close"), TEXT("isolde"), EMoment::RunsWith, 8, TEXT(""), TEXT("It is past midnight, and I am still here. You may draw your own conclusions."),
			{ TEXT("You like it here."), TEXT("You lost a shoe?") }, { TEXT("I do. Please do not make a fuss."), TEXT("Both, in fact. The grass is lovely.") } },

		{ TEXT("sable.hello"), TEXT("sable"), EMoment::Always, 0, TEXT(""), TEXT("Your clock is wrong. I could fix it. Later."),
			{ TEXT("How much later?"), TEXT("I like it wrong.") }, { TEXT("You will know when it happens."), TEXT("So do I. Leave it.") } },
		{ TEXT("sable.both"), TEXT("sable"), EMoment::BothBosses, 0, TEXT(""), TEXT("Both of them in one night. I had to borrow some time to believe it."),
			{ TEXT("Did you give it back?"), TEXT("We were quick.") }, { TEXT("Most of it."), TEXT("We were exactly on time. That is rare for me.") } },
		{ TEXT("sable.wish"), TEXT("sable"), EMoment::Wish, 0, TEXT("WishSable1"), TEXT("Three of them, just as I asked. You are more reliable than my watch."),
			{ TEXT("Your watch has stopped."), TEXT("I aim to please.") }, { TEXT("Exactly my point."), TEXT("Careful. I might ask for something again.") } },
		{ TEXT("sable.close"), TEXT("sable"), EMoment::RunsWith, 8, TEXT(""), TEXT("I made two cups of tea this morning. By accident."),
			{ TEXT("I will take one."), TEXT("By accident?") }, { TEXT("It is dark. Like the good ones."), TEXT("Drink it before I change my mind.") } },

		{ TEXT("clementine.hello"), TEXT("clementine"), EMoment::Always, 0, TEXT(""), TEXT("Sit! There is cake. It is only a little bit burned."),
			{ TEXT("The best kind."), TEXT("How little?") }, { TEXT("I knew I liked you."), TEXT("We call it caramel now.") } },
		{ TEXT("clementine.wish"), TEXT("clementine"), EMoment::Wish, 0, TEXT("WishClementine1"), TEXT("Three hundred Skitters! That will teach them to touch my windowsill."),
			{ TEXT("Was it the cake?"), TEXT("They looked hungry.") }, { TEXT("It was lemon. LEMON."), TEXT("Oh no. Now I feel bad. I will bake them one.") } },
		{ TEXT("clementine.close"), TEXT("clementine"), EMoment::RunsWith, 8, TEXT(""), TEXT("I opened your window this morning. I hope that is all right."),
			{ TEXT("It smelled like summer."), TEXT("It was very early.") }, { TEXT("I picked the good part of it for you."), TEXT("The sun was already up. It asked for you.") } },

		{ TEXT("odette.hello"), TEXT("odette"), EMoment::Always, 0, TEXT(""), TEXT("Do not move. No, too late. You blinked."),
			{ TEXT("Try again?"), TEXT("Can I see it?") }, { TEXT("I always do. I have a whole book of you blinking."), TEXT("When it is finished. So, never.") } },
		{ TEXT("odette.runs"), TEXT("odette"), EMoment::Runs, 10, TEXT(""), TEXT("I am drawing a map of everywhere you have been. I need more paper."),
			{ TEXT("Leave room at the edge."), TEXT("Is Haven on it?") }, { TEXT("I always do. That is where the good part goes."), TEXT("In the middle. Where else?") } },
		{ TEXT("odette.wish"), TEXT("odette"), EMoment::Wish, 0, TEXT("WishOdette1"), TEXT("Sixty Lampwisps gone from my margins. I can see the page again!"),
			{ TEXT("What will you draw now?"), TEXT("I liked the little lights.") }, { TEXT("You. Hold still this time."), TEXT("So did I. I kept one. A small one.") } },
		{ TEXT("odette.close"), TEXT("odette"), EMoment::RunsWith, 8, TEXT(""), TEXT("I lost my red pen, and I have stopped looking for it."),
			{ TEXT("You do not need it."), TEXT("The cat has it.") }, { TEXT("That is what I thought. Not here."), TEXT("Then the cat has excellent taste.") } },

		{ TEXT("luna.hello"), TEXT("luna"), EMoment::Always, 0, TEXT(""), TEXT("Is it all right if I stay for a while?"),
			{ TEXT("As long as you like."), TEXT("There is always room.") }, { TEXT("Then I will stay until the stars are out."), TEXT("I noticed. It is a good place.") } },
		{ TEXT("luna.wish"), TEXT("luna"), EMoment::Wish, 0, TEXT("WishLuna1"), TEXT("You made all those flowers just because I asked?"),
			{ TEXT("You asked nicely."), TEXT("They look good on you.") }, { TEXT("I will ask nicely more often."), TEXT("I put one in my hair. You noticed.") } },
		{ TEXT("vesper.hello"), TEXT("vesper"), EMoment::Always, 0, TEXT(""), TEXT("I took the long way home. I am glad there was a home at the end of it."),
			{ TEXT("Welcome back."), TEXT("How long was it?") }, { TEXT("Thank you. Say it again tomorrow."), TEXT("Long enough to miss this place.") } },
		{ TEXT("vesper.wish"), TEXT("vesper"), EMoment::Wish, 0, TEXT("WishVesper1"), TEXT("No more lances on the road home. I walked it twice, just because I could."),
			{ TEXT("Was it far?"), TEXT("I will walk with you next time.") }, { TEXT("Not anymore."), TEXT("Good. I will go slowly.") } },
	};
	return Talks;
}

bool HavenTalk::IsOpen(const FHavenTalk& Talk, const FHavenFacts& Facts, const FHavenBook& Book)
{
	switch (Talk.Moment)
	{
	case EHavenMoment::RunsWith:
	{
		const int32* Runs = Facts.RunsWith.Find(FName(Talk.Figure));
		return Runs && *Runs >= Talk.Value;
	}
	case EHavenMoment::Runs: return Facts.Runs >= Talk.Value;
	case EHavenMoment::LongestRun: return Facts.LongestRun >= Talk.Value;
	case EHavenMoment::BossWins: return Facts.GetWins() >= Talk.Value;
	case EHavenMoment::BothBosses: return Facts.bBothBossesInRun;
	case EHavenMoment::Place: return HavenRules::IsOpen(static_cast<EHavenPlace>(Talk.Value), Facts.Runs, Book);
	case EHavenMoment::Wish: return Facts.Claimed.Contains(FName(Talk.Goal));
	default: return true;
	}
}

const FHavenTalk* HavenTalk::GetNew(FName Figure, const FHavenFacts& Facts, const FHavenBook& Book)
{
	const FHavenTalk* Found = nullptr;
	for (const FHavenTalk& Talk : All())
	{
		if (Figure != Talk.Figure || Book.Talks.Contains(FName(Talk.Id)) || !IsOpen(Talk, Facts, Book)) { continue; }
		// Hun hilser foer hun snakker om noe annet.
		if (Talk.Moment == EHavenMoment::Always) { return &Talk; }
		if (!Found) { Found = &Talk; }
	}
	return Found;
}

bool HavenTalk::Reply(const FHavenTalk& Talk, int32 Choice, FHavenBook& Book)
{
	if (Choice < 0 || Choice >= static_cast<int32>(UE_ARRAY_COUNT(Talk.Replies)) || Book.Talks.Contains(FName(Talk.Id))) { return false; }
	Book.Talks.Add(FName(Talk.Id), Choice);
	return true;
}
