#include "TutorialManagerSubsystem.h"
#include "DialogueSubsystem.h"
#include "TimeManager.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void UTutorialManagerSubsystem::ConfigureTutorial(UDataTable* InStepsTable, UDataTable* InDialogueTable, TSubclassOf<UUserWidget> InWidgetClass, FName InOutroLineId)
{
	StepsTable = InStepsTable;
	DialogueTable = InDialogueTable;
	DialogueWidgetClass = InWidgetClass;
	OutroLine = InOutroLineId;
}

void UTutorialManagerSubsystem::LoadSteps()
{
	Steps.Reset();
	if (!StepsTable)
	{
		return;
	}

	StepsTable->ForeachRow<FTutorialStep>(TEXT("LoadSteps"), [this](const FName& Key, const FTutorialStep& Row)
		{
			Steps.Add(Row);
		});

	// Row order is not guaranteed, so sort by the Order column
	Steps.Sort([](const FTutorialStep& A, const FTutorialStep& B)
		{
			return A.Order < B.Order;
		});
}

void UTutorialManagerSubsystem::StartTutorial()
{
	LoadSteps();
	if (Steps.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Tutorial] No steps loaded!"));
		return;
	}

	// Clear leftovers from a previous run
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(IntroDelayHandle);
		World->GetTimerManager().ClearTimer(StepOutroHandle);
		World->GetTimerManager().ClearTimer(OutroDelayHandle);
	}

	CurrentStepIndex = 0;
	bActive = true;
	bPlayingIntro = false;
	bPlayingStepOutro = false;
	bOutroPending = false;
	bOutroPlaying = false;

	LatchedActions.Reset();

	// Lock movement / look when the tutorial starts; a step with bUnlockMovement unlocks it
	bMovementUnlocked = false;
	OnFreeControlChanged.Broadcast(false);

	// Listen for dialogue end to know when to accept actions
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &UTutorialManagerSubsystem::HandleDialogueEnded);
	}

	BeginStep();
}

void UTutorialManagerSubsystem::SetMovementUnlocked(bool bUnlocked)
{
	if (bMovementUnlocked == bUnlocked)
	{
		return;
	}
	bMovementUnlocked = bUnlocked;
	OnFreeControlChanged.Broadcast(bMovementUnlocked);
}

// BeginStep -> [IntroDelay] -> IntroLine -> wait action -> [OutroDelay] -> OutroLine -> next step
void UTutorialManagerSubsystem::BeginStep()
{
	if (!Steps.IsValidIndex(CurrentStepIndex))
	{
		return;
	}

	// Copy the step: listeners may do anything during the broadcasts below
	const FTutorialStep Step = Steps[CurrentStepIndex];
	const int32 MyIndex = CurrentStepIndex;

	// Reset first so a listener calling NotifyAction early is ignored
	CurrentProgress = 0.0f;
	bAcceptingActions = false;

	UE_LOG(LogTemp, Warning, TEXT("[Tutorial] BeginStep %d : %s"), CurrentStepIndex, *Step.StepID.ToString());
	OnTutorialStepStarted.Broadcast(Step.StepID);

	if (Step.bUnlockMovement)
	{
		SetMovementUnlocked(true);
	}

	if (!Step.StartEffectID.IsNone())
	{
		OnTutorialStepEffect.Broadcast(Step.StartEffectID);
	}

	// A listener already moved on, stop here
	if (!bActive || CurrentStepIndex != MyIndex)
	{
		return;
	}

	// If no intro dialogue: wait for the action right away
	if (Step.IntroLineId.IsNone())
	{
		bPlayingIntro = false;
		BeginWaitingForAction();
		return;
	}

	// Wait IntroDelay (e.g. so a menu that just closed can reset the input mode), then play the intro
	UWorld* World = GetWorld();
	if (Step.IntroDelay > 0.0f && World)
	{
		World->GetTimerManager().SetTimer(IntroDelayHandle, this, &UTutorialManagerSubsystem::PlayStepIntro, Step.IntroDelay, false);
	}
	else
	{
		PlayStepIntro();
	}
}

