#pragma once

#include "../Meny/Figursider/Figurside.h"
#include "HavenBoard.h"
#include "HavenSim.h"

struct FHavenTalk;
struct FSlateBrush;
class FHistorieside;

/** Choose a Place: spilleren velger hva som bygges. */
class HORDESPILL_API FHavenBuild : public FFigurside
{
public:
	/** Wanted er det som er markert foerst. InBuild svarer false naar stedet ikke ble bygget. InDone lukker siden. */
	FHavenBuild(int32 InRuns, const FHavenBook& InBook, EHavenPlace Wanted, TFunction<bool(EHavenPlace)> InBuild, TFunction<void()> InDone);

	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	int32 GetMarked() const { return Marked; }

private:
	bool IsBuilt(int32 Index) const;
	void BuildMarked();

	int32 Runs = 0;
	FHavenBook Book;
	TFunction<bool(EHavenPlace)> OnBuild;
	TFunction<void()> OnDone;
	int32 Marked = 0;
};

/** Talk: hun staar til venstre, og spilleren velger svaret. */
class HORDESPILL_API FHavenTalkside : public FFigurside
{
public:
	/** InTalk er null naar hun ikke har noe nytt. Samtalene i tabellen lever hele tiden. */
	FHavenTalkside(const FSidefigur& InFigure, const FHavenTalk* InTalk, const FString& InDoing, TFunction<void(int32)> InReply, TFunction<void()> InDone);

	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	/** Svaret spilleren har gitt, eller INDEX_NONE. */
	int32 GetChosen() const { return Chosen; }

private:
	bool IsAsking() const { return Talk && Chosen == INDEX_NONE; }

	FSidefigur Figure;
	const FHavenTalk* Talk = nullptr;
	FString Doing;
	TFunction<void(int32)> OnReply;
	TFunction<void()> OnDone;
	int32 Marked = 0;
	int32 Chosen = INDEX_NONE;
};

struct FHavenTrophy
{
	FString Name;
	/** Tegnet naar bildet mangler. */
	FName Icon;
	const FSlateBrush* Picture = nullptr;
	int32 Wins = 0;
	/** Sekunder. 0 = ingen. */
	float Best = 0.f;
	bool bMet = false;
};

/** Trophy Hall: en plass til hver boss. */
class HORDESPILL_API FHavenTrophies : public FFigurside
{
public:
	explicit FHavenTrophies(const TArray<FHavenTrophy>& InTrophies) : Trophies(InTrophies) {}
	virtual void Draw(const RundeTegning::FPen& Pen) const override;

private:
	TArray<FHavenTrophy> Trophies;
};

/** Notice Board: oenskene, og det som trengs for aa ta imot, feste og hente dem. */
class HORDESPILL_API FHavenBoardside : public FFigurside
{
public:
	struct FNote
	{
		FHavenNote Note;
		FSidefigur Figure;
		/** Hun har en samtale klar naar oensket er innfridd. */
		bool bThanks = false;
	};
	/** InRead kalles naar siden aapnes og etter hvert trykk. */
	FHavenBoardside(TFunction<TArray<FNote>()> InRead, TFunction<void(const FHavenNote&)> InAct, const TSharedPtr<FSlateBrush>& InStarlight);

	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;

private:
	FVector2f GetCorner(int32 Index) const;
	const TCHAR* GetLabel(int32 Index) const;
	void DrawNote(const RundeTegning::FPen& Pen, int32 Index) const;

	TFunction<TArray<FNote>()> Read;
	TFunction<void(const FHavenNote&)> OnAct;
	TSharedPtr<FSlateBrush> Starlight;
	TArray<FNote> Notes;
	int32 Marked = 0;
};

/** Library: historiene til alle figurene. Sidene er de samme som under Story. */
class HORDESPILL_API FHavenLibrary : public FFigurside
{
public:
	struct FReader
	{
		FSidefigur Figure;
		int32 Runs = 0;
	};
	explicit FHavenLibrary(const TArray<FReader>& InReaders);
	virtual ~FHavenLibrary() override;

	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override;
	virtual bool Key(ESidetast Pressed) override;
	int32 GetShown() const { return Shown; }

private:
	void Show(int32 Index);

	TArray<FReader> Readers;
	TUniquePtr<FHistorieside> Story;
	int32 Shown = 0;
};

/** Stage: hvem som staar paa scenen i kveld. Figuren selv staar i verdenen bak. */
class HORDESPILL_API FHavenStageside : public FFigurside
{
public:
	FHavenStageside(const TArray<FSidefigur>& InFigures, int32 InShown) : Figures(InFigures), Shown(FMath::Clamp(InShown, 0, FMath::Max(0, InFigures.Num() - 1))) {}

	virtual void DrawBehind(const RundeTegning::FPen& Pen) const override;
	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	virtual TArray<FSidefelt> GetFields() const override;
	virtual void Press(const FSidefelt& Field) override { Move(Field.Index == 0 ? -1 : 1); }
	virtual bool Key(ESidetast Pressed) override;
	FName GetPerformer() const { return Figures.IsValidIndex(Shown) ? Figures[Shown].Id : FName(); }

private:
	void Move(int32 Step);

	TArray<FSidefigur> Figures;
	int32 Shown = 0;
};
