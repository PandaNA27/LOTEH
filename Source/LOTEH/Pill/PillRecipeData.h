// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PillTypes.h"
#include "PillRecipeData.generated.h"

USTRUCT(BlueprintType)
struct FPillRecipeRequirement
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	FName IngredientID;

	// The amount stated in the recipe. Player is allowed to add MORE than this
	// (flavour changes, no side effect) but not LESS.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	int32 RequiredQuantity = 1;
};

UCLASS(BlueprintType)
class LOTEH_API UPillRecipeData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	FName RecipeID;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	FText BasePillName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Display")
	EPillGrade Grade = EPillGrade::Low;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe|Display", meta = (MultiLine = true))
	FText Description;

	// Fixed price when made strictly by the recipe
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	int32 Price = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	EFireLevel RequiredFireLevel = EFireLevel::Mid;

	//The exact set of ingredient TYPES this recipe needs (quantities are minimums).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	TArray<FPillRecipeRequirement> Requirements;

	// Nice-to-have: minimum cultivation level needed to actually succeed even if
	// the ingredients are correct. Below this -> FailedPill.
	//UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recipe")
	//int32 RequiredCultivationLevel = 0;
};