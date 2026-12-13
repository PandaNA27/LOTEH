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
enum class EFireLevel : uint8
{
	Invalid,
	Small,
	Mid,
	High
};

UENUM(BlueprintType)
enum class EPillGrade : uint8
{
	Low,
	Mid,
	High,
	Legendary
};

UENUM(BlueprintType)
enum class EPillOutcomeType : uint8
{
	NamedRecipe, //Matched with a known recipe
	SingleIngredient,
	MysteryPill,
	FailedPill  //If matched a recipe but cultivation level too low will also fall under this outcome (Nice to hvae)
};

UENUM(BlueprintType)
enum class EPillSideEffect : uint8
{
	None,
	Nosebleed,
	LiverFailure,
	Flavour, // Only changes the flavour, does NOT trigger a mystery pill
	Indigestion,
	Hypergranulation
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
	FName PillResultItemID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	EPillGrade Grade = EPillGrade::Low;

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	EPillSideEffect SideEffect = EPillSideEffect::None;

	//Which recipe this matched, if any (for UI / journal unlock tracking)
	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	FName MatchedRecipeID = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	bool bFireMismatch = false;

	// Amount the customer pays
	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	int32 Price = 0;

	// The side effect with the most pieces among the used ingredients (None = no side effect)
	// A customer reacts to this when the pill is not what they ordered
	UPROPERTY(BlueprintReadOnly, Category = "Pill")
	EPillSideEffect DominantSideEffect = EPillSideEffect::None;
};