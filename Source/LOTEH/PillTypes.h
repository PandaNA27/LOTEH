// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PillTypes.generated.h"

UENUM(BlueprintType)
enum class EPillBakeResult : uint8
{
	Perfect,
	Overcooked,
	Undercooked,
	InvalidZone
};

UENUM(BlueprintType)
enum class EPillOutcomeType : uint8
{
	NamedRecipe, //Matched with a known recipe
	SingleIngredient,
	MysteryPill,
	Explosive,
	LaxativePill,
	FailedPill  //If matched a recipe but cultivation level too low will also fall under this outcome (Nice to hvae)
};

USTRUCT(BlueprintType)
struct FPillOutcome
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	EPillOutcomeType OutcomeType = EPillOutcomeType::FailedPill;

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	FText DisplayName;

	//Item ID to actually spawn/give to the player inventory
	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	FName ResultItemID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	FName SideEffectTag = NAME_None;

	//Which recipe this matched, if any (for UI / journal unlock tracking)
	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	FName MatchedRecipeID = NAME_None;

	// Amount the customer pays
	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	int32 Price = 0;
};