// Fill out your copyright notice in the Description page of Project Settings.


#include "TutorialManagerSubsystem.h"
#include "DialogueSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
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

	CurrentStepIndex = 0;
	bActive = true;
	
	// Listen for dialogue end to know when to accept actions
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &UTutorialManagerSubsystem::HandleDialogueEnded);
	}

	BeginStep();
}

void UTutorialManagerSubsystem::BeginStep()
{
	if (Steps.IsValidIndex(CurrentStepIndex))
	{
		OnTutorialStepStarted.Broadcast(Steps[CurrentStepIndex].StepID);
	}

	CurrentProgress = 0.0f;
	bAcceptingActions = false;

	// If no intro dialogue: wait for the action right away
	if (!Steps.IsValidIndex(CurrentStepIndex) || Steps[CurrentStepIndex].IntroLineId.IsNone())
	{
		bPlayingIntro = false;
		BeginWaitingForAction();
		return;
	}

	// Wait briefly so a menu that just closed can finish resetting the input mode
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(IntroDelayHandle, this, &UTutorialManagerSubsystem::PlayStepIntro, IntroDelay, false);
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
	bAcceptingActions = true;

	if (Steps.IsValidIndex(CurrentStepIndex))
	{
		OnTutorialStepReady.Broadcast(Steps[CurrentStepIndex].StepID);
	}

	OnTutorialStepChanged.Broadcast(GetCurrentStepText()); //HUD hint shows only now
}

void UTutorialManagerSubsystem::HandleDialogueEnded()
{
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
	// Ignore any action received during dialogue
	if (!bActive || !bAcceptingActions || !Steps.IsValidIndex(CurrentStepIndex))
		return;

	if (Steps[CurrentStepIndex].RequiredActionID == ActionID)
	{
		AdvanceStep();
	}
}

void UTutorialManagerSubsystem::NotifyActionProgress(FName ActionID, float Amount)
{
	if (!bActive || !bAcceptingActions || !Steps.IsValidIndex(CurrentStepIndex))
		return;

	if (Steps[CurrentStepIndex].RequiredActionID != ActionID)
		return;

	CurrentProgress += Amount;

	if (CurrentProgress >= Steps[CurrentStepIndex].RequiredAmount)
	{
		AdvanceStep();
	}
}

void UTutorialManagerSubsystem::AdvanceStep()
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
	PlayDialogue(OutroLine); // Congratulation dialogue after the tutorial
}