#include "News.h"

namespace
{
	/** v7.1 blir 7 og 1. Alt annet blir 0. */
	void Split(const FString& Version, int32& Major, int32& Minor)
	{
		int32 Parts[2] = { 0, 0 };
		int32 Part = 0;
		for (int32 Index = 0; Index < Version.Len(); ++Index)
		{
			const TCHAR Sign = Version[Index];
			if (Sign == TEXT('.')) { if (++Part > 1) { break; } }
			else if (Sign >= TEXT('0') && Sign <= TEXT('9')) { Parts[Part] = FMath::Min(Parts[Part] * 10 + static_cast<int32>(Sign - TEXT('0')), 100000); }
		}
		Major = Parts[0];
		Minor = Parts[1];
	}

	bool Add(FHomeBook& Book, FName Id)
	{
		if (Book.Seen.Contains(Id)) { return false; }
		Book.Seen.Add(Id);
		return true;
	}
}

bool News::Start(FHomeBook& Book, TConstArrayView<FNewsItem> Items)
{
	if (Book.bStarted) { return false; }
	Book.bStarted = true;
	for (const FNewsItem& Item : Items) { Add(Book, Item.Id); }
	Trim(Book);
	return true;
}

int32 News::Count(const FHomeBook& Book, TConstArrayView<FNewsItem> Items, FName Place)
{
	int32 Number = 0;
	for (const FNewsItem& Item : Items) { if (Item.Place == Place && !Book.Seen.Contains(Item.Id)) { ++Number; } }
	return Number;
}

bool News::MarkSeen(FHomeBook& Book, TConstArrayView<FNewsItem> Items, FName Place)
{
	bool bChanged = false;
	for (const FNewsItem& Item : Items) { if (Item.Place == Place) { bChanged |= Add(Book, Item.Id); } }
	if (bChanged) { Trim(Book); }
	return bChanged;
}

void News::Trim(FHomeBook& Book)
{
	if (Book.Seen.Num() > MaxSeen) { Book.Seen.RemoveAt(0, Book.Seen.Num() - MaxSeen); }
}

bool News::IsNewer(const FString& Version, const FString& Than)
{
	int32 Major = 0, Minor = 0, OtherMajor = 0, OtherMinor = 0;
	Split(Version, Major, Minor);
	Split(Than, OtherMajor, OtherMinor);
	return Major != OtherMajor ? Major > OtherMajor : Minor > OtherMinor;
}

bool News::ShouldShowVersion(const FHomeBook& Book, const FString& Current, bool bHasPlayed)
{
	return IsNewer(Current, Book.Version) && (bHasPlayed || !Book.Version.IsEmpty());
}
