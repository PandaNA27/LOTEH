#include "JournalRecipePage.h"
#include "PillRecipeData.h"
#include "ItemData.h"

void UJournalRecipePage::SetRecipeData(UPillRecipeData* InRecipe, const TArray<UItemData*>& IngredientDatabase)
{
	RecipeData = InRecipe;

	CachedIngredientDB.Reset();
	for (UItemData* Item : IngredientDatabase)
	{
		if (Item)
		{
			CachedIngredientDB.Add(Item->ItemID, Item);
		}
	}

	if (RecipeData)
	{
		OnRecipeSet(RecipeData);
	}
}

FText UJournalRecipePage::GetIngredientDisplayName(FName IngredientID) const
{
	if (const UItemData* const* Found = CachedIngredientDB.Find(IngredientID))
	{
		return (*Found)->DisplayName;
	}
	return FText::FromName(IngredientID);
}

UTexture2D* UJournalRecipePage::GetIngredientIcon(FName IngredientID) const
{
	if (const UItemData* const* Found = CachedIngredientDB.Find(IngredientID))
	{
		return (*Found)->Icon;
	}
	return nullptr;
}
