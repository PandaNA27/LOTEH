// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "GrindingState.generated.h"

UCLASS()
class LOTEH_API UGrindingState : public UCraftingState
{
	GENERATED_BODY()

public:
	virtual void EnterState() override;
	virtual void UpdateState(float DeltaTime) override;

private:
	float GrindProgress = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Grinding")
	float RequiredProgress = 100.f;

public:
	void AddGrindingProgress(float Amount);
	bool IsFinished() const;
};
