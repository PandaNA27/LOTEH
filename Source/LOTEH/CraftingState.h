// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CraftingState.generated.h"

class UCraftingComponent;

UCLASS()
class LOTEH_API UCraftingState : public UObject
{
	GENERATED_BODY()

public:
	virtual void EnterState();
	virtual void ExitState();
	virtual void UpdateState(float DeltaTime);

protected:
	UPROPERTY()
	UCraftingComponent* CraftingOwner;

public:
	void SetOwnerComponent(UCraftingComponent* Owner);
};
