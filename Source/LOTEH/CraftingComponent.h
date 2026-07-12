// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CraftingComponent.generated.h"

UENUM(BlueprintType)
enum class ECraftingStage : uint8
{
	None,
	Grinding,
	Mixing,
	Molding,
	Furnace,
	Completed
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LOTEH_API UCraftingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCraftingComponent();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	ECraftingStage CurrentStage;

	UPROPERTY()
	TArray<FName> CurrentIngredients;

public:	
	UFUNCTION(BlueprintCallable)
	void StartCrafting(TArray<FName> Ingredients);

	UFUNCTION(BlueprintCallable)
	void ChangeStage(ECraftingStage NewStage);

	UFUNCTION(BlueprintCallable)
	ECraftingStage GetCurrentStage() const;
};
