// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "CraftingStage.h"
#include "CraftingState.generated.h"

class UCraftingComponent;

UENUM(BlueprintType)
enum class ECraftingDragDirection : uint8
{
	None,
	Up,
	Down,
	Left,
	Right
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCraftingStateFinished);

UCLASS(Abstract, Blueprintable)
class LOTEH_API UCraftingState : public UObject
{
	GENERATED_BODY()

public:
	virtual void EnterState();
	virtual void ExitState();
	virtual void UpdateState(float DeltaTime);

	//For Input
	virtual void StartInteraction();
	virtual void StopInteraction();
	virtual void UpdateInteraction(const FVector2D& DragDelta);
	virtual bool IsFinished() const;

protected:
	UPROPERTY()
	UCraftingComponent* CraftingOwner = nullptr;

	UPROPERTY()
	bool bFinished = false;

	static ECraftingDragDirection GetDominantDirection(const FVector2D& Delta);

public:
	void SetOwnerComponent(UCraftingComponent* Owner);
	void FinishState();

	virtual ECraftingStage GetStage() const PURE_VIRTUAL(UCraftingState::GetStage, return ECraftingStage::None;);

	UPROPERTY(BlueprintAssignable)
	FOnCraftingStateFinished OnStateFinished;
};
