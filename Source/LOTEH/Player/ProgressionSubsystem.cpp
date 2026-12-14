#include "ProgressionSubsystem.h"

void UProgressionSubsystem::SetSpiritStones(int32 NewAmount)
{
	SpiritStones = FMath::Max(0, NewAmount);
	OnSpiritStonesChanged.Broadcast(SpiritStones);
}

void UProgressionSubsystem::AddSpiritStones(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}
	SpiritStones += Amount;
	OnSpiritStonesChanged.Broadcast(SpiritStones);
}

bool UProgressionSubsystem::TrySpendSpiritStones(int32 Amount)
{
	if (Amount < 0 || SpiritStones < Amount)
	{
		return false;
	}
	SpiritStones -= Amount;
	OnSpiritStonesChanged.Broadcast(SpiritStones);
	return true;
}

bool UProgressionSubsystem::UnlockRecipe(FName RecipeID)
{
	if (RecipeID.IsNone() || UnlockedRecipes.Contains(RecipeID))
	{
		return false;
	}
	UnlockedRecipes.Add(RecipeID);
	OnRecipeUnlocked.Broadcast(RecipeID);
	return true;
}

void UProgressionSubsystem::GrantStarterRecipes(const TArray<FName>& RecipeIDs)
{
	// Only once, so a level reload does not grant them again
	if (bStarterRecipesGranted)
	{
		return;
	}
	bStarterRecipesGranted = true;

	for (const FName& Id : RecipeIDs)
	{
		UnlockRecipe(Id);
	}
}

void UProgressionSubsystem::ResetProgress()
{
	SpiritStones = StartingSpiritStones;
	UnlockedRecipes.Reset();
	bStarterRecipesGranted = false;
	OnSpiritStonesChanged.Broadcast(SpiritStones);
}