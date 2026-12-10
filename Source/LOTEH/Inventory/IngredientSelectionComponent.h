// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IngredientSelectionComponent.generated.h"

class UPlayerInventoryComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSelectionChanged);
//DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectionConfirmed, const TMap<FName, int32>&, ConfirmedIngredients);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectionConfirmed, TArray<FName>, ConfirmedIngredients);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LOTEH_API UIngredientSelectionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UIngredientSelectionComponent();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable)
	bool ToggleIngredient(FName IngredientID);

	UFUNCTION(BlueprintPure)
	bool IsSelected(FName IngredientID) const
	{
		return PendingSelection.Contains(IngredientID);
	}

	UFUNCTION(BlueprintPure)
	int32 GetSelectedCount() const
	{
		return PendingSelection.Num();
	}

	UFUNCTION(BlueprintPure)
	bool IsFull() const;
	/*{
		return PendingSelection.Num() >= MaxSelectable;
	}*/

	UFUNCTION(BlueprintPure)
	TArray<FName> GetPendingSelection() const
	{
		return PendingSelection;
	}

	// Everything shown in the player slots: carried + picked this visit
	UFUNCTION(BlueprintPure)
	TArray<FName> GetSlotIngredients() const;

	// Only what was picked this visit (not yet carried)
	UFUNCTION(BlueprintPure)
	int32 GetPendingQuantity(FName IngredientID) const;

	UFUNCTION(BlueprintCallable)
	void ConfirmSelection();

	UFUNCTION(BlueprintCallable)
	void DiscardSelection();

	UFUNCTION(BlueprintCallable)
	void ClearAll();

	UFUNCTION(BlueprintPure)
	const TArray<FName>& GetConfirmedIngredients() const
	{
		return ConfirmedIngredients;
	}

	UFUNCTION(BlueprintCallable)
	bool AddQuantity(FName IngredientID);

	UFUNCTION(BlueprintCallable)
	bool RemoveQuantity(FName IngredientID);

	UFUNCTION(BlueprintPure)
	int32 GetQuantity(FName IngredientID) const;

	UPROPERTY(BlueprintAssignable)
	FOnSelectionChanged OnSelectionChanged;

	UPROPERTY(BlueprintAssignable)
	FOnSelectionConfirmed OnSelectionConfirmed;

	UFUNCTION(BlueprintCallable)
	bool ConfirmForCrafting();

	UFUNCTION(BlueprintPure)
	const TMap<FName, int32>& GetConfirmedCraftingIngredients() const
	{
		return ConfirmedIngredientsWithQuantity;
	}

	// Clear the record after crafting is done
	UFUNCTION(BlueprintCallable)
	void ClearConfirmedCraftingIngredients();

private:
	bool IsTypeInUse(FName IngredientID) const;
	UPROPERTY()
	UPlayerInventoryComponent* Inventory = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Selection")
	int32 MaxSelectable = 5;

	UPROPERTY(EditDefaultsOnly, Category = "Selection")
	int32 MaxPerIngredient = 10;

	UPROPERTY()
	TMap<FName, int32> PendingQuantities;

	UPROPERTY()
	TArray<FName> PendingSelection;

	UPROPERTY()
	TArray<FName> ConfirmedIngredients;

	UPROPERTY()
	TMap<FName, int32> ConfirmedIngredientsWithQuantity;

	// Apply pending changes to the inventory
	void CommitPendingToInventory();
};
