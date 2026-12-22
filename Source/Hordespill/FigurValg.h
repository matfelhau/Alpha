#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "FigurValg.generated.h"

/**
 * Hvilken figur spilleren styrer. Alt settes ett sted: [/Script/Hordespill.FigurValg] i Config/DefaultGame.ini.
 * Er Modell tom eller mangler filen, brukes den midlertidige figuren paa Unreals mannequin.
 */
UCLASS(Config = Game, DefaultConfig)
class HORDESPILL_API UFigurValg : public UObject
{
	GENERATED_BODY()

public:
	/** Skeletal Mesh med eget skjelett og egne materialer, f.eks. /Game/Figur/Modell. */
	UPROPERTY(Config) FString Modell;
	/** Animasjoner paa samme skjelett. Manglende animasjoner gir hvilestilling. */
	UPROPERTY(Config) FString Staa;
	UPROPERTY(Config) FString Loep;
	UPROPERTY(Config) FString Doed;
	/** Valgfri kasteanimasjon for overkroppen, og sekundet i den der ilden slippes. */
	UPROPERTY(Config) FString Kast;
	UPROPERTY(Config) float KastSlipp = 0.33f;
	/** Kastet styrer dette benet og alt over, men ikke bein som begynner paa ett av ordene i KastIkke. */
	UPROPERTY(Config) FName KastFra = TEXT("Spine1");
	UPROPERTY(Config) TArray<FString> KastIkke;
	/** 0 = regnes ut, saa figuren blir Hoeyde cm hoey. */
	UPROPERTY(Config) float Skala = 0.f;
	UPROPERTY(Config) float Hoeyde = 180.f;
	/** Rotasjon som faar figuren til aa se langs +Y. Normalt null etter FBX-import. */
	UPROPERTY(Config) FRotator Rotasjon = FRotator::ZeroRotator;
	/** Hvor fort loepeanimasjonen spilles. */
	UPROPERTY(Config) float LoepFart = 1.f;
	/** Hvor fort doedsanimasjonen spilles. */
	UPROPERTY(Config) float DoedFart = 1.f;
	/** Benet flammen foelger, og avstand over det i cm. */
	UPROPERTY(Config) FName Haand = TEXT("LeftHand");
	UPROPERTY(Config) float FlammeOver = 5.f;
	/** Beina som strekker armen fram ved kast. Tomme navn lar animasjonen styre armen. */
	UPROPERTY(Config) FName Overarm = TEXT("LeftArm");
	UPROPERTY(Config) FName Underarm = TEXT("LeftForeArm");
};
