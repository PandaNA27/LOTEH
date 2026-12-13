// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PillTypes.h"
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
	// UsedIngredients:			IngredientID -> quantity actually used this craft (from CraftingComponent).
	// IngredientDatabase:		IngredientID -> its UPillIngredientData row (build this TMap once at game start from a DataTable/asset registry scan and pass it in, or hold it in a subsystem)
	// KnownRecipes:			All recipes the game knows about (not just ones the player has unlocked — unlock/journal-reveal is a separate concern from resolving what got produced)
	// FireLevel:				Output of UFurnaceState::GetDominantFireLevel()
	// PlayerCultivationLevel:	Used only for the "Nice To Have" failed-pill rule.
	// StaffFeeRate:			Fee added on top of the ingredient price
	UFUNCTION(BlueprintCallable, Category = "Pill Crafting")
	static FPillOutcome ResolvePillOutcome(
		const TMap<FName, int32>& UsedIngredients,
		const TMap<FName, UItemData*>& IngredientDatabase,
		const TArray<UPillRecipeData*>& KnownRecipes,
		EFireLevel FireLevel,
		bool bFurnaceFailed,
		//int32 PlayerCultivationLevel,
		float StaffFeeRate = 0.1f
	);

private:
	static const UPillRecipeData* FindMatchingRecipe(const TMap<FName, int32>& UsedIngredients,	const TArray<UPillRecipeData*>& KnownRecipes, bool bMatchFireLevel, EFireLevel FireLevel);

	static TArray<EPillSideEffect> CollectIngredientSideEffects(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase);

	static void AnalyseOverAdded(const TMap<FName, int32>& UsedIngredients,	const TMap<FName, UItemData*>& IngredientDatabase, const UPillRecipeData* Recipe, FName& OutFlavourIngredientID, TArray<EPillSideEffect>& OutMysteryEffects);

	// The side effect with the most pieces among the used ingredients (None and Flavour are ignored, a tie is picked randomly)
	static EPillSideEffect CalcDominantSideEffect(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase);

	static int32 CalcIngredientPrice(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase, float StaffFeeRate);

};