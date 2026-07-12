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
	virtual void Interact() = 0;

	//Show UI text
	virtual FText GetInteractionText() const = 0;
};
