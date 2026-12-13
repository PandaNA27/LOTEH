// Fill out your copyright notice in the Description page of Project Settings.

#include "PillRecipeResolver.h"
#include "ItemData.h"
#include "PillRecipeData.h"

namespace
{
	// Mystery pill grade odds and discounts
	struct FMysteryGradeRule
	{
		EPillGrade Grade;
		float Weight; // Probability weight (percent)
		int32 DiscountPercent; // Discount percent, 0 = no discount
	};

	// To tune odds or discounts, only edit this table
	const FMysteryGradeRule MysteryGradeRules[] =
	{
		{ EPillGrade::Low, 45.0f, 30 }, // discount 30%
		{ EPillGrade::Mid, 30.0f, 20 }, // discount 20%
		{ EPillGrade::High, 20.0f, 10 }, // discount10%
		{ EPillGrade::Legendary, 5.0f, 0 } //no discount
	};

	// Roll a grade by weight
	void RollMysteryGrade(EPillGrade& OutGrade, int32& OutDiscountPercent)
	{
		// Use the weight sum instead of a fixed 100
		float TotalWeight = 0.f;
		for (const FMysteryGradeRule& Rule : MysteryGradeRules)
		{
			TotalWeight += Rule.Weight;
		}

		float Roll = FMath::FRandRange(0.f, TotalWeight);
		for (const FMysteryGradeRule& Rule : MysteryGradeRules)
		{
			if (Roll < Rule.Weight)
			{
				OutGrade = Rule.Grade;
				OutDiscountPercent = Rule.DiscountPercent;
				return;
			}
			Roll -= Rule.Weight;
		}

		// Float error fallback: use the last entry
		const FMysteryGradeRule& Last = MysteryGradeRules[UE_ARRAY_COUNT(MysteryGradeRules) - 1];
		OutGrade = Last.Grade;
		OutDiscountPercent = Last.DiscountPercent;
	}
}

