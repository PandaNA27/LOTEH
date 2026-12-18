#include "CustomerDirector.h"
#include "CustomerOrderSubsystem.h"
#include "TutorialManagerSubsystem.h"
#include "DialogueSubsystem.h"
#include "OperationManager.h"
#include "TimeManager.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACustomerDirector::ACustomerDirector()
{
	PrimaryActorTick.bCanEverTick = false;
}

// =====================================================================
// Lifecycle
// =====================================================================
void ACustomerDirector::BeginPlay()
{
	Super::BeginPlay();

	UGameInstance* GI = GetGameInstance();
	OrderSubsystem = GI ? GI->GetSubsystem<UCustomerOrderSubsystem>() : nullptr;
	MerchantSubsystem = GI ? GI->GetSubsystem<UMerchantSubsystem>() : nullptr;

	if (!OperationManagerRef)
	{
		OperationManagerRef = Cast<AOperationManager>(UGameplayStatics::GetActorOfClass(this, AOperationManager::StaticClass()));
	}
	if (!TimeManagerRef && OperationManagerRef)
	{
		TimeManagerRef = OperationManagerRef->TimeManagerRef;
	}

	if (!OrderSubsystem || !OperationManagerRef || !TimeManagerRef)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CustomerDirector] Missing OrderSubsystem / OperationManager / TimeManager, director disabled"));
		return;
	}

	OrderSubsystem->InitOrderSystem(OrderDefTable, MaxFailures, MaxDeferredPerDay);

	OrderSubsystem->OnCustomerDialogueResolved.AddUniqueDynamic(this, &ACustomerDirector::HandleDialogueResolved);
	OrderSubsystem->OnOrderEnded.AddUniqueDynamic(this, &ACustomerDirector::HandleOrderEnded);
	OrderSubsystem->OnFailureLimitReached.AddUniqueDynamic(this, &ACustomerDirector::HandleFailureLimitReached);

	if (MerchantSubsystem)
	{
		MerchantSubsystem->InitMerchant(MerchantConfig);
		MerchantSubsystem->OnMerchantVisitFinished.AddUniqueDynamic(this, &ACustomerDirector::HandleMerchantVisitFinished);
	}

	UE_LOG(LogTemp, Warning, TEXT("[Director] Ready. OrderDefTable=%s rows=%d, MaxFillersPerDay=%d"),
		OrderDefTable ? *OrderDefTable->GetName() : TEXT("NONE (customers cannot be picked!)"),
		OrderDefTable ? OrderDefTable->GetRowNames().Num() : 0, MaxFillersPerDay);

	OperationManagerRef->OnShopOpened.AddUniqueDynamic(this, &ACustomerDirector::HandleShopOpened);
	OperationManagerRef->OnShopClosed.AddUniqueDynamic(this, &ACustomerDirector::HandleShopClosed);
	OperationManagerRef->OnShopPhaseChanged.AddUniqueDynamic(this, &ACustomerDirector::HandlePhaseChanged);
	OperationManagerRef->OnShopClosingTime.AddUniqueDynamic(this, &ACustomerDirector::HandleClosingTime);

	TimeManagerRef->OnTimeChanged.AddUniqueDynamic(this, &ACustomerDirector::HandleTimeChanged);
	TimeManagerRef->OnNewDayStarted.AddUniqueDynamic(this, &ACustomerDirector::HandleNewDayStarted);
}

void ACustomerDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Subsystems outlive the level, unbind on exit
	if (MerchantSubsystem)
	{
		MerchantSubsystem->OnMerchantVisitFinished.RemoveDynamic(this, &ACustomerDirector::HandleMerchantVisitFinished);
		// The level is going away: cancel a running merchant visit (UI, clock, input)
		MerchantSubsystem->AbortMerchantVisit();
	}

	if (OrderSubsystem)
	{
		OrderSubsystem->OnCustomerDialogueResolved.RemoveDynamic(this, &ACustomerDirector::HandleDialogueResolved);
		OrderSubsystem->OnOrderEnded.RemoveDynamic(this, &ACustomerDirector::HandleOrderEnded);
		OrderSubsystem->OnFailureLimitReached.RemoveDynamic(this, &ACustomerDirector::HandleFailureLimitReached);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleReactionDialogueEnded);
		}
	}

	Super::EndPlay(EndPlayReason);
}

float ACustomerDirector::GetNowAbsHour() const
{
	return TimeManagerRef ? TimeManagerRef->GetCurrentDay() * 24.0f + TimeManagerRef->GetCurrentHour() : 0.0f;
}

