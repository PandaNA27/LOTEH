#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CustomerOrderTypes.h"
#include "MerchantSubsystem.h" // FMerchantConfig
#include "PillTypes.h" // EPillSideEffect
#include "CustomerDirector.generated.h"

class UDataTable;
class UUserWidget;
class UTexture2D;
class AOperationManager;
class ATimeManager;
class UCustomerOrderSubsystem;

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

	// Reaction lines after a pill is handed over (DialogueLine table)
	// Rows: React_Correct, React_Wrong, React_Failed, React_<SideEffect> (e.g. React_Nosebleed). Chain more lines with NextLineId
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	TObjectPtr<UDataTable> ReactionDialogueTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	int32 MaxFailures = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Setup")
	int32 MaxDeferredPerDay = 2;

	// ---------- Merchant (panda) ----------
	// Dialogue lines, shop widget, stock size, visit interval and arrival hour of the merchant
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Merchant")
	FMerchantConfig MerchantConfig;

	// On a visit day the merchant comes only after this many random customers were served that day
	// (1 = he is the second visitor, 0 = he comes first). After closing time he comes anyway
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Merchant", meta = (ClampMin = "0"))
	int32 MerchantAfterFillerCount = 1;

	// ---------- Pacing (game hours) ----------
	// Game hours after the shop opens before the first customer, keep it short so the player knows what to do
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.0"))
	float FirstCustomerDelayHours = 0.1f;

	// Min gap between customers
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.0"))
	float MinGapBetweenCustomersHours = 0.3f;

	// Overall cap of random customers per day, 0 = no cap.
	// Each phase (Morning / Noon / Afternoon) also has its own cap and its own wait time
	// in OperationManager > Phase Configs.
	// IMPORTANT: this cap is shared by all phases. If it is smaller than the sum of
	// MaxRandomCustomersInPhase of the three phases, the last phase (Afternoon) gets no customers
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0"))
	int32 MaxFillersPerDay = 3;

	// The wait before the next random customer (NextCustomerMin/MaxDelaySeconds in Phase Configs)
	// is written as "seconds of a day that lasts this many real seconds".
	// It is converted into game hours: Hours = Seconds * 24 / this value.
	// Example: Phase wait 10~30 and this = 600 -> 0.4~1.2 game hours, whatever RealSecondsPerGameDay is.
	// Set it to the day length you had in mind when you typed the seconds (TimeManager default = 600)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "1.0"))
	float DelayReferenceDaySeconds = 600.0f;

	// Real seconds before the next queued customer after closing time
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Customer|Pacing", meta = (ClampMin = "0.0"))
	float AfterHoursNextVisitDelay = 1.5f;

	// ---------- Called from Blueprint ----------
	// Call when the customer has reached the counter (walk-in done)
	// The dialogue starts after this
	UFUNCTION(BlueprintCallable, Category = "Customer")
	void NotifyCustomerReady();

	// Call when the leaving animation is done
	UFUNCTION(BlueprintCallable, Category = "Customer")
	void NotifyCustomerLeft();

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

	// Debug: print why customers may not be coming (bind to a key in Blueprint)
	UFUNCTION(BlueprintCallable, Category = "Customer|Debug")
	void DebugPrintState();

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

	// The customer starts reacting to the pill. Blueprint can play an expression / animation
	// SideEffect is the dominant side effect of the pill (None for a correct or plain wrong pill)
	UFUNCTION(BlueprintImplementableEvent, Category = "Customer")
	void OnPillReactionStarted(bool bCorrect, EPillSideEffect SideEffect);

	// The reaction dialogue is over, the customer is about to leave
	UFUNCTION(BlueprintImplementableEvent, Category = "Customer")
	void OnPillReactionFinished();

	// Order dialogue is over (accepted or not), Blueprint blends the camera back to the player
	UFUNCTION(BlueprintImplementableEvent, Category = "Customer")
	void OnOrderDialogueFinished(bool bAccepted, int32 OrderId);

private:
	enum class EVisitState : uint8
	{
		None,
		Arriving,
		Ordering,
		WaitingForPill,
		Merchant, // Merchant is talking / shop UI is open
		Reacting, // The customer is reacting to the pill they got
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

	// The reaction dialogue is over, now the customer leaves
	UFUNCTION()
	void HandleReactionDialogueEnded();

	// The merchant visit is over (player confirmed), let him walk out
	UFUNCTION()
	void HandleMerchantVisitFinished();

	// Scheduling
	void RefreshQueue();
	void EnqueueVisit(const FCustomerVisit& Visit);
	void TryStartNextVisit();
	void TryStartFiller(float NowAbs);
	void DeliverByCrane(FName DefId);

	// Start the wait for the next random customer. The wait is random between the phase's
	// Min/Max delay, converted to GAME hours (see DelayReferenceDaySeconds), so it follows the game clock.
	// Safe to call many times: it does nothing if a wait is already running,
	// someone is at the counter, or today's / this phase's customer limit is reached
	void ScheduleNextCustomerSoon();

	// Called on every clock tick: when the wait is over, a random customer may come
	void UpdateFillerWait();

	// Today's overall cap used up? (MaxFillersPerDay = 0 means no cap)
	bool IsDailyFillerCapReached() const { return MaxFillersPerDay > 0 && FillerCountToday >= MaxFillersPerDay; }

	float GetNowAbsHour() const;

	// Visit flow
	void BeginVisit(const FCustomerVisit& Visit);
	void StartOrderDialogue();
	void BeginLeaving(ECustomerLeaveReason Reason);
	void FinishRefuse();

	// Play the reaction lines for the pill just handed over. False = no reaction (no table / line / dialogue busy)
	bool StartPillReaction(bool bCorrect, ECustomerLeaveReason LeaveAfter);
	FName PickReactionLineId(bool bCorrect, const FPillOutcome& Pill) const;

	// Merchant
	void QueueMerchantVisitIfDue();
	void StartMerchantVisit();

	UPROPERTY()
	TObjectPtr<UCustomerOrderSubsystem> OrderSubsystem;

	UPROPERTY()
	TObjectPtr<UMerchantSubsystem> MerchantSubsystem;

	TArray<FCustomerVisit> VisitQueue; // Due and waiting to come in
	FCustomerVisit CurrentVisit;
	bool bHasVisit = false;
	EVisitState VisitState = EVisitState::None;

	float NextVisitAbsHour = 0.0f; // Earliest time the next visit may start
	int32 FillerCountToday = 0;

	// How many random customers already came in the current phase (reset when the phase changes)
	int32 FillerCountThisPhase = 0;

	// True when the wait is over and "a random customer may come now".
	// TryStartFiller uses it up (sets it back to false) when it picks a customer
	bool bFillerDue = false;

	// True while waiting for NextFillerAbsHour (game time), replaces the old real-time timer
	bool bFillerWaiting = false;
	float NextFillerAbsHour = 0.0f;

	bool IsTutorialRunning() const;
	bool bRefusing = false;
	bool bGameOver = false;
	ECustomerLeaveReason PendingLeaveReason = ECustomerLeaveReason::Delivered; // Used after the reaction

	int32 DialogueRetryCount = 0;
	static constexpr int32 MaxDialogueRetries = 30;
	static constexpr float DialogueRetrySeconds = 1.0f;

	FTimerHandle DialogueRetryHandle;
	FTimerHandle NextVisitHandle;
	FTimerHandle TutorialEndHandle;
};