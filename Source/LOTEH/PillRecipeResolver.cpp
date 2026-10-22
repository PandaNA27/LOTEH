// Fill out your copyright notice in the Description page of Project Settings.

#include "PillRecipeResolver.h"
#include "ItemData.h"
#include "PillRecipeData.h"

EPillBakeResult UPillRecipeResolver::TranslateFireLevelToBakeResult(EFireLevel DominantLevel)
{
	switch (DominantLevel)
	{
	case EFireLevel::Small: 
		return EPillBakeResult::Undercooked;
	case EFireLevel::Mid:   
		return EPillBakeResult::Perfect;
	case EFireLevel::High:  
		return EPillBakeResult::Overcooked;
	case EFireLevel::Invalid:
	default:
		return EPillBakeResult::InvalidZone;
	}
}

FPillOutcome UPillRecipeResolver::ResolvePillOutcome(
	const TMap<FName, int32>& UsedIngredients,
	const TMap<FName, UItemData*>& IngredientDatabase,
	const TArray<UPillRecipeData*>& KnownRecipes,
	EPillBakeResult BakeResult,
	//int32 PlayerCultivationLevel,
	const TArray<FName>& MysterySideEffectPool,
	int32 DistinctSideEffectMysteryThreshold,
	float StaffFeeRate)
{
	FPillOutcome Outcome;
	Outcome.Price = CalcIngredientPrice(UsedIngredients, IngredientDatabase, StaffFeeRate);

	// --- Rule: bake quality overrides everything else ---
	// Overcooked/undercooked pills are a furnace-timing problem, not a recipe problem, so they short-circuit before we even look at what ingredients were used.
	if (BakeResult == EPillBakeResult::Overcooked)
	{
		Outcome.OutcomeType = EPillOutcomeType::Explosive;
		Outcome.DisplayName = FText::FromString(TEXT("Explosive Pill"));
		Outcome.ResultItemID = FName(TEXT("Item_Explosive"));
		return Outcome;
	}
	if (BakeResult == EPillBakeResult::Undercooked)
	{
		Outcome.OutcomeType = EPillOutcomeType::LaxativePill;
		Outcome.DisplayName = FText::FromString(TEXT("Undercooked Pill"));
		Outcome.ResultItemID = FName(TEXT("Item_LaxativePill"));
		Outcome.SideEffectTag = FName(TEXT("Diarrhea"));
		return Outcome;
	}
	if (BakeResult == EPillBakeResult::InvalidZone)
	{
		Outcome.OutcomeType = EPillOutcomeType::FailedPill;
		Outcome.DisplayName = FText::FromString(TEXT("Failed Pill"));
		Outcome.ResultItemID = FName(TEXT("Item_FailedPill"));
		return Outcome;
	}

	// --- Rule: single ingredient type used ---
	if (UsedIngredients.Num() == 1)
	{
		const auto& Pair = *UsedIngredients.CreateConstIterator();
		const FName IngredientID = Pair.Key;
		const int32 Quantity = Pair.Value;

		const UItemData* const* IngredientPtr = IngredientDatabase.Find(IngredientID);
		const UItemData* Ingredient = IngredientPtr ? *IngredientPtr : nullptr;

		Outcome.OutcomeType = EPillOutcomeType::SingleIngredient;
		Outcome.ResultItemID = FName(*FString::Printf(TEXT("%s_Pills"), *IngredientID.ToString()));

		if (Ingredient)
		{
			// e.g. "Ginseng Pills"
			Outcome.DisplayName = FText::Format(NSLOCTEXT("Pill", "SingleIngredientPillName", "{0} Pills"), Ingredient->DisplayName);

			if (Quantity >= Ingredient->SingleIngredientSideEffectThreshold)
			{
				Outcome.SideEffectTag = Ingredient->SideEffectTag;
			}
		}
		else
		{
			Outcome.DisplayName = FText::FromString(FString::Printf(TEXT("%s Pills"), *IngredientID.ToString()));
		}

		return Outcome;
	}

	// ========== Multiple distinct ingredients: try to match a known recipe first ==========
	const UPillRecipeData* MatchedRecipe = FindMatchingRecipe(UsedIngredients, KnownRecipes);

	if (MatchedRecipe)
	{
		//if (PlayerCultivationLevel < MatchedRecipe->RequiredCultivationLevel)
		//{
		//	// Nice To Have: right ingredients, cultivation too low.
		//	Outcome.OutcomeType = EPillOutcomeType::FailedPill;
		//	Outcome.DisplayName = FText::FromString(TEXT("Failed Pill"));
		//	Outcome.ResultItemID = FName(TEXT("Item_FailedPill"));
		//	Outcome.MatchedRecipeID = MatchedRecipe->RecipeID;
		//	return Outcome;
		//}

		Outcome.OutcomeType = EPillOutcomeType::NamedRecipe;
		Outcome.MatchedRecipeID = MatchedRecipe->RecipeID;
		Outcome.Price = MatchedRecipe->Price;

		const FName DominantIngredientID = FindDominantFlavourIngredient(UsedIngredients, MatchedRecipe);
		const UItemData* const* FlavourPtr = IngredientDatabase.Find(DominantIngredientID);

		if (FlavourPtr && *FlavourPtr)
		{
			// "Red Date Flavour Blood Replenishment Pill"
			Outcome.DisplayName = FText::Format(
				NSLOCTEXT("Pill", "NamedRecipePillName", "{0} Flavour {1}"),
				(*FlavourPtr)->FlavourName, MatchedRecipe->BasePillName);
		}
		else
		{
			Outcome.DisplayName = MatchedRecipe->BasePillName;
		}

		Outcome.ResultItemID = MatchedRecipe->RecipeID;
		// No side effect: using more of a required ingredient only changes flavour, per design.
		return Outcome;
	}

	// --- No recipe match: check whether the mix has too many conflicting side effects ---
	const int32 DistinctSideEffects = CountDistinctSideEffects(UsedIngredients, IngredientDatabase);

	if (DistinctSideEffects >= DistinctSideEffectMysteryThreshold && MysterySideEffectPool.Num() > 0)
	{
		Outcome.OutcomeType = EPillOutcomeType::MysteryPill;
		Outcome.DisplayName = FText::FromString(TEXT("Mystery Pill"));
		Outcome.ResultItemID = FName(TEXT("Item_MysteryPill"));
		Outcome.SideEffectTag = MysterySideEffectPool[FMath::RandRange(0, MysterySideEffectPool.Num() - 1)];
		return Outcome;
	}

	// Fallback: doesn't match a recipe and doesn't have enough clashing side effects to be
	// a mystery pill either (e.g. two ingredients that share no known recipe but also don't
	// clash). Treat as a failed pill so nothing silently disappears.
	Outcome.OutcomeType = EPillOutcomeType::FailedPill;
	Outcome.DisplayName = FText::FromString(TEXT("Failed Pill"));
	Outcome.ResultItemID = FName(TEXT("Item_FailedPill"));
	return Outcome;
}