UTexture2D* ACustomerDirector::GetCurrentCustomerImage() const
{
	FCustomerOrderDef Def;
	if (bHasVisit && OrderSubsystem && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def))
	{
		return Def.CustomerImage;
	}
	return nullptr;
}

FText ACustomerDirector::GetCurrentCustomerName() const
{
	FCustomerOrderDef Def;
	if (bHasVisit && OrderSubsystem && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def))
	{
		return Def.CustomerName;
	}
	return FText::GetEmpty();

}
// =====================================================================
// Shop events
// =====================================================================
void ACustomerDirector::HandleShopOpened()
{
	UE_LOG(LogTemp, Warning, TEXT("[Director] Shop opened. TutorialRunning=%d"), IsTutorialRunning() ? 1 : 0);
	if (IsTutorialRunning() || !OrderSubsystem)
	{
		return; // The tutorial is driven by TutorialManager
	}

	// The first customer comes soon, later ones follow the normal filler interval
	const float Now = GetNowAbsHour();
	NextVisitAbsHour = Now + FirstCustomerDelayHours;

	// The first random customer needs no Min/Max wait: it is allowed as soon as the
	// short first delay above has passed. Later customers use the game-time wait
	bFillerWaiting = false;
	bFillerDue = true;

	RefreshQueue();
}

void ACustomerDirector::HandlePhaseChanged(EShopPhase NewPhase)
{
	if (IsTutorialRunning())
	{
		return;
	}

	// New phase: the phase customer counter starts again from 0
	FillerCountThisPhase = 0;

	// New session: queue the newly due fixed customers
	RefreshQueue();

	// The previous phase may have used up its customers, so nobody is on the way.
	// If the counter is empty and no customer is allowed yet, start the wait for the next one.
	// (When the shop has just opened, bFillerDue is already true, so this is skipped)
	if (!bHasVisit && !bFillerDue)
	{
		ScheduleNextCustomerSoon();
	}
}

void ACustomerDirector::HandleClosingTime()
{
	if (IsTutorialRunning())
	{
		return;
	}

	// Closing time: no more random customers, cancel the wait
	bFillerWaiting = false;
	bFillerDue = false;

	// already-due fixed customers still come in one by one
	if (!bHasVisit)
	{
		GetWorldTimerManager().SetTimer(NextVisitHandle, this, &ACustomerDirector::TryStartNextVisit, FMath::Max(0.1f, AfterHoursNextVisitDelay), false);
	}
}

void ACustomerDirector::HandleShopClosed()
{
	// Closed: clear whatever is left over
	if (MerchantSubsystem)
	{
		MerchantSubsystem->AbortMerchantVisit();
	}

	GetWorldTimerManager().ClearTimer(NextVisitHandle);
	GetWorldTimerManager().ClearTimer(DialogueRetryHandle);
	bFillerWaiting = false;
	bFillerDue = false;

	VisitQueue.Reset();
	bHasVisit = false;
	VisitState = EVisitState::None;
	CurrentVisit = FCustomerVisit();
	bRefusing = false;

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleReactionDialogueEnded);
		}
	}

	if (OrderSubsystem)
	{
		OrderSubsystem->ClearHeldOrder();
	}
}

void ACustomerDirector::HandleNewDayStarted(int32 NewDay)
{
	FillerCountToday = 0;
	FillerCountThisPhase = 0;

	// New day: the day income starts from 0 again
	if (OrderSubsystem)
	{
		OrderSubsystem->ResetDayIncome();
	}
}

void ACustomerDirector::HandleFailureLimitReached()
{
	// Bad ending: no more customers, the clock stops. Blueprint shows the game over screen
	bGameOver = true;
	bFillerDue = false;
	bFillerWaiting = false;
	GetWorldTimerManager().ClearTimer(NextVisitHandle);
	GetWorldTimerManager().ClearTimer(DialogueRetryHandle);
	VisitQueue.Reset();

	if (TimeManagerRef)
	{
		TimeManagerRef->SetClockRunning(false);
	}
}

void ACustomerDirector::HandleTimeChanged(float NewHour)
{
	if (IsTutorialRunning() || bHasVisit)
	{
		return;
	}

	// The merchant may become due while the clock runs (after enough customers)
	QueueMerchantVisitIfDue();

	// The game-time wait for the next random customer may be over now
	UpdateFillerWait();

	TryStartNextVisit();
}

