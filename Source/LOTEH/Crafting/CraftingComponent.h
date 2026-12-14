// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CraftingStage.h"
#include "CraftingTuningData.h"
#include "PillTypes.h"
#include "CraftingComponent.generated.h"

class UCraftingState;
class UItemData;
class UPillRecipeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCraftStageChanged, ECraftingStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCraftFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTablePhaseCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIngredientGround, FName, GroundIngredient);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFurnaceFailed, int32, AttemptsLeft, bool, bOutOfAttempts);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPillResolved, FPillOutcome, Outcome);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFurnaceWrongHeat, EFireLevel, RequiredLevel, EFireLevel, ActualLevel);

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
	TMap<FName, int32> CurrentIngredients; //Selected ingredients'id and amount before crafting starts

	bool bPowderReady = false; //Result from grinding stage
	bool bCraftInProgress = false; // true from StartCrafting until EndCraftSession (furnace done / failed)

	void CreateStates();

	UFUNCTION()
	void HandleStateFinished();

	UPROPERTY()
	TArray<FName> GrindQueue;

	UPROPERTY()
	FName CurrentGrindIngredient = NAME_None;

	void BuildGrindQueueFromIngredients();

	bool bReadyForFurnace = false; // true after molding finishes, until the furnace starts
	bool bFurnaceFailed = false;
	int32 FurnaceAttemptsUsed = 0;

	UPROPERTY()
	TMap<FName, UItemData*> IngredientDatabase;

	UPROPERTY()
	FPillOutcome LastOutcome;

	UPROPERTY()
	EFireLevel LastFireLevel = EFireLevel::Invalid;

	void ResolveCraftResult(bool bFailed, EFireLevel FireLevel);

	UPROPERTY()
	UPillRecipeData* ForcedRecipe = nullptr;

public:
	UFUNCTION(BlueprintCallable)
	void StartCrafting(const TMap<FName, int32>& Ingredients);

	UFUNCTION(BlueprintCallable)
	void ChangeStage(ECraftingStage NewStage);

	UFUNCTION(BlueprintCallable)
	void EnterFurnaceStage();

	UFUNCTION(BlueprintCallable, Category = "Crafting")
	void EndCraftSession();

	UFUNCTION(BlueprintPure, Category = "Crafting")
	bool IsCraftInProgress() const { return bCraftInProgress; }

	UFUNCTION(BlueprintPure, Category = "Crafting")
	bool IsReadyForFurnace() const { return bReadyForFurnace; }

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
	const TMap<FName, int32>& GetIngredients() const
	{
		return CurrentIngredients;
	}

	UFUNCTION(BlueprintPure)
	bool IsPowderReady() const
	{
		return bPowderReady;
	}
	void SetPowderReady(bool bReady) { bPowderReady = bReady; }

	UFUNCTION(BlueprintPure)
	bool DidFurnaceFail() const { return bFurnaceFailed; }

	UPROPERTY(BlueprintAssignable)
	FOnCraftStageChanged OnCraftStageChanged;

	UPROPERTY(BlueprintAssignable)
	FOnCraftFinished OnCraftFinished;

	UPROPERTY(BlueprintAssignable)
	FOnFurnaceFailed OnFurnaceFailed;

	// -1 means unlimited
	UFUNCTION(BlueprintPure)
	int32 GetFurnaceAttemptsLeft() const;

	UPROPERTY(BlueprintAssignable)
	FOnTablePhaseCompleted OnTablePhaseCompleted;

	/*UFUNCTION(BlueprintPure)
	FName GetCurrentGrindIngredient() const
	{
		return GrindQueue.IsValidIndex(GrindIndex) ? GrindQueue[GrindIndex] : NAME_None;
	}

	UFUNCTION(BlueprintPure)
	int32 GetCurrentGrindQuantity() const
	{
		const int32* Qty = CurrentIngredients.Find(GetCurrentGrindIngredient());
		return Qty ? *Qty : 0;
	}*/

	UFUNCTION(BlueprintCallable, Category = "Crafting")
	void SetCurrentGrindIngredient(FName IngredientID);

	UFUNCTION(BlueprintPure, Category = "Crafting")
	FName GetCurrentGrindIngredient() const { return CurrentGrindIngredient; }

	UFUNCTION(BlueprintPure, Category = "Crafting")
	TArray<FName> GetRemainingGrindIngredients() const { return GrindQueue; }

	UFUNCTION(BlueprintPure, Category = "Crafting")
	int32 GetCurrentGrindQuantity() const;

	bool AdvanceGrindQueue();

	UPROPERTY(BlueprintAssignable)
	FOnIngredientGround OnIngredientGround;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting")
	UCraftingTuningData* TuningData = nullptr;

	UFUNCTION(BlueprintPure)
	UCraftingTuningData* GetTuningData() const { return TuningData; }

	// All ingredient ItemData (fill in Details panel)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting|Pill")
	TArray<UItemData*> IngredientAssets;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting|Pill")
	TArray<UPillRecipeData*> KnownRecipes;

	// Staff fee rate
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crafting|Pill")
	float StaffFeeRate = 0.1f;

	// The latest pill result
	UFUNCTION(BlueprintPure, Category = "Crafting")
	FPillOutcome GetLastOutcome() const { return LastOutcome; }

	// Fire level used in the latest craft
	UFUNCTION(BlueprintPure, Category = "Crafting")
	EFireLevel GetLastFireLevel() const { return LastFireLevel; }

	UPROPERTY(BlueprintAssignable)
	FOnPillResolved OnPillResolved;

	// Tutorial only: the furnace never gives a final result until the heat matches this recipe. nullptr = off.
	UFUNCTION(BlueprintCallable, Category = "Crafting")
	void SetForcedRecipe(UPillRecipeData* Recipe) { ForcedRecipe = Recipe; }

	UPROPERTY(BlueprintAssignable)
	FOnFurnaceWrongHeat OnFurnaceWrongHeat;
};
