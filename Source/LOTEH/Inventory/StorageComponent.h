// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StorageComponent.generated.h"

USTRUCT(BlueprintType)
struct FStorageSlot
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemID;

	UPROPERTY(EditAnywhere,BlueprintReadWrite)
	int32 Quantity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxStack = 99; //Max amount in a slot
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LOTEH_API UStorageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStorageComponent();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditAnywhere, Category = "Storage")
	int32 MaxSlots = 10; //Max number of slots

	//Actual storage data
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storage", meta = (AllowPrivateAccess = "true"))
	TArray<FStorageSlot> StorageSlots;

public:
	UFUNCTION(BlueprintCallable)
	bool AddItem(FName ItemID, int32 Amount);

	UFUNCTION(BlueprintCallable)
	bool RemoveItem(FName ItemID, int32 Amount);

	UFUNCTION(BlueprintCallable)
	int32 GetItemQuantity(FName ItemID) const;

	//For UI purpose
	UFUNCTION(BlueprintCallable)
	TArray<FStorageSlot> GetStorageSlots() const;
};