void UTutorialManagerSubsystem::PlayStepIntro()
{
	if (!bActive || !Steps.IsValidIndex(CurrentStepIndex))
	{
		return;
	}

	// Set the flag first so a dialogue that ends instantly is not missed
	bPlayingIntro = true;
	if (!PlayDialogue(Steps[CurrentStepIndex].IntroLineId))
	{
		bPlayingIntro = false;
		BeginWaitingForAction();
	}
}

void UTutorialManagerSubsystem::BeginWaitingForAction()
{
	if (!bActive || !Steps.IsValidIndex(CurrentStepIndex))
	{
		return;
	}

	const FTutorialStep Step = Steps[CurrentStepIndex];
	const int32 MyIndex = CurrentStepIndex;

	bAcceptingActions = true;

	if (!Step.RequiredActionID.IsNone() && LatchedActions.Contains(Step.RequiredActionID))
	{
		LatchedActions.Remove(Step.RequiredActionID);
		AdvanceStep();
		return;
	}

	OnTutorialStepReady.Broadcast(Step.StepID);
	OnTutorialStepChanged.Broadcast(Step.StepText); //HUD hint shows only now

	// A listener already completed this step
	if (!bActive || CurrentStepIndex != MyIndex)
	{
		return;
	}

	// Time fast-forward (only tutorial steps trigger it, up to closing time)
	if (Step.FastForwardToHour >= 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			if (ATimeManager* TM = Cast<ATimeManager>(UGameplayStatics::GetActorOfClass(World, ATimeManager::StaticClass())))
			{
				TM->FastForwardToHour(Step.FastForwardToHour, FMath::Max(Step.FastForwardRealSeconds, 0.5f));
			}
		}
	}

	// No required action: this step only plays dialogue, move on
	if (Step.RequiredActionID.IsNone())
	{
		AdvanceStep();
	}
}

void UTutorialManagerSubsystem::HandleDialogueEnded()
{
	// Tutorial outro dialogue ended
	if (bOutroPlaying)
	{
		FinishOutro();
		return;
	}

	// A step's OutroLine ended: now the next step may begin
	if (bPlayingStepOutro)
	{
		bPlayingStepOutro = false;
		GoToNextStep();
		return;
	}

	// Only react to the end of a step intro dialogue
	if (!bPlayingIntro)
	{
		return;
	}

	bPlayingIntro = false;
	BeginWaitingForAction();
}

bool UTutorialManagerSubsystem::PlayDialogue(FName LineId)
{
	if (LineId.IsNone() || !DialogueTable || !DialogueWidgetClass)
	{
		return false;
	}

	UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this);
	return Dialogue && Dialogue->StartDialogue(DialogueTable, LineId, DialogueWidgetClass, true);
}

void UTutorialManagerSubsystem::NotifyAction(FName ActionID)
{
	UE_LOG(LogTemp, Warning, TEXT("[Tutorial] NotifyAction %s | bActive=%d Accepting=%d"), *ActionID.ToString(), bActive, bAcceptingActions);

	if (!bActive || !Steps.IsValidIndex(CurrentStepIndex))
	{
		return;
	}

	if (bAcceptingActions && Steps[CurrentStepIndex].RequiredActionID == ActionID)
	{
		AdvanceStep();
		return;
	}

	for (int32 i = CurrentStepIndex; i < Steps.Num(); i++)
	{
		if (Steps[i].RequiredActionID == ActionID && Steps[i].bLatchAction)
		{
			LatchedActions.Add(ActionID);
			UE_LOG(LogTemp, Warning, TEXT("[Tutorial] Latched action %s for step %d"), *ActionID.ToString(), i);
			break;
		}
	}
}

void UTutorialManagerSubsystem::NotifyActionProgress(FName ActionID, float Amount)
{
	if (!bActive || !bAcceptingActions || !Steps.IsValidIndex(CurrentStepIndex))
		return;

	if (Steps[CurrentStepIndex].RequiredActionID != ActionID)
		return;

	// Negative amount is allowed (e.g. un-select an ingredient)
	CurrentProgress = FMath::Max(0.0f, CurrentProgress + Amount);

	if (CurrentProgress >= Steps[CurrentStepIndex].RequiredAmount)
	{
		AdvanceStep();
	}
}