// =====================================================================
// Scheduling
// =====================================================================
void ACustomerDirector::RefreshQueue()
{
	if (!OrderSubsystem || !OperationManagerRef || !TimeManagerRef || !OperationManagerRef->CanReceiveCustomerOrders())
	{
		return;
	}

	// 1.Deferred customers due to return
	for (const FCustomerOrder& Order : OrderSubsystem->ConsumeDueDeferredOrders())
	{
		FCustomerVisit Visit;
		Visit.Kind = ECustomerVisitKind::DeferredPickup;
		Visit.DefId = Order.DefId;
		Visit.OrderId = Order.OrderId;
		Visit.bIsFixed = (Order.Source == EOrderSource::Fixed);
		Visit.ArriveAbsHour = Order.DueStartAbsHour;
		EnqueueVisit(Visit);
	}

	// 2.Due fixed customers (including ones skipped earlier)
	const int32 Day = TimeManagerRef->GetCurrentDay();
	for (const FName& DefId : OrderSubsystem->ConsumeFixedDefsForSession(Day, OperationManagerRef->GetCurrentPhase()))
	{
		FCustomerOrderDef Def;
		if (!OrderSubsystem->GetOrderDef(DefId, Def))
		{
			continue;
		}

		// Delivery orders don't come in, the crane flies in
		if (Def.Type == EOrderType::Delivery)
		{
			DeliverByCrane(DefId);
			continue;
		}

		float SessionStart = 0.0f;
		for (const FShopPhaseConfig& Config : OperationManagerRef->PhaseConfigs)
		{
			if (Config.Phase == Def.FixedSession)
			{
				SessionStart = Config.StartHour;
				break;
			}
		}

		FCustomerVisit Visit;
		Visit.Kind = ECustomerVisitKind::NewOrder;
		Visit.DefId = DefId;
		Visit.bIsFixed = true;
		Visit.ArriveAbsHour = Def.FixedDay * 24.0f + (Def.FixedArrivalHour >= 0.0f ? Def.FixedArrivalHour : SessionStart);
		EnqueueVisit(Visit);
	}

	// 3.The merchant, if he is due today
	QueueMerchantVisitIfDue();

	TryStartNextVisit();
}

void ACustomerDirector::EnqueueVisit(const FCustomerVisit& Visit)
{
	// Sorted by arrival time, FIFO for ties
	int32 InsertAt = VisitQueue.Num();
	for (int32 i = 0; i < VisitQueue.Num(); ++i)
	{
		if (VisitQueue[i].ArriveAbsHour > Visit.ArriveAbsHour)
		{
			InsertAt = i;
			break;
		}
	}
	VisitQueue.Insert(Visit, InsertAt);

	// Register: closing is blocked while someone is queued
	OperationManagerRef->RegisterPendingCustomer();
}

void ACustomerDirector::TryStartNextVisit()
{
	if (bGameOver || IsTutorialRunning() || bHasVisit || !OrderSubsystem || !OperationManagerRef || !TimeManagerRef)
	{
		return;
	}
	if (!OperationManagerRef->IsShopOpen())
	{
		return;
	}

	const bool bAfterHours = OperationManagerRef->IsAfterHours();
	const float Now = GetNowAbsHour();

	// After closing time the clock is frozen, ignore gaps and arrival times
	if (!bAfterHours && Now < NextVisitAbsHour)
	{
		return;
	}

	while (VisitQueue.Num() > 0)
	{
		if (!bAfterHours && Now < VisitQueue[0].ArriveAbsHour)
		{
			return; // Fixed customer not due yet, don't squeeze a filler in
		}

		const FCustomerVisit Visit = VisitQueue[0];
		VisitQueue.RemoveAt(0);

		// A pickup order may have expired while queued
		FCustomerOrder Tmp;
		if (Visit.Kind == ECustomerVisitKind::DeferredPickup && !OrderSubsystem->GetOrderById(Visit.OrderId, Tmp))
		{
			OperationManagerRef->UnregisterPendingCustomer();
			continue;
		}

		BeginVisit(Visit);
		return;
	}

	TryStartFiller(Now);
}

