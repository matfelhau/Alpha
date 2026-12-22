#pragma once

#include "Figurside.h"

/** En replikk. Med svar venter samtalen til spilleren har valgt ett, og saa kommer det hun sier til det. */
struct FReplikk
{
	FSidefigur Figure;
	FString Text;
	/** Tom, eller inntil MaxReplies svar. */
	TArray<FString> Replies;
	/** Det hun sier til hvert svar. Tomt gaar rett til neste replikk. */
	TArray<FString> Answers;
	/** Liten linje under ruten. */
	FString Note;
};

/** Samtaleruten: en figur snakker, spilleren leser og svarer. Brukes av Talk i Haven og av historien, se Meny/Samtale.h. Esc hopper over resten. */
class HORDESPILL_API FSamtaleside : public FFigurside
{
public:
	static constexpr int32 MaxLines = 4;
	static constexpr int32 MaxReplies = 2;

	/** Flere replikker enn MaxLines vises ikke. InReply faar replikken og svaret. InDone kalles en gang, med true naar spilleren hoppet over noe. */
	FSamtaleside(const TArray<FReplikk>& InLines, TFunction<void(int32 Line, int32 Choice)> InReply, TFunction<void(bool bSkipped)> InDone);

	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;

	/** Den som snakker naa. */
	FName GetSpeaker() const { return Lines.IsValidIndex(Current) ? Lines[Current].Figure.Id : FName(); }
	FString GetText() const;
	int32 GetLine() const { return Current; }
	/** Tegn et bilde av den som snakker, naar figuren selv ikke kan staa i verdenen bak. */
	void SetPortraits(bool bShow) { bPortraits = bShow; }

private:
	bool IsAsking() const { return Lines.IsValidIndex(Current) && Lines[Current].Replies.Num() > 0 && Chosen == INDEX_NONE; }
	bool IsLast() const { return Current >= Lines.Num() - 1; }
	void Advance();
	void Finish(bool bSkipped);

	TArray<FReplikk> Lines;
	TFunction<void(int32, int32)> OnReply;
	TFunction<void(bool)> OnDone;
	int32 Current = 0;
	int32 Marked = 0;
	/** Svaret paa denne replikken, eller INDEX_NONE. */
	int32 Chosen = INDEX_NONE;
	bool bPortraits = false;
	bool bDone = false;
};