FPillOutcome UPillRecipeResolver::ResolvePillOutcome(
	const TMap<FName, int32>& UsedIngredients,
	const TMap<FName, UItemData*>& IngredientDatabase,
	const TArray<UPillRecipeData*>& KnownRecipes,
	EFireLevel FireLevel,
	bool bFurnaceFailed,
	//int32 PlayerCultivationLevel,
	float StaffFeeRate)
{
	FPillOutcome Outcome;
	// Start with a base price from the ingredients
	Outcome.Price = CalcIngredientPrice(UsedIngredients, IngredientDatabase, StaffFeeRate);

	// Every outcome carries this, the customer reacts to it when the pill is wrong
	Outcome.DominantSideEffect = CalcDominantSideEffect(UsedIngredients, IngredientDatabase);

	// Side effects the used ingredients can cause
	const TArray<EPillSideEffect> IngredientEffects = CollectIngredientSideEffects(UsedIngredients, IngredientDatabase);

	auto MakeFailed = [&]() -> FPillOutcome
		{
			Outcome.OutcomeType = EPillOutcomeType::FailedPill;
			Outcome.DisplayName = FText::FromString(TEXT("Failed Pill"));
			Outcome.PillResultItemID = FName(TEXT("R_FailedPill"));
			Outcome.SideEffect = EPillSideEffect::None;
			Outcome.Price = 0; // Failed pill worth nothing
			Outcome.Grade = EPillGrade::Low;
			Outcome.Description = FText::FromString(TEXT("404 Not Found"));
			return Outcome;
		};

	// Make a mystery pill. The effect is randomly picked from Candidates;
	// an empty list gives None (NPC then uses a generic reaction).
	// Price is the ingredient price discounted by the rolled grade.
	auto MakeMystery = [&](const TArray<EPillSideEffect>& Candidates) -> FPillOutcome
		{
			Outcome.OutcomeType = EPillOutcomeType::MysteryPill;
			Outcome.DisplayName = FText::FromString(TEXT("Mystery Pill"));
			Outcome.PillResultItemID = FName(TEXT("R_MysteryPill"));
			Outcome.SideEffect = Candidates.Num() > 0 ? Candidates[FMath::RandRange(0, Candidates.Num() - 1)] : EPillSideEffect::None;

			EPillGrade RolledGrade = EPillGrade::Low;
			int32 DiscountPercent = 0;
			RollMysteryGrade(RolledGrade, DiscountPercent);

			Outcome.Grade = RolledGrade;
			Outcome.Price = Outcome.Price * (100 - DiscountPercent) / 100;
			Outcome.Description = FText::FromString(TEXT("Mystery effect..."));
			return Outcome;
		};

	// Furnace failed / no fire / no ingredients -> failed pill
	if (bFurnaceFailed || FireLevel == EFireLevel::Invalid || UsedIngredients.Num() == 0)
	{
		return MakeFailed();
	}

	if (const UPillRecipeData* Matched = FindMatchingRecipe(UsedIngredients, KnownRecipes, true, FireLevel))
	{
		FName FlavourID = NAME_None;
		TArray<EPillSideEffect> OverAddEffects;
		AnalyseOverAdded(UsedIngredients, IngredientDatabase, Matched, FlavourID, OverAddEffects);

		// An over-added ingredient has a non-flavour side effect -> no longer the named recipe
		if (OverAddEffects.Num() > 0)
		{
			return MakeMystery(OverAddEffects);
		}

		Outcome.OutcomeType = EPillOutcomeType::NamedRecipe;
		Outcome.MatchedRecipeID = Matched->RecipeID;
		Outcome.Price = Matched->Price;
		Outcome.PillResultItemID = Matched->RecipeID;
		Outcome.Grade = Matched->Grade;
		Outcome.Description = Matched->Description;

		// Over-added Flavour ingredient -> flavoured name. Otherwise plain name, no side effect.
		const UItemData* const* FlavourPtr = (FlavourID != NAME_None) ? IngredientDatabase.Find(FlavourID) : nullptr;
		if (FlavourPtr && *FlavourPtr && !(*FlavourPtr)->FlavourName.IsEmpty())
		{
			Outcome.SideEffect = EPillSideEffect::Flavour;
			Outcome.DisplayName = FText::Format(NSLOCTEXT("Pill", "NamedRecipePillName", "{0} Flavour {1}"), (*FlavourPtr)->FlavourName, Matched->BasePillName);
		}
		else
		{
			Outcome.SideEffect = EPillSideEffect::None;
			Outcome.DisplayName = Matched->BasePillName;
		}
		return Outcome;
	}

	// Ingredients OK but wrong fire -> not that recipe, gets another effect
	//		- To make it a failed pill instead, use: return MakeFailed();
	if (FindMatchingRecipe(UsedIngredients, KnownRecipes, false, FireLevel))
	{
		Outcome.bFireMismatch = true;
		return MakeMystery(IngredientEffects);
	}

	// Only one ingredient type
	if (UsedIngredients.Num() == 1)
	{
		const auto& Pair = *UsedIngredients.CreateConstIterator();
		const UItemData* const* IngredientPtr = IngredientDatabase.Find(Pair.Key);
		const UItemData* Ingredient = IngredientPtr ? *IngredientPtr : nullptr;

		Outcome.OutcomeType = EPillOutcomeType::SingleIngredient;
		Outcome.PillResultItemID = FName(*FString::Printf(TEXT("%s_Pills"), *Pair.Key.ToString()));

		if (Ingredient)
		{
			Outcome.DisplayName = FText::Format(NSLOCTEXT("Pill", "SingleIngredientPillName", "{0} Pills"), Ingredient->DisplayName);

			// Less than the threshold: no effect. 
			// Reached it: the ingredient's own side effect
			if (Pair.Value >= Ingredient->SingleIngredientSideEffectThreshold)
			{
				Outcome.SideEffect = Ingredient->SideEffect;
			}
		}
		else
		{
			Outcome.DisplayName = FText::FromString(FString::Printf(TEXT("%s Pills"), *Pair.Key.ToString()));
		}
		return Outcome;
	}

	// Multiple ingredients but no recipe -> always a mystery pill
	//		- If no ingredient has a real side effect, the effect stays None and the customer gives a generic reaction
	return MakeMystery(IngredientEffects);
}