void ACustomerDirector::ScheduleNextCustomerSoon()
{
	// Wrong moment: the shop is closed / after closing time / game over / tutorial
	if (bGameOver || IsTutorialRunning() || !OperationManagerRef || !OperationManagerRef->IsShopOpen() || OperationManagerRef->IsAfterHours())
	{
		return;
	}

	// Someone is still at the counter. This function is called again when they leave
	if (bHasVisit)
	{
		return;
	}

	// Today's random customer limit is used up
	if (IsDailyFillerCapReached())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] No more random customers today: daily cap %d/%d reached (raise MaxFillersPerDay if later phases stay empty)"),
			FillerCountToday, MaxFillersPerDay);
		return;
	}

	// The settings of the phase we are in now (Morning / Noon / Afternoon)
	const FShopPhaseConfig Phase = OperationManagerRef->GetCurrentPhaseConfig();

	// This phase already had all its random customers.
	// When the next phase starts, HandlePhaseChanged calls this function again
	if (FillerCountThisPhase >= Phase.MaxRandomCustomersInPhase)
	{
		return;
	}

	// A wait is already running: keep it, do not restart it
	// (otherwise calling this twice would push the arrival time back)
	if (bFillerWaiting)
	{
		return;
	}

	// While we wait, a random customer must not come
	bFillerDue = false;

	// Pick a random wait for this phase from the Min/Max values.
	// A busy phase uses short values, a quiet phase uses long values
	const float MaxDelay = FMath::Max(Phase.NextCustomerMinDelaySeconds, Phase.NextCustomerMaxDelaySeconds);
	const float DelaySeconds = FMath::Max(0.1f, FMath::FRandRange(Phase.NextCustomerMinDelaySeconds, MaxDelay));

	// Convert to GAME hours: the seconds are "seconds of a day lasting DelayReferenceDaySeconds",
	// so a shorter game day automatically makes customers come sooner in real time
	const float DelayHours = DelaySeconds * (24.0f / FMath::Max(DelayReferenceDaySeconds, 1.0f));

	bFillerWaiting = true;
	NextFillerAbsHour = GetNowAbsHour() + DelayHours;

	UE_LOG(LogTemp, Log, TEXT("[Director] Next random customer in %.2f game hours (%.1f ref seconds) at abs hour %.2f (phase %d/%d, today %d/%d)"),
		DelayHours, DelaySeconds, NextFillerAbsHour, FillerCountThisPhase, Phase.MaxRandomCustomersInPhase, FillerCountToday, MaxFillersPerDay);
}

void ACustomerDirector::UpdateFillerWait()
{
	if (!bFillerWaiting)
	{
		return;
	}

	// Check everything again, the situation may have changed while waiting
	if (bGameOver || IsTutorialRunning() || bHasVisit || !OperationManagerRef || !OperationManagerRef->IsShopOpen() || OperationManagerRef->IsAfterHours())
	{
		return;
	}

	const float Now = GetNowAbsHour();
	if (Now < NextFillerAbsHour)
	{
		return;
	}

	// "A random customer may come now"
	bFillerWaiting = false;
	bFillerDue = true;

	// The wait already acted as the gap between customers,
	// so remove the remaining minimum gap
	NextVisitAbsHour = Now;

	// The caller (HandleTimeChanged) runs TryStartNextVisit right after this.
	// It is the only place that lets a customer in and it refuses when bHasVisit is true,
	// so two customers can never be at the shop at the same time
}

void ACustomerDirector::TryStartFiller(float NowAbs)
{
	// Random customers: open hours only, capped per day
	if (OperationManagerRef->IsAfterHours() || !OperationManagerRef->CanReceiveCustomerOrders())
	{
		return;
	}
	if (IsDailyFillerCapReached())
	{
		return;
	}

	// This phase already had all its random customers
	if (FillerCountThisPhase >= OperationManagerRef->GetCurrentPhaseConfig().MaxRandomCustomersInPhase)
	{
		// Drop any leftover permission, so that the next phase starts with a normal wait
		// instead of letting a customer in the very second the phase changes
		bFillerDue = false;
		return;
	}

	// Not allowed until the wait is over
	if (!bFillerDue)
	{
		return;
	}

	// Use it up: the next random customer needs a new wait
	bFillerDue = false;

	const FName DefId = OrderSubsystem->PickRandomOrderDef();
	UE_LOG(LogTemp, Warning, TEXT("[Director] Filler picked def '%s'"), *DefId.ToString());
	FCustomerOrderDef Def;
	if (DefId.IsNone() || !OrderSubsystem->GetOrderDef(DefId, Def))
	{
		// Nothing could be picked (empty table or Deferred cap reached): try again later,
		// otherwise nobody would ever call the next customer
		ScheduleNextCustomerSoon();
		return;
	}

	++FillerCountToday;
	++FillerCountThisPhase;

	if (Def.Type == EOrderType::Delivery)
	{
		DeliverByCrane(DefId);

		// The crane brings nobody to the counter, so the next customer should still come soon
		ScheduleNextCustomerSoon();
		return;
	}

	FCustomerVisit Visit;
	Visit.Kind = ECustomerVisitKind::NewOrder;
	Visit.DefId = DefId;
	Visit.bIsFixed = false;
	Visit.ArriveAbsHour = NowAbs;

	OperationManagerRef->RegisterPendingCustomer();
	BeginVisit(Visit);
}

