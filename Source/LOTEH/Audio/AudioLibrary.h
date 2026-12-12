#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AudioLibrary.generated.h"

class USoundBase;

UENUM(BlueprintType)
enum class ELotehBGM : uint8
{
	None            UMETA(DisplayName = "None"),
	ShopMorning     UMETA(DisplayName = "Shop - Morning"),
	ShopNoon        UMETA(DisplayName = "Shop - Noon"),
	ShopAfternoon   UMETA(DisplayName = "Shop - Afternoon")
};

UENUM(BlueprintType)
enum class ELotehSFX : uint8
{
	None            UMETA(DisplayName = "None"),
	CustomerEnter   UMETA(DisplayName = "Customer Enter"),
	OrderComplete   UMETA(DisplayName = "Order Complete"),
	WindChime		UMETA(DisplayName = "Wind Chime"),
	Grinding		UMETA(DisplayName = "Grinding"),
	PourHerb,
	TempleBell		UMETA(DisplayName = "Temple Bell"),
	Mixing,
	StickingAgent,
	MoldingBoardClick,
	Molding,
	FurnaceSmallFire,
	FurnaceMidFire,
	FurnaceHighFire
};

UCLASS(BlueprintType)
class LOTEH_API UAudioLibrary : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TMap<ELotehBGM, TObjectPtr<USoundBase>> BGMTracks;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TMap<ELotehSFX, TObjectPtr<USoundBase>> SFXSounds;

	USoundBase* FindBGM(ELotehBGM Id) const
	{
		const TObjectPtr<USoundBase>* Found = BGMTracks.Find(Id);
		return Found ? Found->Get() : nullptr;
	}

	USoundBase* FindSFX(ELotehSFX Id) const
	{
		const TObjectPtr<USoundBase>* Found = SFXSounds.Find(Id);
		return Found ? Found->Get() : nullptr;
	}
};
