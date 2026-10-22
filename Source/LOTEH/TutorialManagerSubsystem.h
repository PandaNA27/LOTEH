// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TutorialManagerSubsystem.generated.h"

class UUserWidget;

USTRUCT(BlueprintType)
struct FTutorialStep : public FTableRowBase // One row of the tutorial steps table
{
	GENERATED_BODY()

	// Run order, lower runs first
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText StepText;

	// Scene scripts use this to know which step is running
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName StepID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RequiredActionID;

	// Dialogue start line played when the step begins, empty = none
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName IntroLineId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float RequiredAmount = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialStepChanged, FText, StepText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialStepStage, FName, StepID);

UCLASS()
class LOTEH_API UTutorialManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Set tables and UI, call before StartTutorial
	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ConfigureTutorial(UDataTable* InStepsTable, UDataTable* InDialogueTable, TSubclassOf<UUserWidget> InWidgetClass, FName InOutroLineId);

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void NotifyAction(FName ActionID);

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void NotifyActionProgress(FName ActionID, float Amount);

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

	// Fired when a step begins (before its intro dialogue)
	UPROPERTY(BlueprintAssignable)
	FOnTutorialStepStage OnTutorialStepStarted;

	// Fired when the intro is done and the step accepts actions
	UPROPERTY(BlueprintAssignable)
	FOnTutorialStepStage OnTutorialStepReady;

private:
	// Read the steps table and sort it
	void LoadSteps();
	void BeginStep();
	void BeginWaitingForAction();
	void AdvanceStep();
	bool PlayDialogue(FName LineId);

	UFUNCTION()
	void HandleDialogueEnded();

	// Play the step intro dialogue after a short delay
	void PlayStepIntro();

	// Play the outro dialogue after a short delay
	void PlayOutro();

	UPROPERTY()
	TArray<FTutorialStep> Steps;

	UPROPERTY()
	TObjectPtr<UDataTable> StepsTable;

	UPROPERTY()
	TObjectPtr<UDataTable> DialogueTable;

	UPROPERTY()
	TSubclassOf<UUserWidget> DialogueWidgetClass;

	FName OutroLine; // Dialogue played after the tutorial finishes

	int32 CurrentStepIndex = 0;
	bool bActive = false;

	bool bAcceptingActions = false; // Whether actions are accepted (false during dialogue)

	bool bPlayingIntro = false;	// Whether a step intro dialogue is playing

	float CurrentProgress = 0.0f;

	FTimerHandle IntroDelayHandle;
	FTimerHandle OutroDelayHandle;

	// Delay so a menu that just closed can finish resetting the input mode
	float IntroDelay = 0.4f;
};