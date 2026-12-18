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

	// Action ID that completes this step. 
	// Empty = auto-advance once the intro dialogue is done
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RequiredActionID;

	// Dialogue start line played when the step begins, empty = none
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName IntroLineId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float RequiredAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bLatchAction = false;

	// Tick = unlock free movement / look when this step begins (stays unlocked afterwards)
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool bUnlockMovement = false;

	// Effect ID broadcast when this step begins, Blueprints use it to do things (e.g. spawn customer)
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName StartEffectID;

	// Effect ID broadcast when this step is completed
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName CompleteEffectID;

	// Fast-forward the clock to this hour once this step is waiting for its action; negative = none
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float FastForwardToHour = -1.0f;

	// Real seconds the fast-forward takes
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float FastForwardRealSeconds = 8.0f;

	// Seconds to wait after the step begins before the intro dialogue plays (steps without intro do not wait)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float IntroDelay = 0.4f;

	// Dialogue played after the player completes this step's action (praise / lead into the next step)
	// the next step begins only after it ends. Empty = none
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName OutroLineId;

	// Seconds to wait after the action is done before OutroLine plays / the next step begins
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float OutroDelay = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialStepChanged, FText, StepText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialStepStage, FName, StepID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialEffect, FName, EffectID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFreeControlChanged, bool, bAllowed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialOutroFinished);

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

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void ResetTutorialState();

	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsTutorialActive() const { return bActive; }

	// Whether the whole tutorial is finished (kept across levels, other systems ask here)
	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsTutorialCompleted() const { return bTutorialCompleted; }

	UFUNCTION(BlueprintCallable, Category = "Tutorial")
	void MarkTutorialCompleted() { bTutorialCompleted = true; }

	// Whether the player may move / look freely. Always true when no tutorial is running
	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsFreeControlAllowed() const { return !bActive || bMovementUnlocked; }

	// All steps done but the outro dialogue has not finished yet (or not started yet)
	UFUNCTION(BlueprintPure, Category = "Tutorial")
	bool IsOutroPending() const { return bOutroPending; }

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

	// StartEffectID / CompleteEffectID of the steps are broadcast here
	UPROPERTY(BlueprintAssignable)
	FOnTutorialEffect OnTutorialStepEffect;

	// Movement / look lock changed (false = locked)
	UPROPERTY(BlueprintAssignable)
	FOnFreeControlChanged OnFreeControlChanged;

	// Outro dialogue finished (or there is none)
	UPROPERTY(BlueprintAssignable)
	FOnTutorialOutroFinished OnTutorialOutroFinished;

private:
	// Read the steps table and sort it
	void LoadSteps();
	void BeginStep();
	void BeginWaitingForAction();
	void AdvanceStep();
	bool PlayDialogue(FName LineId);
	void SetMovementUnlocked(bool bUnlocked);
	void FinishOutro();

	// Step outro (after the action) and moving on
	void PlayStepOutro();
	void GoToNextStep();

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

	bool bTutorialCompleted = false;

	bool bAcceptingActions = false; // Whether actions are accepted (false during dialogue)

	bool bPlayingIntro = false;	// Whether a step intro dialogue is playing
	
	bool bMovementUnlocked = false; // Free movement / look unlocked

	bool bOutroPending = false; // Steps done, outro not finished
	bool bOutroPlaying = false; // Outro dialogue is on screen
	bool bPlayingStepOutro = false; // A step's OutroLine is on screen

	float CurrentProgress = 0.0f;

	FTimerHandle IntroDelayHandle;
	FTimerHandle OutroDelayHandle;
	FTimerHandle StepOutroHandle;

	// Delay so a menu that just closed can finish resetting the input mode
	float IntroDelay = 0.4f;

	TSet<FName> LatchedActions;
};