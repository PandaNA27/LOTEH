// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class LOTEH_API IInteractableInterface
{
	GENERATED_BODY()

public:
	//When player press 'E'
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void Interact();

	//Show UI text
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	FText GetInteractionText() const;

	//Mouse press down
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void StartInteraction();

	//Mouse release
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void StopInteraction();

	//Mouse movement
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void UpdateInteraction(float MouseDelta);
};
