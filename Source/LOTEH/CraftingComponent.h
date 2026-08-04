// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CraftingStage.h"
#include "CraftingComponent.generated.h"

class UCraftingState;
//class URecipeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCraftStageChanged, ECraftingStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCraftFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTablePhaseCompleted);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LOTEH_API UCraftingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCraftingComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	UCraftingState* CurrentState = nullptr;

	UPROPERTY()
	TMap<ECraftingStage, UCraftingState*> StateMap;

	UPROPERTY()
	ECraftingStage CurrentStage = ECraftingStage::None;

	UPROPERTY()
	TArray<FName> CurrentIngredients; //Selected ingredients before crafting starts

	/*UPROPERTY()
	URecipeData* CurrentRecipe = nullptr;*/

	bool bPowderReady = false; //Result from grinding stage

	void CreateStates();

	UFUNCTION()
	void HandleStateFinished();

public:
	UFUNCTION(BlueprintCallable)
	void StartCrafting(const TArray<FName>& Ingredients /*, URecipeData* Recipe*/);
	UFUNCTION(BlueprintCallable)
	void ChangeStage(ECraftingStage NewStage);
	UFUNCTION(BlueprintCallable) 
	void EnterFurnaceStage();

	UFUNCTION(BlueprintCallable)
	void NotifyInteractionStarted();
	UFUNCTION(BlueprintCallable)
	void NotifyInteractionStopped();
	UFUNCTION(BlueprintCallable)
	void NotifyInteractionUpdated(FVector2D DragDelta);

	UFUNCTION(BlueprintCallable)
	ECraftingStage GetCurrentStage() const 
	{ 
		return CurrentStage; 
	}
	UFUNCTION(BlueprintCallable)
	UCraftingState* GetCurrentState() const 
	{ 
		return CurrentState; 
	}
	UFUNCTION(BlueprintCallable)
	const TArray<FName>& GetIngredients() const 
	{ 
		return CurrentIngredients; 
	}

	/*UFUNCTION(BlueprintCallable)
	URecipeData* GetRecipe() const { return CurrentRecipe; }*/

	UFUNCTION(BlueprintPure) 
	bool IsPowderReady() const 
	{ 
		return bPowderReady; 
	}
	void SetPowderReady(bool bReady) { bPowderReady = bReady; }

	UPROPERTY(BlueprintAssignable)
	FOnCraftStageChanged OnCraftStageChanged;

	UPROPERTY(BlueprintAssignable)
	FOnCraftFinished OnCraftFinished;

	UPROPERTY(BlueprintAssignable) 
	FOnTablePhaseCompleted OnTablePhaseCompleted;
};
