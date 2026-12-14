#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProgressionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpiritStonesChanged, int32, NewAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRecipeUnlocked, FName, RecipeID);

// Progress kept across levels: spirit stones, unlocked recipes, tutorial-completed flag
UCLASS()
class LOTEH_API UProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// ---------- Spirit stone (currency) ----------
	UFUNCTION(BlueprintPure, Category = "Progression|Currency")
	int32 GetSpiritStones() const { return SpiritStones; }

	// Set directly, e.g. starting money
	UFUNCTION(BlueprintCallable, Category = "Progression|Currency")
	void SetSpiritStones(int32 NewAmount);

	UFUNCTION(BlueprintCallable, Category = "Progression|Currency")
	void AddSpiritStones(int32 Amount);

	// Returns false (and spends nothing) if not enough
	UFUNCTION(BlueprintCallable, Category = "Progression|Currency")
	bool TrySpendSpiritStones(int32 Amount);

	// ---------- Recipes ----------
	// Whether the player owns this recipe (journal tab checks this)
	UFUNCTION(BlueprintPure, Category = "Progression|Recipe")
	bool HasRecipe(FName RecipeID) const { return UnlockedRecipes.Contains(RecipeID); }

	// Returns true only if it was newly unlocked
	UFUNCTION(BlueprintCallable, Category = "Progression|Recipe")
	bool UnlockRecipe(FName RecipeID);

	// Give the starting recipes, only works once per game
	UFUNCTION(BlueprintCallable, Category = "Progression|Recipe")
	void GrantStarterRecipes(const TArray<FName>& RecipeIDs);

	UFUNCTION(BlueprintPure, Category = "Progression|Recipe")
	TArray<FName> GetUnlockedRecipes() const { return UnlockedRecipes.Array(); }

	// New game: clear everything
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void ResetProgress();

	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnSpiritStonesChanged OnSpiritStonesChanged;

	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnRecipeUnlocked OnRecipeUnlocked;

private:
	// New game starts with this many spirit stones
	static constexpr int32 StartingSpiritStones = 50;
	int32 SpiritStones = StartingSpiritStones;

	TSet<FName> UnlockedRecipes;
	bool bStarterRecipesGranted = false;
};