// Action done: hide the hint, wait OutroDelay, play OutroLine, only then go to the next step
void UTutorialManagerSubsystem::AdvanceStep()
{
	// Stop accepting right away so one action cannot complete two steps
	bAcceptingActions = false;

	// Hide the HUD hint while the outro / delay is running
	OnTutorialStepChanged.Broadcast(FText::GetEmpty());

	if (!Steps.IsValidIndex(CurrentStepIndex))
	{
		GoToNextStep();
		return;
	}

	const FTutorialStep Step = Steps[CurrentStepIndex];
	const int32 MyIndex = CurrentStepIndex;

	if (!Step.CompleteEffectID.IsNone())
	{
		OnTutorialStepEffect.Broadcast(Step.CompleteEffectID);
	}

	// A listener moved the tutorial on already
	if (!bActive || CurrentStepIndex != MyIndex)
	{
		return;
	}

	// Nothing to wait for or play: next step now
	if (Step.OutroLineId.IsNone() && Step.OutroDelay <= 0.0f)
	{
		GoToNextStep();
		return;
	}

	UWorld* World = GetWorld();
	if (Step.OutroDelay > 0.0f && World)
	{
		World->GetTimerManager().SetTimer(StepOutroHandle, this, &UTutorialManagerSubsystem::PlayStepOutro, Step.OutroDelay, false);
	}
	else
	{
		PlayStepOutro();
	}
}

void UTutorialManagerSubsystem::PlayStepOutro()
{
	if (!bActive || !Steps.IsValidIndex(CurrentStepIndex))
	{
		return;
	}

	// No OutroLine (delay only) or it could not start: move on
	bPlayingStepOutro = true;
	if (!PlayDialogue(Steps[CurrentStepIndex].OutroLineId))
	{
		bPlayingStepOutro = false;
		GoToNextStep();
	}
}

void UTutorialManagerSubsystem::GoToNextStep()
{
	CurrentStepIndex++;

	if (Steps.IsValidIndex(CurrentStepIndex))
	{
		BeginStep();
	}
	else
	{
		bActive = false;
		bAcceptingActions = false;
		bOutroPending = true; // Others wait for the outro through this flag
		OnTutorialFinished.Broadcast();

		// The outro is delayed as well
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(OutroDelayHandle, this, &UTutorialManagerSubsystem::PlayOutro, IntroDelay, false);
		}
		else
		{
			PlayOutro();
		}
	}
}

FText UTutorialManagerSubsystem::GetCurrentStepText() const
{
	return Steps.IsValidIndex(CurrentStepIndex) ? Steps[CurrentStepIndex].StepText : FText::GetEmpty();
}

void UTutorialManagerSubsystem::PlayOutro()
{
	// No outro configured, or it could not start: finish right away
	bOutroPlaying = true;
	if (!PlayDialogue(OutroLine)) // Closing dialogue after the whole tutorial
	{
		FinishOutro();
	}
}

void UTutorialManagerSubsystem::FinishOutro()
{
	bOutroPlaying = false;
	bOutroPending = false;
	OnTutorialOutroFinished.Broadcast();
}

void UTutorialManagerSubsystem::ResetTutorialState()
{
	// 1. Stop every timer that may still be waiting (intro / step outro / final outro)
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(IntroDelayHandle);
		World->GetTimerManager().ClearTimer(StepOutroHandle);
		World->GetTimerManager().ClearTimer(OutroDelayHandle);
	}

	// 2. Stop listening to the dialogue system (StartTutorial will bind again)
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &UTutorialManagerSubsystem::HandleDialogueEnded);
	}

	// 3. Set every flag back to its starting value
	bTutorialCompleted = false;
	bActive = false;
	bAcceptingActions = false;
	bPlayingIntro = false;
	bPlayingStepOutro = false;
	bOutroPending = false;
	bOutroPlaying = false;
	bMovementUnlocked = false;

	CurrentStepIndex = 0;
	CurrentProgress = 0.0f;

	// 4. Forget the loaded steps and the latched actions
	Steps.Reset();
	LatchedActions.Reset();
}