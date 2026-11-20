#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Components/SlateWrapperTypes.h"
#include "LotehDialogueTypes.h"
#include "DialogueSubsystem.generated.h"

class UDataTable;
class UUserWidget;
class ATimeManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDialogueStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDialogueEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueEffect, FName, EffectId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueLineShown, const FDialogueLine&, Line); // Fired on every new line, Blueprint UI listens to refresh

UCLASS()
class LOTEH_API UDialogueSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UDialogueSubsystem* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	bool StartDialogue(UDataTable* Table, FName StartLineId, TSubclassOf<UUserWidget> WidgetClass, bool bPauseClock = true);

	// Continue when the line has no choices
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void Advance();

	// Pick a choice: 0 = A, 1 = B
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void SelectChoice(int32 ChoiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	void EndDialogue();

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool IsDialogueActive() const { return bActive; }

	// Waiting for the next line (DelayBefore); Advance / SelectChoice are ignored meanwhile
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool IsWaitingForLine() const { return bWaitingForLine; }

	// Let UI pull the current line so it never misses the first one
	UFUNCTION(BlueprintPure, Category = "Dialogue")
	FDialogueLine GetCurrentLine() const { return CurrentLine; }

	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueStarted OnDialogueStarted;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueEnded OnDialogueEnded;

	// Broadcast effect name on line shown or choice picked
	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueEffect OnDialogueEffect;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue|Events")
	FOnDialogueLineShown OnDialogueLineShown;

private:
	// Look up the line and handle the wait; the line is only shown after the wait
	void ShowLine(FName LineId);

	// Actually show a line: fire effect and event
	void DisplayLine(const FDialogueLine& Row);

	UFUNCTION()
	void HandleLineDelayFinished();

	UPROPERTY()
	TObjectPtr<UDataTable> CurrentTable;

	UPROPERTY()
	TObjectPtr<UUserWidget> Widget;

	// TimeManager we paused, resumed on end
	TWeakObjectPtr<ATimeManager> PausedTimeManager;

	FDialogueLine CurrentLine;
	bool bActive = false;
	bool bPrevShowMouseCursor = false;

	// Line wait state
	FDialogueLine PendingLine;
	FTimerHandle LineDelayHandle;
	bool bWaitingForLine = false;
	ESlateVisibility WidgetVisibility = ESlateVisibility::SelfHitTestInvisible;
};