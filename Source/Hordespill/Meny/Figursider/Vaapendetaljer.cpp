#include "Vaapendetaljer.h"

TArray<FVaapendetalj> Vaapendetaljer::Find(FName Weapon)
{
	using P = FVector2f;
	if (Weapon == TEXT("first-light"))
	{
		return {
			{ TEXT("Crystal blade"), TEXT("It holds the light of the first morning she remembers."), P(-0.07f, 0.67f) },
			{ TEXT("Dawn stone"), TEXT("Turns the color of whatever she feels."), P(-0.06f, -0.37f) },
			{ TEXT("Night sapphire"), TEXT("A reminder that every dawn needs a night."), P(-0.06f, -0.9f) } };
	}
	if (Weapon == TEXT("dawnless"))
	{
		return {
			{ TEXT("Blue vein"), TEXT("Glows a little brighter when the horde is close."), P(0.f, 0.47f) },
			{ TEXT("Old scarf"), TEXT("Tied there by the last one who carried it."), P(0.68f, -0.5f) },
			{ TEXT("Plain pommel"), TEXT("Worn smooth by many hands."), P(0.f, -0.95f) } };
	}
	if (Weapon == TEXT("heartbreaker"))
	{
		return {
			{ TEXT("Six strings, all loud"), TEXT("She has never owned a quiet one."), P(0.f, 0.27f) },
			{ TEXT("Amp crystal"), TEXT("No cable. No volume knob either."), P(0.f, -0.31f) },
			{ TEXT("Axe edge"), TEXT("For the parts of the song that need more."), P(-0.79f, -0.6f) } };
	}
	if (Weapon == TEXT("garage-days"))
	{
		return {
			{ TEXT("Bolted blade"), TEXT("Four screws and a lot of confidence."), P(-0.8f, -0.53f) },
			{ TEXT("Painted star"), TEXT("From the first band. They played twice."), P(-0.13f, -0.25f) },
			{ TEXT("Skull sticker"), TEXT("It covers the crack."), P(0.45f, -0.84f) } };
	}
	if (Weapon == TEXT("last-harvest"))
	{
		return {
			{ TEXT("White lily"), TEXT("It opens when the field goes quiet."), P(-0.6f, 0.8f) },
			{ TEXT("Living blade"), TEXT("Grown, not forged. Do not let it dry out."), P(0.5f, 0.7f) },
			{ TEXT("Seed heart"), TEXT("Next year's garden sleeps in here."), P(-0.35f, -0.86f) } };
	}
	if (Weapon == TEXT("wayside"))
	{
		return {
			{ TEXT("Etched wheat"), TEXT("Someone was proud of this blade once."), P(0.3f, 0.86f) },
			{ TEXT("Dried lavender"), TEXT("Keeps the moths away. Mostly."), P(-0.87f, 0.84f) },
			{ TEXT("Wrapped grip"), TEXT("New leather on old wood."), P(-0.38f, -0.31f) } };
	}
	if (Weapon == TEXT("winters-vow"))
	{
		return {
			{ TEXT("Frozen tear"), TEXT("It has never melted, not even in summer."), P(0.f, 0.82f) },
			{ TEXT("White blossoms"), TEXT("They only bloom in the cold."), P(0.f, 0.6f) },
			{ TEXT("Silk ribbon"), TEXT("From a dress she wore to one dance."), P(0.8f, 0.1f) } };
	}
	if (Weapon == TEXT("ember-waltz"))
	{
		return {
			{ TEXT("Burning edge"), TEXT("It cools down after the last dance."), P(0.5f, 0.57f) },
			{ TEXT("Golden rose"), TEXT("The thorns are on the inside."), P(-0.42f, -0.44f) },
			{ TEXT("Vine guard"), TEXT("Made for spinning, not for blocking."), P(-0.26f, -0.63f) } };
	}
	if (Weapon == TEXT("nightshade"))
	{
		return {
			{ TEXT("Hidden spikes"), TEXT("Polite when closed."), P(0.f, 0.84f) },
			{ TEXT("Dark orchid"), TEXT("It opens at midnight."), P(0.f, -0.25f) },
			{ TEXT("Silk tassel"), TEXT("Counts the seconds as it swings."), P(0.f, -0.87f) } };
	}
	if (Weapon == TEXT("sunday-best"))
	{
		return {
			{ TEXT("Sharp tip"), TEXT("Only for bad weather and bad manners."), P(0.f, 0.88f) },
			{ TEXT("Cherry silk"), TEXT("She sewed every flower herself."), P(-0.28f, 0.25f) },
			{ TEXT("Big bow"), TEXT("A picnic deserves a bow."), P(0.f, -0.66f) } };
	}
	if (Weapon == TEXT("last-word"))
	{
		return {
			{ TEXT("Two-tone feather"), TEXT("One side for fiction, one for facts."), P(-0.47f, 0.62f) },
			{ TEXT("Red seal"), TEXT("Every letter she never sent."), P(0.f, -0.14f) },
			{ TEXT("Wet nib"), TEXT("The ink never dries. She has tried."), P(0.f, -0.85f) } };
	}
	return {};
}
