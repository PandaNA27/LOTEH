#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JournalRecipePage.generated.h"

class UPillRecipeData;
class UItemData;

UCLASS()
class LOTEH_API UJournalRecipePage : public UUserWidget
{
	GENERATED_BODY()

public:
	// Call from the journal when switching pages
	UFUNCTION(BlueprintCallable, Category = "Journal|Recipe")
	void SetRecipeData(UPillRecipeData* InRecipe, const TArray<UItemData*>& IngredientDatabase);

	UFUNCTION(BlueprintPure, Category = "Journal|Recipe")
	UPillRecipeData* GetRecipeData() const { return RecipeData; }

protected:
	// Fires after SetRecipeData validates the input.
	UFUNCTION(BlueprintImplementableEvent, Category = "Journal|Recipe")
	void OnRecipeSet(UPillRecipeData* Recipe);

	// Helper: returns the display name for an ingredient ID by looking it up in the database
	UFUNCTION(BlueprintPure, Category = "Journal|Recipe")
	FText GetIngredientDisplayName(FName IngredientID) const;

	// Helper: returns the icon texture for an ingredient ID
	UFUNCTION(BlueprintPure, Category = "Journal|Recipe")
	UTexture2D* GetIngredientIcon(FName IngredientID) const;

private:
	UPROPERTY()
	UPillRecipeData* RecipeData = nullptr;

	UPROPERTY()
	TMap<FName, UItemData*> CachedIngredientDB;
};
