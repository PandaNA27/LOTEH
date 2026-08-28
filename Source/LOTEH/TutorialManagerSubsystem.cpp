// Fill out your copyright notice in the Description page of Project Settings.


#include "TutorialManagerSubsystem.h"

void UTutorialManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BuildSteps();
}

void UTutorialManagerSubsystem::BuildSteps()
{
	Steps = {
		{ FText::FromString(TEXT("Move your mouse to look around")), "MouseMoved" },
		{ FText::FromString(TEXT("Press 1 to open the Journal")), "JournalOpened" },
		{ FText::FromString(TEXT("Check the Pill Recipes to make a Pill")), "JournalTabViewed" },
		{ FText::FromString(TEXT("Press WASD to walk around")), "PlayerMoved" },
		{ FText::FromString(TEXT("Walk to the Cabinet")), "NearCabinet" },
		{ FText::FromString(TEXT("Press E to interact with the Cabinet")), "CabinetOpened" },
		{ FText::FromString(TEXT("Left Click on an ingredient to take it")), "IngredientTaken" },
		{ FText::FromString(TEXT("Left Click the minus button at the bottom ingredient slot to return an ingredient")), "IngredientReturned" },
		{ FText::FromString(TEXT("Press Proceed to collect Ingredients")), "Proceeded" },
		{ FText::FromString(TEXT("Go to the Pill Production Table and Press E")), "TableOpened" },
		{ FText::FromString(TEXT("Click and drag the ingredient to the grinder and grind it")), "IngredientGround" },
		{ FText::FromString(TEXT("Move up, down, left, right to mix ingredients")), "MixingDone" },
		{ FText::FromString(TEXT("Move up and down to mould the pills")), "MoldingDone" },
		{ FText::FromString(TEXT("Congratz you finished making a traditional pill! More to come soon!")), "TableCraftDone" },
		//{ FText::FromString(TEXT("Click on the right second drawer on the 3rd shelf to go to the furnace room")), "FurnaceEntered" },
		//{ FText::FromString(TEXT("Use spacebar to maintain the fire for the furnace")), "FurnaceMaintained" },
	};
}

void UTutorialManagerSubsystem::StartTutorial()
{
	CurrentStepIndex = 0;
	bActive = true;
	OnTutorialStepChanged.Broadcast(GetCurrentStepText());
}

void UTutorialManagerSubsystem::NotifyAction(FName ActionID)
{
	if (!bActive || !Steps.IsValidIndex(CurrentStepIndex))
		return;

	if (Steps[CurrentStepIndex].RequiredActionID == ActionID)
	{
		AdvanceStep();
	}
}

void UTutorialManagerSubsystem::AdvanceStep()
{
	CurrentStepIndex++;

	if (Steps.IsValidIndex(CurrentStepIndex))
	{
		OnTutorialStepChanged.Broadcast(GetCurrentStepText());
	}
	else
	{
		bActive = false;
		OnTutorialFinished.Broadcast();
	}
}

FText UTutorialManagerSubsystem::GetCurrentStepText() const
{
	return Steps.IsValidIndex(CurrentStepIndex) ? Steps[CurrentStepIndex].StepText : FText::GetEmpty();
}