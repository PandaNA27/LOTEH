#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CustomerOrderTypes.h"
#include "CustomerDirector.generated.h"

class UDataTable;
class UUserWidget;
class UTexture2D;
class AOperationManager;
class ATimeManager;
class UCustomerOrderSubsystem;

// Tutorial stage finished (fast-forwarded, closed, day 1 ready).
// Blueprint refreshes the level here
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialStageFinished);

// Customer director: placed in the level, decides who comes when, and wraps up the tutorial
UCLASS(Blueprintable)
class LOTEH_API ACustomerDirector : public AActor
{
	GENERATED_BODY()

public:
	ACustomerDirector();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// ---------- References & data ----------
	// Auto-found if empty
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	TObjectPtr<AOperationManager> OperationManagerRef;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	TObjectPtr<ATimeManager> TimeManagerRef;

	// Order def table (customer order CSV)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	TObjectPtr<UDataTable> OrderDefTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	TSubclassOf<UUserWidget> DialogueWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	int32 MaxFailures = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	int32 MaxDeferredPerDay = 2;

	// ---------- Pacing (game hours) ----------
	// Min gap between customers, also the wait before the first one
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.0"))
	float MinGapBetweenCustomersHours = 0.3f;

	// Random fillers: interval range, divided by the phase CustomerFrequencyMultiplier
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.1"))
	float FillerMinIntervalHours = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.1"))
	float FillerMaxIntervalHours = 4.0f;

	// Per-day cap, 0 = none (endless mode amount will be higher)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0"))
	int32 MaxFillersPerDay = 2;

	// Real seconds before the next queued customer after closing time
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.0"))
	float AfterHoursNextVisitDelay = 1.5f;

	// ---------- Tutorial ----------
	// Tutorial clock speed (<1 = slower)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Tutorial", meta = (ClampMin = "0.0"))
	float TutorialClockSpeedMultiplier = 0.15f;

	// Real seconds to fast-forward to closing time after the tutorial
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Tutorial", meta = (ClampMin = "0.5"))
	float TutorialFastForwardSeconds = 6.0f;

	// Delay after closing (curtain) before day 1 starts
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Tutorial", meta = (ClampMin = "0.0"))
	float TutorialEndDelaySeconds = 2.0f;

	UPROPERTY(BlueprintAssignable, Category = "Customer|Events")
	FOnTutorialStageFinished OnTutorialStageFinished;

	// ---------- Called from Blueprint ----------
	// Call when the customer has reached the counter (walk-in done)
	// The dialogue starts after this
	UFUNCTION(BlueprintCallable, Category = "Customer")
	void NotifyCustomerReady();

	// Call when the leaving animation is done
	UFUNCTION(BlueprintCallable, Category = "Customer")
	void NotifyCustomerLeft();

	// Blueprint plays the tutorial customer leave animation itself, then calls this when done
	// C++ then fast-forwards to closing, closes the shop, and starts day 1
	UFUNCTION(BlueprintCallable, Category = "Customer|Tutorial")
	void NotifyTutorialCustomerLeft();

	// Player tells the waiting customer "no materials, no deal" (counts as a failure)
	UFUNCTION(BlueprintCallable, Category = "Customer")
	void RefuseCurrentCustomer();

	UFUNCTION(BlueprintPure, Category = "Customer")
	bool HasActiveVisit() const { return bHasVisit; }

	UFUNCTION(BlueprintPure, Category = "Customer")
	FCustomerVisit GetCurrentVisit() const { return CurrentVisit; }

	// Current customer image, for the dialogue box
	UFUNCTION(BlueprintPure, Category = "Customer")
	UTexture2D* GetCurrentCustomerImage() const;

	// Current customer name for the dialogue box, empty = hidden
	UFUNCTION(BlueprintPure, Category = "Customer")
	FText GetCurrentCustomerName() const;

	UFUNCTION(BlueprintPure, Category = "Customer|Tutorial")
	bool IsTutorialStage() const;

protected:
	// Spawn the customer and walk to the counter. 
	// Default = arrives instantly; override in BP and call NotifyCustomerReady
	UFUNCTION(BlueprintNativeEvent, Category = "Customer")
	void SpawnCustomer(const FCustomerVisit& Visit, const FCustomerOrderDef& Def);

	// Customer leaves. 
	// Default = leaves instantly; override in BP and call NotifyCustomerLeft
	UFUNCTION(BlueprintNativeEvent, Category = "Customer")
	void CustomerLeave(const FCustomerVisit& Visit, ECustomerLeaveReason Reason);

	// Paper crane cutscene (the order is already in the journal)
	UFUNCTION(BlueprintImplementableEvent, Category = "Customer")
	void OnPaperCraneArrived(const FCustomerOrder& Order);

private:
	enum class EVisitState : uint8
	{
		None,
		Arriving,
		Ordering,
		WaitingForPill,
		Leaving
	};

	// Handlers
	UFUNCTION()
	void HandleShopOpened();

	UFUNCTION()
	void HandleShopClosed();

	UFUNCTION()
	void HandlePhaseChanged(EShopPhase NewPhase);

	UFUNCTION()
	void HandleClosingTime();

	UFUNCTION()
	void HandleTimeChanged(float NewHour);

	UFUNCTION()
	void HandleNewDayStarted(int32 NewDay);

	// Failure limit reached: stop everything, the bad ending is Blueprint
	UFUNCTION()
	void HandleFailureLimitReached();

	UFUNCTION()
	void HandleDialogueResolved(FName DefId, bool bAccepted, int32 OrderId);

	UFUNCTION()
	void HandleOrderEnded(const FCustomerOrder& Order, EOrderEndReason Reason, int32 Payment);

	UFUNCTION()
	void HandleRefuseDialogueEnded();

	UFUNCTION()
	void HandleFastForwardFinished();

	// Scheduling
	void RefreshQueue();
	void EnqueueVisit(const FCustomerVisit& Visit);
	void TryStartNextVisit();
	void TryStartFiller(float NowAbs);
	void ScheduleNextFiller(float NowAbs);
	void DeliverByCrane(FName DefId);
	float GetNowAbsHour() const;

	// Visit flow
	void BeginVisit(const FCustomerVisit& Visit);
	void StartOrderDialogue();
	void BeginLeaving(ECustomerLeaveReason Reason);
	void FinishRefuse();

	// Tutorial wrap-up
	void FinishTutorialStage();

	UPROPERTY()
	TObjectPtr<UCustomerOrderSubsystem> OrderSubsystem;

	TArray<FCustomerVisit> VisitQueue; // Due and waiting to come in
	FCustomerVisit CurrentVisit;
	bool bHasVisit = false;
	EVisitState VisitState = EVisitState::None;

	float NextVisitAbsHour = 0.0f; // Earliest time the next visit may start
	float NextFillerAbsHour = 0.0f;
	int32 FillerCountToday = 0;

	bool bTutorialStage = false;
	bool bTutorialWrapUp = false;
	bool bRefusing = false;
	bool bGameOver = false;

	int32 DialogueRetryCount = 0;
	static constexpr int32 MaxDialogueRetries = 30;
	static constexpr float DialogueRetrySeconds = 1.0f;

	FTimerHandle DialogueRetryHandle;
	FTimerHandle NextVisitHandle;
	FTimerHandle TutorialEndHandle;
};