const UPillRecipeData* UPillRecipeResolver::FindMatchingRecipe(const TMap<FName, int32>& UsedIngredients, const TArray<UPillRecipeData*>& KnownRecipes, bool bMatchFireLevel, EFireLevel FireLevel)
{
	for (const UPillRecipeData* Recipe : KnownRecipes)
	{
		if (!Recipe || Recipe->Requirements.Num() == 0)
		{
			continue;
		}

		// Check fire level first if required
		if (bMatchFireLevel && Recipe->RequiredFireLevel != FireLevel)
		{
			continue;
		}

		// Ingredient types must match exactly
		//		- The distinct ingredient TYPES used must exactly equal the recipe's required set, extra ingredient TYPES the recipe doesn't call for should not silently match.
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

// Collect Mystery-eligible side effects of the used ingredients (no None, no Flavour, no duplicates)
TArray<EPillSideEffect> UPillRecipeResolver::CollectIngredientSideEffects(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase)
{
	TArray<EPillSideEffect> Effects;
	for (const TPair<FName, int32>& Pair : UsedIngredients)
	{
		const UItemData* const* IngredientPtr = IngredientDatabase.Find(Pair.Key);
		if (IngredientPtr && *IngredientPtr)
		{
			const EPillSideEffect Effect = (*IngredientPtr)->SideEffect;
			if (Effect != EPillSideEffect::None && Effect != EPillSideEffect::Flavour)
			{
				Effects.AddUnique(Effect);
			}
		}
	}
	return Effects;
}

void UPillRecipeResolver::AnalyseOverAdded(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase, const UPillRecipeData* Recipe, FName& OutFlavourIngredientID, TArray<EPillSideEffect>& OutMysteryEffects)
{
	OutFlavourIngredientID = NAME_None;
	OutMysteryEffects.Reset();
	int32 BestFlavourExcess = 0;

	for (const FPillRecipeRequirement& Req : Recipe->Requirements)
	{
		// Only ingredients used MORE than the recipe asks for matter here
		const int32* UsedQty = UsedIngredients.Find(Req.IngredientID);
		const int32 Excess = UsedQty ? (*UsedQty - Req.RequiredQuantity) : 0;
		if (Excess <= 0) continue;

		const UItemData* const* ItemPtr = IngredientDatabase.Find(Req.IngredientID);
		if (!ItemPtr || !*ItemPtr) continue;

		const EPillSideEffect Effect = (*ItemPtr)->SideEffect;
		if (Effect == EPillSideEffect::Flavour)
		{
			// The most over-added flavour ingredient names the pill
			if (Excess > BestFlavourExcess)
			{
				BestFlavourExcess = Excess;
				OutFlavourIngredientID = Req.IngredientID;
			}
		}
		else if (Effect != EPillSideEffect::None)
		{
			OutMysteryEffects.AddUnique(Effect); // Over-added ingredient with a real side effect
		}
	}
}

EPillSideEffect UPillRecipeResolver::CalcDominantSideEffect(const TMap<FName, int32>& UsedIngredients, const TMap<FName, UItemData*>& IngredientDatabase)
{
	// Add up the pieces used for each side effect
	TMap<EPillSideEffect, int32> Totals;
	for (const TPair<FName, int32>& Pair : UsedIngredients)
	{
		const UItemData* const* IngredientPtr = IngredientDatabase.Find(Pair.Key);
		if (!IngredientPtr || !*IngredientPtr)
		{
			continue;
		}

		// Flavour is harmless, so it never makes a customer angry
		const EPillSideEffect Effect = (*IngredientPtr)->SideEffect;
		if (Effect == EPillSideEffect::None || Effect == EPillSideEffect::Flavour)
		{
			continue;
		}
		Totals.FindOrAdd(Effect) += Pair.Value;
	}

	// Find the biggest total, keep every effect that ties for it
	int32 Best = 0;
	TArray<EPillSideEffect> Top;
	for (const TPair<EPillSideEffect, int32>& Pair : Totals)
	{
		if (Pair.Value > Best)
		{
			Best = Pair.Value;
			Top.Reset();
			Top.Add(Pair.Key);
		}
		else if (Pair.Value == Best)
		{
			Top.Add(Pair.Key);
		}
	}

	// A tie is picked randomly
	return Top.Num() > 0 ? Top[FMath::RandRange(0, Top.Num() - 1)] : EPillSideEffect::None;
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