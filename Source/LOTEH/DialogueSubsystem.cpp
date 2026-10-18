#include "DialogueSubsystem.h"
#include "TimeManager.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"
#include "PlayerCharacter.h"

UDialogueSubsystem* UDialogueSubsystem::Get(const UObject* WorldContext)
{
	if (!GEngine) 
		return nullptr;

	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull);
	if (!World) 
		return nullptr;

	UGameInstance* GI = World->GetGameInstance();

	return GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;
}

bool UDialogueSubsystem::StartDialogue(UDataTable* Table, FName StartLineId, TSubclassOf<UUserWidget> WidgetClass, bool bPauseClock)
{
	// Ignore if already active or args invalid
	if (bActive || !Table || !WidgetClass)
	{
		return false;
	}

	if (!Table->FindRow<FDialogueLine>(StartLineId, TEXT("StartDialogue")))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dialogue] Start line '%s' not found in table"), *StartLineId.ToString());
		return false;
	}

	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return false;
	}

	Widget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (!Widget)
	{
		return false;
	}

	CurrentTable = Table;
	bActive = true;

	Widget->AddToViewport(100);

	bPrevShowMouseCursor = PC->bShowMouseCursor;

	// During dialogue: show mouse, input goes to UI
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;

	// Only pause if the clock is running, so only then it gets resumed
	if (bPauseClock)
	{
		ATimeManager* TM = Cast<ATimeManager>(UGameplayStatics::GetActorOfClass(World, ATimeManager::StaticClass()));
		if (TM && TM->IsClockRunning())
		{
			TM->SetClockRunning(false);
			PausedTimeManager = TM;
		}
	}

	OnDialogueStarted.Broadcast();
	ShowLine(StartLineId);
	return true;
}

void UDialogueSubsystem::ShowLine(FName LineId)
{
	// Empty line ID = end of dialogue
	if (LineId.IsNone())
	{
		EndDialogue();
		return;
	}

	const FDialogueLine* Row = CurrentTable ? CurrentTable->FindRow<FDialogueLine>(LineId, TEXT("ShowLine")) : nullptr;
	if (!Row)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Dialogue] Line '%s' not found, ending dialogue"), *LineId.ToString());
		EndDialogue();
		return;
	}

	// Copy the row to avoid a dangling pointer
	CurrentLine = *Row;

	if (!CurrentLine.LineEffect.IsNone())
	{
		OnDialogueEffect.Broadcast(CurrentLine.LineEffect);
	}

	// A listener may have ended the dialogue already
	if (bActive)
	{
		OnDialogueLineShown.Broadcast(CurrentLine);
	}
}

void UDialogueSubsystem::Advance()
{
	// Must pick a choice when choices exist
	if (!bActive || CurrentLine.HasChoices())
	{
		return;
	}
	ShowLine(CurrentLine.NextLineId);
}

void UDialogueSubsystem::SelectChoice(int32 ChoiceIndex)
{
	if (!bActive || !CurrentLine.HasChoices())
	{
		return;
	}

	const bool bIsA = (ChoiceIndex == 0);
	const FName Effect = bIsA ? CurrentLine.ChoiceAEffect : CurrentLine.ChoiceBEffect;
	const FName Next = bIsA ? CurrentLine.ChoiceANext : CurrentLine.ChoiceBNext;

	if (!Effect.IsNone())
	{
		OnDialogueEffect.Broadcast(Effect);
	}

	// Effect may have ended the dialogue, check first
	if (bActive)
	{
		ShowLine(Next);
	}
}

void UDialogueSubsystem::EndDialogue()
{
	if (!bActive)
	{
		return;
	}
	bActive = false;

	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	CurrentTable = nullptr;
	CurrentLine = FDialogueLine();

	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (bPrevShowMouseCursor)
		{
			FInputModeGameAndUI RestoreMode;
			RestoreMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			RestoreMode.SetHideCursorDuringCapture(false);
			PC->SetInputMode(RestoreMode);
			PC->bShowMouseCursor = true;
		}
		else
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->bShowMouseCursor = false;
		}
	}

	// Resume in-game clock
	if (ATimeManager* TM = PausedTimeManager.Get())
	{
		TM->SetClockRunning(true);
	}
	PausedTimeManager.Reset();

	OnDialogueEnded.Broadcast();
}