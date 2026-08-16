// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TutorialManagerSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FTutorialStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText StepText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RequiredActionID;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialStepChanged, FText, StepText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialFinished);

UCLASS()
class LOTEH_API UTutorialManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void NotifyAction(FName ActionID);

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void StartTutorial();

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsTutorialActive() const { return bActive; }

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	FText GetCurrentStepText() const;

	UPROPERTY(BlueprintAssignable)
	FOnTutorialStepChanged OnTutorialStepChanged;

	UPROPERTY(BlueprintAssignable)
	FOnTutorialFinished OnTutorialFinished;

private:
	UPROPERTY()
	TArray<FTutorialStep> Steps;

	int32 CurrentStepIndex = 0;
	bool bActive = false;

	void BuildSteps();
	void AdvanceStep();
};