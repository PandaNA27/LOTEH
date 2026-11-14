// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PillTypes.h"
#include "ItemData.generated.h"

UENUM(BlueprintType)
enum class EItemEffect : uint8
{
	None,
	BloodClotting,
	BloodRecovery,
	BoostEnergy,
	BoostImmunity,
	CalmsMind,
	ClearInternalHeat,
	Detoxify,
	MenstrualRegulation,
	NourishesHeart,
	NourishesLiverAndKisneys,
	NourishesLungs,
	Poison,
	RegenerateFlesh,
	RestoreBlackHair,
	RestoreQiFlow,
	StrengthenTendonsAndBones
};

UENUM(BlueprintType)
enum class EItemRarity : uint8
{
	Common,
	Rare,
	Legendary
};

UCLASS()
class LOTEH_API UItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<EItemEffect> Effects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemRarity Rarity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Price = 0;
	
	// Price is for this many pieces, e.g. Red Date: Price=1, PriceBundleSize=4
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 PriceBundleSize = 1;

	// Price per piece, used by pill price calculation
	UFUNCTION(BlueprintPure, Category = "Item")
	float GetUnitPrice() const
	{
		return PriceBundleSize > 0 ? static_cast<float>(Price) / PriceBundleSize : static_cast<float>(Price);
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UTexture2D* Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Mesh")
	UStaticMesh* WorldMeshSmall;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Mesh")
	UStaticMesh* WorldMeshMedium;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World Mesh")
	UStaticMesh* WorldMeshLarge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor PowderColor = FLinearColor::White;

	UFUNCTION(BlueprintPure, Category = "World Mesh")
	UStaticMesh* GetMeshForQuantity(int32 InQuantity) const
	{
		if (InQuantity >= 7)
			return WorldMeshLarge ? WorldMeshLarge : WorldMeshMedium;

		if (InQuantity >= 4)
			return WorldMeshMedium ? WorldMeshMedium : WorldMeshSmall;

		return WorldMeshSmall;
	}

	UFUNCTION(BlueprintPure, Category = "Item")
	FText GetEffectsAsText() const
	{
		FString Result;

		for (int32 i = 0; i < Effects.Num(); i++)
		{
			if (i > 0)
				Result += TEXT(", ");

			Result += UEnum::GetDisplayValueAsText(Effects[i]).ToString();
		}

		return FText::FromString(Result);
	}

	// ===== Pill Condtion =====
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText FlavourName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	EPillSideEffect SideEffect = EPillSideEffect::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 SingleIngredientSideEffectThreshold = 5;
};