const UPillRecipeData* UPillRecipeResolver::FindMatchingRecipe(const TMap<FName, int32>& UsedIngredients, const TArray<UPillRecipeData*>& KnownRecipes)
{
	for (const UPillRecipeData* Recipe : KnownRecipes)
	{
		if (!Recipe || Recipe->Requirements.Num() == 0)
		{
			continue;
		}

		// The distinct ingredient TYPES used must exactly equal the recipe's required set —
		// extra ingredient TYPES the recipe doesn't call for should not silently match.
		if (Recipe->Requirements.Num() != UsedIngredients.Num())
		{
			continue;
		}

		bool bAllRequirementsMet = true;
		for (const FPillRecipeRequirement& Req : Recipe->Requirements)
		{
			const int32* UsedQty = UsedIngredients.Find(Req.IngredientID);
			// Allowed to use MORE than required, never less.
			if (!UsedQty || *UsedQty < Req.RequiredQuantity)
			{
				bAllRequirementsMet = false;
				break;
			}
		}

		if (bAllRequirementsMet)
		{
			return Recipe;
		}
	}

	return nullptr;
}

int32 UPillRecipeResolver::CountDistinctSideEffects(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase)
{
	TSet<FName> DistinctEffects;
	for (const auto& Pair : UsedIngredients)
	{
		const UItemData* const* IngredientPtr = IngredientDatabase.Find(Pair.Key);
		if (IngredientPtr && *IngredientPtr && (*IngredientPtr)->SideEffectTag != NAME_None)
		{
			DistinctEffects.Add((*IngredientPtr)->SideEffectTag);
		}
	}
	return DistinctEffects.Num();
}

FName UPillRecipeResolver::FindDominantFlavourIngredient(const TMap<FName, int32>& UsedIngredients,	const UPillRecipeData* Recipe)
{
	// The ingredient added in the greatest excess over its recipe requirement wins the flavour name.
	// If nothing was over-added (exact match), fall back to the first requirement.
	FName BestIngredient = Recipe->Requirements.Num() > 0 ? Recipe->Requirements[0].IngredientID : NAME_None;
	int32 BestExcess = -1;

	for (const FPillRecipeRequirement& Req : Recipe->Requirements)
	{
		const int32* UsedQty = UsedIngredients.Find(Req.IngredientID);
		const int32 Excess = UsedQty ? (*UsedQty - Req.RequiredQuantity) : 0;
		if (Excess > BestExcess)
		{
			BestExcess = Excess;
			BestIngredient = Req.IngredientID;
		}
	}

	return BestIngredient;
}

int32 UPillRecipeResolver::CalcIngredientPrice(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase, float StaffFeeRate)
{
	float Total = 0.0f;
	for (const auto& Pair : UsedIngredients)
	{
		const UItemData* const* IngredientPtr = IngredientDatabase.Find(Pair.Key);
		if (IngredientPtr && *IngredientPtr)
		{
			Total += (*IngredientPtr)->GetUnitPrice() * Pair.Value;
		}
	}

	// Add staff fee then round up; minus 0.0001 so float error doesn't turn 11.0000002 into 12
	return FMath::Max(0, FMath::CeilToInt(Total * (1.0f + StaffFeeRate) - 0.0001f));
}