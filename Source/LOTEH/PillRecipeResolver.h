// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PillTypes.h"
#include "FurnaceState.h"
#include "PillRecipeResolver.generated.h"

class UItemData;
class UPillRecipeData;

UCLASS()
class LOTEH_API UPillRecipeResolver : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// Call this once, after the Furnace stage finishes.
	//
	// UsedIngredients:        IngredientID -> quantity actually used this craft (from CraftingComponent).
	// IngredientDatabase:     IngredientID -> its UPillIngredientData row (build this TMap once at game start from a DataTable/asset registry scan and pass it in, or hold it in a subsystem)
	// KnownRecipes:           All recipes the game knows about (not just ones the player has unlocked — unlock/journal-reveal is a separate concern from resolving what got produced)
	// BakeResult:             Output of UFurnaceState::GetDominantFireLevel(), translated to Perfect/Over/Under by the caller (see notes in .cpp)
	// PlayerCultivationLevel: Used only for the "Nice To Have" failed-pill rule.
	// MysterySideEffectPool:  Designer-defined list of random side effects mystery pills can roll from.
	// DistinctSideEffectMysteryThreshold: How many DIFFERENT side-effect tags mixed together before the result is forced into a Mystery Pill instead of a named/failed match.
	UFUNCTION(BlueprintCallable, Category = "Pill Crafting")
	static EPillBakeResult TranslateFireLevelToBakeResult(EFireLevel DominantLevel);

	UFUNCTION(BlueprintCallable, Category = "Pill Crafting")
	static FPillOutcome ResolvePillOutcome(
		const TMap<FName, int32>& UsedIngredients,
		const TMap<FName, UItemData*>& IngredientDatabase,
		const TArray<UPillRecipeData*>& KnownRecipes,
		EPillBakeResult BakeResult,
		//int32 PlayerCultivationLevel,
		const TArray<FName>& MysterySideEffectPool,
		int32 DistinctSideEffectMysteryThreshold = 3,
		float StaffFeeRate = 0.1f
	);

private:
	static const UPillRecipeData* FindMatchingRecipe(const TMap<FName, int32>& UsedIngredients,	const TArray<UPillRecipeData*>& KnownRecipes);

	static int32 CountDistinctSideEffects(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase);

	static FName FindDominantFlavourIngredient(const TMap<FName, int32>& UsedIngredients, const UPillRecipeData* Recipe);

	static int32 CalcIngredientPrice(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase, float StaffFeeRate);

};