void ACustomerDirector::DeliverByCrane(FName DefId)
{
	// Crane order: auto accept, Blueprint plays the cutscene
	const int32 OrderId = OrderSubsystem->AcceptOrder(DefId);
	FCustomerOrder Order;
	if (OrderId >= 0 && OrderSubsystem->GetOrderById(OrderId, Order))
	{
		OnPaperCraneArrived(Order);
	}
}

// =====================================================================
// Visit flow
// =====================================================================
void ACustomerDirector::BeginVisit(const FCustomerVisit& Visit)
{
	// A customer (e.g. a fixed one) may arrive while the random-customer wait is still running.
	// Cancel it: when this customer leaves, NotifyCustomerLeft starts a fresh wait
	bFillerWaiting = false;

	CurrentVisit = Visit;
	bHasVisit = true;
	VisitState = EVisitState::Arriving;
	DialogueRetryCount = 0;

	{
		// Debug: which def / image / first dialogue line this visit uses
		FCustomerOrderDef DbgDef;
		const bool bFound = Visit.Kind != ECustomerVisitKind::Merchant && OrderSubsystem && OrderSubsystem->GetOrderDef(Visit.DefId, DbgDef);
		UE_LOG(LogTemp, Warning, TEXT("[Director] BeginVisit kind=%d def='%s' image='%s' startLine='%s'"),
			static_cast<int32>(Visit.Kind), *Visit.DefId.ToString(),
			(bFound && DbgDef.CustomerImage) ? *DbgDef.CustomerImage->GetName() : TEXT("NONE"),
			bFound ? *DbgDef.StartLineId.ToString() : TEXT("-"));
	}

	// The merchant has no order def: spawn him with an empty def (Blueprint branches on Visit.Kind)
	if (Visit.Kind == ECustomerVisitKind::Merchant)
	{
		// Keep last: the default implementation runs the rest synchronously
		const FCustomerVisit MerchantVisitCopy = CurrentVisit;
		SpawnCustomer(MerchantVisitCopy, FCustomerOrderDef());
		return;
	}

	FCustomerOrderDef Def;
	if (!OrderSubsystem->GetOrderDef(Visit.DefId, Def))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Def '%s' not found, skipping visit"), *Visit.DefId.ToString());
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}

	// Keep last: the default implementation runs the rest synchronously
	const FCustomerVisit VisitCopy = CurrentVisit;
	SpawnCustomer(VisitCopy, Def);
}

void ACustomerDirector::SpawnCustomer_Implementation(const FCustomerVisit& Visit, const FCustomerOrderDef& Def)
{
	NotifyCustomerReady();
}

void ACustomerDirector::NotifyCustomerReady()
{
	if (!bHasVisit || VisitState != EVisitState::Arriving)
	{
		return;
	}

	if (CurrentVisit.Kind == ECustomerVisitKind::Merchant)
	{
		StartMerchantVisit();
		return;
	}

	if (CurrentVisit.Kind == ECustomerVisitKind::NewOrder)
	{
		StartOrderDialogue();
		return;
	}

	// Pickup: wait for the pill, say the return line if any
	VisitState = EVisitState::WaitingForPill;
	OrderSubsystem->SetHeldOrder(CurrentVisit.OrderId);

	FCustomerOrderDef Def;
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;
	if (Dialogue && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def) && Def.DialogueTable && !Def.ReturnLineId.IsNone() && !Dialogue->IsDialogueActive())
	{
		Dialogue->StartDialogue(Def.DialogueTable, Def.ReturnLineId, DialogueWidgetClass, true);
	}
}

void ACustomerDirector::StartOrderDialogue()
{
	if (!bHasVisit || VisitState != EVisitState::Arriving)
	{
		return;
	}

	FCustomerOrderDef Def;
	if (!OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def))
	{
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}

	// No dialogue table: accept straight away
	if (!Def.DialogueTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Def '%s' has no DialogueTable, auto accepting"), *CurrentVisit.DefId.ToString());
		VisitState = EVisitState::Ordering;
		const int32 OrderId = OrderSubsystem->AcceptOrder(CurrentVisit.DefId);
		HandleDialogueResolved(CurrentVisit.DefId, OrderId >= 0, OrderId);
		return;
	}

	if (OrderSubsystem->StartCustomerOrderDialogue(CurrentVisit.DefId, DialogueWidgetClass))
	{
		VisitState = EVisitState::Ordering;
		return;
	}

	// Dialogue system is busy, retry shortly
	if (++DialogueRetryCount > MaxDialogueRetries)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Could not start dialogue for '%s', customer leaves"), *CurrentVisit.DefId.ToString());
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}
	GetWorldTimerManager().SetTimer(DialogueRetryHandle, this, &ACustomerDirector::StartOrderDialogue, DialogueRetrySeconds, false);
}

