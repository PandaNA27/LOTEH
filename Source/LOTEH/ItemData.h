// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ItemData.generated.h"

UENUM(BlueprintType)
enum class EItemEffect : uint8
{
	None,
	Blood,
	Poison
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
	int32 MaxStack = 99;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EItemEffect Effect;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Rarity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Price = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString Description;
};
