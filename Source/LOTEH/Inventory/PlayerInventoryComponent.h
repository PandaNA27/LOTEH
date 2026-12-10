#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StorageComponent.h"
#include "PlayerInventoryComponent.generated.h"


// Fired whenever the carried items change: the inventory menu refreshes / rebuilds its list on it
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LOTEH_API UPlayerInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UPlayerInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MaxSlots = 5; //Max number of ingredient slots player can carry

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	TArray<FStorageSlot> InventorySlots;

public:
	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(FName ItemID, int32 Amount);

	// Whether it would fit (adds nothing)
	// The merchant checks this before buying
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool CanAddItem(FName ItemID, int32 Amount) const;

	// How many more of this item the backpack can take (the merchant's "can buy" number uses it)
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetAddableAmount(FName ItemID) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(FName ItemID, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetItemQuantity(FName ItemID) const;

	// Only slots that really hold something (Quantity > 0), safe to build the menu from
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FStorageSlot> GetInventorySlots() const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	TMap<FName, int32> GetInventoryAsMap() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void ClearInventory();
};