void ACustomerDirector::HandleDialogueResolved(FName DefId, bool bAccepted, int32 OrderId)
{
	if (!bHasVisit || VisitState != EVisitState::Ordering || CurrentVisit.DefId != DefId)
	{
		return;
	}

	OnOrderDialogueFinished(bAccepted, OrderId);

	// Player declined: the customer leaves on their own
	if (!bAccepted)
	{
		if (OperationManagerRef)
		{
			OperationManagerRef->RecordCustomerRejected();
		}

		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}

	CurrentVisit.OrderId = OrderId;

	FCustomerOrder Order;
	if (OrderSubsystem->GetOrderById(OrderId, Order) && Order.Type == EOrderType::OnSite)
	{
		// On-site: the customer waits until delivered, expired or refused
		VisitState = EVisitState::WaitingForPill;
		OrderSubsystem->SetHeldOrder(OrderId);
	}
	else
	{
		// Deferred: leaves after ordering
		BeginLeaving(ECustomerLeaveReason::Ordered);
	}
}

void ACustomerDirector::HandleOrderEnded(const FCustomerOrder& Order, EOrderEndReason Reason, int32 Payment)
{
	if (Order.OrderId < 0)
	{
		return;
	}

	// A queued pickup whose order already ended doesn't need to come
	for (int32 i = VisitQueue.Num() - 1; i >= 0; --i)
	{
		if (VisitQueue[i].OrderId == Order.OrderId)
		{
			VisitQueue.RemoveAt(i);
			OperationManagerRef->UnregisterPendingCustomer();
		}
	}

	// The order ended while nobody is at the counter (e.g. a delivery order was handed in or expired):
	// call the next customer. If someone IS at the counter, NotifyCustomerLeft does it after they leave
	if (!bHasVisit)
	{
		ScheduleNextCustomerSoon();
		return;
	}

	if (CurrentVisit.OrderId != Order.OrderId || VisitState != EVisitState::WaitingForPill)
	{
		return;
	}

	ECustomerLeaveReason Leave = ECustomerLeaveReason::Delivered;
	switch (Reason)
	{
	case EOrderEndReason::Delivered:
		Leave = ECustomerLeaveReason::Delivered;
		break;

	case EOrderEndReason::WrongPill:
		Leave = ECustomerLeaveReason::WrongPill;
		break;

	case EOrderEndReason::Expired:
		Leave = ECustomerLeaveReason::Expired;
		break;

	case EOrderEndReason::Abandoned:
		Leave = ECustomerLeaveReason::Abandoned;
		break;
	}

	// A pill was handed over: the customer reacts first, then leaves
	if (Reason == EOrderEndReason::Delivered || Reason == EOrderEndReason::WrongPill)
	{
		if (StartPillReaction(Reason == EOrderEndReason::Delivered, Leave))
		{
			return;
		}
	}
	BeginLeaving(Leave);
}

void ACustomerDirector::BeginLeaving(ECustomerLeaveReason Reason)
{
	if (!bHasVisit || VisitState == EVisitState::Leaving)
	{
		return;
	}

	VisitState = EVisitState::Leaving;
	OrderSubsystem->ClearHeldOrder();

	// Keep last: the default implementation calls NotifyCustomerLeft right away
	const FCustomerVisit VisitCopy = CurrentVisit;
	CustomerLeave(VisitCopy, Reason);
}

void ACustomerDirector::CustomerLeave_Implementation(const FCustomerVisit& Visit, ECustomerLeaveReason Reason)
{
	NotifyCustomerLeft();
}

void ACustomerDirector::NotifyCustomerLeft()
{
	if (!bHasVisit || VisitState != EVisitState::Leaving)
	{
		return;
	}

	bHasVisit = false;
	VisitState = EVisitState::None;
	CurrentVisit = FCustomerVisit();
	bRefusing = false;

	OperationManagerRef->UnregisterPendingCustomer();

	NextVisitAbsHour = GetNowAbsHour() + MinGapBetweenCustomersHours;

	// The counter is empty now: the next random customer comes after the phase's Min/Max wait (in game time)
	// (the function itself checks closing time and today's customer limit)
	ScheduleNextCustomerSoon();

	// Clock is frozen after closing time, use a real-time timer for the next one
	if (OperationManagerRef->IsAfterHours())
	{
		GetWorldTimerManager().SetTimer(NextVisitHandle, this, &ACustomerDirector::TryStartNextVisit, FMath::Max(0.1f, AfterHoursNextVisitDelay), false);
	}
}

// =====================================================================
// Reaction to the pill
// =====================================================================
FName ACustomerDirector::PickReactionLineId(bool bCorrect, const FPillOutcome& Pill) const
{
	if (bCorrect)
	{
		return FName(TEXT("React_Correct"));
	}

	// A failed pill has its own reaction
	if (Pill.OutcomeType == EPillOutcomeType::FailedPill)
	{
		return FName(TEXT("React_Failed"));
	}

	// Otherwise react to the dominant side effect, e.g. React_Nosebleed
	if (Pill.DominantSideEffect != EPillSideEffect::None)
	{
		const UEnum* Enum = StaticEnum<EPillSideEffect>();
		const FString EffectName = Enum ? Enum->GetNameStringByValue(static_cast<int64>(Pill.DominantSideEffect)) : FString();
		const FName EffectLine(*(FString(TEXT("React_")) + EffectName));

		// A missing row falls back to the generic line
		if (!EffectName.IsEmpty() && ReactionDialogueTable && ReactionDialogueTable->GetRowMap().Contains(EffectLine))
		{
			return EffectLine;
		}
	}

	// Wrong pill without any side effect
	return FName(TEXT("React_Wrong"));
}

bool ACustomerDirector::StartPillReaction(bool bCorrect, ECustomerLeaveReason LeaveAfter)
{
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;
	if (!Dialogue || !ReactionDialogueTable || !OrderSubsystem || Dialogue->IsDialogueActive())
	{
		return false;
	}

	const FPillOutcome Pill = OrderSubsystem->GetLastDeliveredPill();
	const FName LineId = PickReactionLineId(bCorrect, Pill);

	// Set before starting, the dialogue may end right away
	PendingLeaveReason = LeaveAfter;
	VisitState = EVisitState::Reacting;

	Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &ACustomerDirector::HandleReactionDialogueEnded);
	if (!Dialogue->StartDialogue(ReactionDialogueTable, LineId, DialogueWidgetClass, true))
	{
		// No such line: skip the reaction, the caller makes the customer leave
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleReactionDialogueEnded);
		VisitState = EVisitState::WaitingForPill;
		return false;
	}

	OnPillReactionStarted(bCorrect, bCorrect ? EPillSideEffect::None : Pill.DominantSideEffect);
	return true;
}

void ACustomerDirector::HandleReactionDialogueEnded()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleReactionDialogueEnded);
		}
	}

	if (!bHasVisit || VisitState != EVisitState::Reacting)
	{
		return;
	}

	OnPillReactionFinished();
	BeginLeaving(PendingLeaveReason);
}

// =====================================================================
// Player refuses to trade
// =====================================================================
void ACustomerDirector::RefuseCurrentCustomer()
{
	if (!bHasVisit || VisitState != EVisitState::WaitingForPill || bRefusing)
	{
		return;
	}

	bRefusing = true;

	FCustomerOrderDef Def;
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;

	// Play the refuse line first if there is one, then settle
	if (Dialogue && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def) && Def.DialogueTable && !Def.RefuseLineId.IsNone() && !Dialogue->IsDialogueActive())
	{
		Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
		if (Dialogue->StartDialogue(Def.DialogueTable, Def.RefuseLineId, DialogueWidgetClass, true))
		{
			return;
		}
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
	}

	FinishRefuse();
}

void ACustomerDirector::HandleRefuseDialogueEnded()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
		}
	}
	FinishRefuse();
}

void ACustomerDirector::FinishRefuse()
{
	if (!bHasVisit || VisitState != EVisitState::WaitingForPill)
	{
		bRefusing = false;
		return;
	}

	// The order ends as Abandoned (counts as a failure) -> HandleOrderEnded makes the customer leave
	OrderSubsystem->AbandonOrder(CurrentVisit.OrderId);
}

// =====================================================================
// Merchant
// =====================================================================
void ACustomerDirector::QueueMerchantVisitIfDue()
{
	// Endless mode only: the tutorial map has no merchant visits
	if (!MerchantSubsystem || !OperationManagerRef || !TimeManagerRef || OperationManagerRef->bIsTutorialStage)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Merchant skipped: subsystem=%d opManager=%d timeManager=%d tutorialStage=%d"),
			MerchantSubsystem ? 1 : 0, OperationManagerRef ? 1 : 0, TimeManagerRef ? 1 : 0,
			(OperationManagerRef && OperationManagerRef->bIsTutorialStage) ? 1 : 0);
		return;
	}

	// The subsystem decides by day: first visit day, then every 3 (friendly) / 5 (not friendly) days
	const int32 Day = TimeManagerRef->GetCurrentDay();

	// Not yet: wait until enough customers came today (the day is not used up, we ask again later)
	if (!OperationManagerRef->IsAfterHours() && FillerCountToday < MerchantAfterFillerCount)
	{
		return;
	}

	if (!MerchantSubsystem->ConsumeMerchantVisitForDay(Day))
	{
		// UE_LOG(LogTemp, Warning, TEXT("[Director] Merchant not due: day=%d nextVisitDay=%d"), Day, MerchantSubsystem->GetNextVisitDay());
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("[Director] Merchant queued: day=%d arrivalHour=%.2f fillersToday=%d"), Day, MerchantSubsystem->GetArrivalHour(), FillerCountToday);

	FCustomerVisit Visit;
	Visit.Kind = ECustomerVisitKind::Merchant;
	Visit.ArriveAbsHour = Day * 24.0f + MerchantSubsystem->GetArrivalHour();
	EnqueueVisit(Visit); // Also blocks closing the shop until he has left
}

void ACustomerDirector::StartMerchantVisit()
{
	if (!bHasVisit || VisitState != EVisitState::Arriving)
	{
		return;
	}

	// Set before starting: the visit may finish synchronously when data is missing
	VisitState = EVisitState::Merchant;

	// Cannot start: he just leaves and comes again the next day
	if (!MerchantSubsystem || !MerchantSubsystem->BeginMerchantVisit(DialogueWidgetClass))
	{
		BeginLeaving(ECustomerLeaveReason::MerchantDone);
	}
}

void ACustomerDirector::HandleMerchantVisitFinished()
{
	if (!bHasVisit || CurrentVisit.Kind != ECustomerVisitKind::Merchant || VisitState != EVisitState::Merchant)
	{
		return;
	}

	BeginLeaving(ECustomerLeaveReason::MerchantDone);
}

// =====================================================================
// Tutorial wrap-up
// =====================================================================
bool ACustomerDirector::IsTutorialRunning() const
{
	const UGameInstance* GI = GetGameInstance();
	const UTutorialManagerSubsystem* Tutorial = GI ? GI->GetSubsystem<UTutorialManagerSubsystem>() : nullptr;
	return Tutorial && Tutorial->IsTutorialActive();
}

void ACustomerDirector::DebugPrintState()
{
	const float Now = GetNowAbsHour();
	UE_LOG(LogTemp, Warning, TEXT("[Director] STATE: gameOver=%d tutorialRunning=%d hasVisit=%d visitState=%d queue=%d"),
		bGameOver ? 1 : 0, IsTutorialRunning() ? 1 : 0, bHasVisit ? 1 : 0, static_cast<int32>(VisitState), VisitQueue.Num());
	UE_LOG(LogTemp, Warning, TEXT("[Director] STATE: now=%.2f nextVisit=%.2f fillerDue=%d fillerWaiting=%d nextFillerAt=%.2f fillersToday=%d/%d fillersThisPhase=%d"),
		Now, NextVisitAbsHour, bFillerDue ? 1 : 0, bFillerWaiting ? 1 : 0, NextFillerAbsHour, FillerCountToday, MaxFillersPerDay, FillerCountThisPhase);
	if (VisitQueue.Num() > 0)
	{
		// A queued visit that is not due yet blocks random customers until it arrives
		UE_LOG(LogTemp, Warning, TEXT("[Director] STATE: queue head kind=%d def='%s' arriveAt=%.2f"),
			static_cast<int32>(VisitQueue[0].Kind), *VisitQueue[0].DefId.ToString(), VisitQueue[0].ArriveAbsHour);
	}
	if (OperationManagerRef)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] STATE: phaseCap=%d"), OperationManagerRef->GetCurrentPhaseConfig().MaxRandomCustomersInPhase);
		UE_LOG(LogTemp, Warning, TEXT("[Director] STATE: shopOpen=%d afterHours=%d canReceiveOrders=%d"),
			OperationManagerRef->IsShopOpen() ? 1 : 0, OperationManagerRef->IsAfterHours() ? 1 : 0, OperationManagerRef->CanReceiveCustomerOrders() ? 1 : 0);
	}
}

bool ACustomerDirector::IsTutorialStage() const
{
	return IsTutorialRunning();
}