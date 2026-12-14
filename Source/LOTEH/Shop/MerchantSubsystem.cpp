#include "MerchantSubsystem.h"
#include "ProgressionSubsystem.h"
#include "DialogueSubsystem.h"
#include "LotehDialogueTypes.h"
#include "OperationManager.h"
#include "TimeManager.h"
#include "PlayerInventoryComponent.h"
#include "ShopIngredientRegistrySubsystem.h"
#include "DrawerActor.h"
#include "StorageComponent.h"
#include "CraftingComponent.h"
#include "ItemData.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	// Effect IDs used in the merchant dialogue CSV
	const FName Effect_Friendly(TEXT("MerchantFriendly"));     // player was friendly
	const FName Effect_Unfriendly(TEXT("MerchantUnfriendly")); // player was not friendly
	const FName Effect_Done(TEXT("MerchantDone"));             // "yes, I'm done shopping"
	const FName Effect_ShopAgain(TEXT("MerchantShopAgain"));   // "wait, let me look again"

	// The drawer that holds this ingredient (bought goods go straight into it). Null if there is none
	UStorageComponent* FindDrawerStorage(UGameInstance* GI, FName ItemID)
	{
		UShopIngredientRegistrySubsystem* Registry = GI ? GI->GetSubsystem<UShopIngredientRegistrySubsystem>() : nullptr;
		ADrawerActor* Drawer = Registry ? Registry->GetDrawerForIngredient(ItemID) : nullptr;
		return Drawer ? Drawer->GetStorageComponent() : nullptr;
	}

	// How many more pieces the drawer can take (one stack of the drawer's slot)
	int32 GetDrawerSpace(UGameInstance* GI, FName ItemID)
	{
		const UStorageComponent* Storage = FindDrawerStorage(GI, ItemID);
		if (!Storage)
		{
			return 0;
		}
		return FMath::Max(0, FStorageSlot().MaxStack - Storage->GetItemQuantity(ItemID));
	}
}

// =====================================================================
// Setup
// =====================================================================
void UMerchantSubsystem::InitMerchant(const FMerchantConfig& InConfig)
{
	Config = InConfig;

	// Only the first init sets the schedule, so a level reload does not reset it.
	// Until the first visit happened we take First Visit Day again, so the real map's value
	// wins over the tutorial map's director that initialised the subsystem first
	if (!bScheduleInitialised || (VisitCount == 0 && ScheduledDay < 0))
	{
		bScheduleInitialised = true;
		NextVisitDay = Config.FirstVisitDay;
	}
}

void UMerchantSubsystem::ResetMerchantState()
{
	AbortMerchantVisit();

	bIsFriendly = true;
	bScheduleInitialised = false;
	NextVisitDay = Config.FirstVisitDay;
	ScheduledDay = -1;
	VisitCount = 0;
}

// =====================================================================
// Friendliness & schedule
// =====================================================================
int32 UMerchantSubsystem::GetVisitIntervalDays() const
{
	return FMath::Max(1, bIsFriendly ? Config.FriendlyIntervalDays : Config.UnfriendlyIntervalDays);
}

bool UMerchantSubsystem::ConsumeMerchantVisitForDay(int32 Day)
{
	// Not due yet, already handed out today, or a visit is running
	if (Phase != EVisitPhase::None || Day < NextVisitDay || Day == ScheduledDay)
	{
		return false;
	}

	ScheduledDay = Day;
	return true;
}

// =====================================================================
// Visit flow
// =====================================================================
bool UMerchantSubsystem::BeginMerchantVisit(TSubclassOf<UUserWidget> DialogueWidgetClass)
{
	if (Phase != EVisitPhase::None)
	{
		return false;
	}

	DialogueWidgetClassCache = DialogueWidgetClass;
	bShopAgainRequested = false;

	// One random stock for the whole visit (also when the player says "let me look again")
	RollStock();

	// Keep the clock still for the whole visit (dialogue + shopping + delay)
	PauseClock();

	// First meeting uses its own line, later visits use the revisit line
	const bool bFirstVisit = (VisitCount == 0);
	PendingLineId = (bFirstVisit || Config.RevisitLineId.IsNone()) ? Config.FirstVisitLineId : Config.RevisitLineId;

	Phase = EVisitPhase::Greeting;
	DialogueRetryCount = 0;
	TryStartVisitDialogue();
	return true;
}

void UMerchantSubsystem::TryStartVisitDialogue()
{
	if (Phase != EVisitPhase::Greeting && Phase != EVisitPhase::WrapUp)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;

	// Missing data: skip the dialogue instead of trapping the player
	const bool bLineValid = Config.DialogueTable && !PendingLineId.IsNone()
		&& Config.DialogueTable->FindRow<FDialogueLine>(PendingLineId, TEXT("MerchantLine")) != nullptr;
	if (!Dialogue || !bLineValid || !DialogueWidgetClassCache)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Merchant] Dialogue line '%s' unavailable, skipping it"), *PendingLineId.ToString());
		AdvanceAfterDialogue();
		return;
	}

	// Another dialogue is still running: try again shortly
	if (Dialogue->IsDialogueActive())
	{
		if (++DialogueRetryCount > MaxDialogueRetries)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Merchant] Dialogue system stayed busy, skipping '%s'"), *PendingLineId.ToString());
			AdvanceAfterDialogue();
			return;
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(DialogueRetryHandle, this, &UMerchantSubsystem::TryStartVisitDialogue, DialogueRetrySeconds, false);
		}
		return;
	}

	// Bind first so the end event is never missed. The clock is paused by us, so the dialogue must not touch it
	BindDialogueEvents(true);
	bVisitDialogueRunning = true;
	if (!Dialogue->StartDialogue(Config.DialogueTable, PendingLineId, DialogueWidgetClassCache, false))
	{
		BindDialogueEvents(false);
		bVisitDialogueRunning = false;
		AdvanceAfterDialogue();
	}
}

void UMerchantSubsystem::BindDialogueEvents(bool bBind)
{
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;
	if (!Dialogue)
	{
		return;
	}

	if (bBind)
	{
		Dialogue->OnDialogueEffect.AddUniqueDynamic(this, &UMerchantSubsystem::HandleDialogueEffect);
		Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &UMerchantSubsystem::HandleDialogueEnded);
	}
	else
	{
		Dialogue->OnDialogueEffect.RemoveDynamic(this, &UMerchantSubsystem::HandleDialogueEffect);
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &UMerchantSubsystem::HandleDialogueEnded);
	}
}

void UMerchantSubsystem::HandleDialogueEffect(FName EffectId)
{
	// Only while one of our own dialogues is playing
	if (Phase != EVisitPhase::Greeting && Phase != EVisitPhase::WrapUp)
	{
		return;
	}

	// The latest answer wins
	if (EffectId == Effect_Friendly)
	{
		bIsFriendly = true;
	}
	else if (EffectId == Effect_Unfriendly)
	{
		bIsFriendly = false;
	}
	else if (EffectId == Effect_ShopAgain)
	{
		bShopAgainRequested = true;
	}
	else if (EffectId == Effect_Done)
	{
		bShopAgainRequested = false;
	}
}

void UMerchantSubsystem::HandleDialogueEnded()
{
	BindDialogueEvents(false);

	if (!bVisitDialogueRunning)
	{
		return;
	}
	bVisitDialogueRunning = false;

	AdvanceAfterDialogue();
}

void UMerchantSubsystem::AdvanceAfterDialogue()
{
	switch (Phase)
	{
	case EVisitPhase::Greeting:
		// Friendly or not, the shop always opens after the greeting
		OpenShopForVisit();
		break;

	case EVisitPhase::WrapUp:
		if (bShopAgainRequested)
		{
			bShopAgainRequested = false;
			OpenShopForVisit();
		}
		else
		{
			FinishVisit();
		}
		break;

	default:
		break;
	}
}

void UMerchantSubsystem::OpenShopForVisit()
{
	Phase = EVisitPhase::Shopping;

	if (!OpenMerchantShop())
	{
		// Never trap the player: no shop means no business, the merchant just leaves
		UE_LOG(LogTemp, Warning, TEXT("[Merchant] Could not open the shop"));
		FinishVisit();
	}
}

void UMerchantSubsystem::StartWrapUp()
{
	if (Phase != EVisitPhase::WrapUpWait)
	{
		return;
	}

	// Friendly player: normal wrap-up. Unfriendly player: the unfriendly line (falls back to the normal one)
	FName WrapUpLine = Config.WrapUpLineId;
	if (!bIsFriendly && !Config.WrapUpLineIdUnfriendly.IsNone())
	{
		WrapUpLine = Config.WrapUpLineIdUnfriendly;
	}

	// No wrap-up line set: leave right away
	if (WrapUpLine.IsNone())
	{
		FinishVisit();
		return;
	}

	Phase = EVisitPhase::WrapUp;
	PendingLineId = WrapUpLine;
	DialogueRetryCount = 0;
	TryStartVisitDialogue();
}

void UMerchantSubsystem::FinishVisit()
{
	if (Phase == EVisitPhase::None)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DialogueRetryHandle);
		World->GetTimerManager().ClearTimer(WrapUpDelayHandle);
	}
	BindDialogueEvents(false);

	Phase = EVisitPhase::None;
	bVisitDialogueRunning = false;
	bShopAgainRequested = false;
	ClearStock();

	// Friendliness is read now, so an answer given during this visit counts for the next interval
	++VisitCount;
	if (ScheduledDay >= 0)
	{
		NextVisitDay = ScheduledDay + GetVisitIntervalDays();
	}

	ResumeClock();
	OnMerchantVisitFinished.Broadcast();
}

void UMerchantSubsystem::AbortMerchantVisit()
{
	if (Phase == EVisitPhase::None)
	{
		return;
	}

	// Set the phase first so closing the UI does not start the wrap-up
	Phase = EVisitPhase::None;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DialogueRetryHandle);
		World->GetTimerManager().ClearTimer(WrapUpDelayHandle);
	}

	BindDialogueEvents(false);
	if (bVisitDialogueRunning)
	{
		bVisitDialogueRunning = false;
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
			{
				Dialogue->EndDialogue();
			}
		}
	}

	CloseMerchantShop();
	bShopAgainRequested = false;
	ClearStock();

	// The schedule is untouched: he simply comes again the next time the shop opens
	ScheduledDay = -1;
	ResumeClock();
}

// =====================================================================
// Helpers
// =====================================================================
void UMerchantSubsystem::PauseClock()
{
	UWorld* World = GetWorld();
	ATimeManager* TM = World ? Cast<ATimeManager>(UGameplayStatics::GetActorOfClass(World, ATimeManager::StaticClass())) : nullptr;

	// Only pause if it is running, so only then it gets resumed
	if (TM && TM->IsClockRunning())
	{
		TM->SetClockRunning(false);
		PausedTimeManager = TM;
	}
}

void UMerchantSubsystem::ResumeClock()
{
	if (ATimeManager* TM = PausedTimeManager.Get())
	{
		// Do not restart a clock that is frozen at closing time
		const AOperationManager* OM = AOperationManager::Get(this);
		if (!OM || (OM->IsShopOpen() && !OM->IsAfterHours()))
		{
			TM->SetClockRunning(true);
		}
	}
	PausedTimeManager.Reset();
}

UPlayerInventoryComponent* UMerchantSubsystem::GetPlayerInventory() const
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	return Pawn ? Pawn->FindComponentByClass<UPlayerInventoryComponent>() : nullptr;
}

// =====================================================================
// Shop UI
// =====================================================================
bool UMerchantSubsystem::OpenMerchantShop()
{
	if (bOpen)
	{
		return false;
	}

	// The dialogue restores the input mode when it ends, so the shop must open after it
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		if (Dialogue->IsDialogueActive())
		{
			UE_LOG(LogTemp, Warning, TEXT("[Merchant] Dialogue still active, open the shop after OnDialogueEnded"));
			return false;
		}
	}

	// The widget builds its list in Construct, so the stock must exist before the event fires
	if (CurrentStock.Num() == 0)
	{
		RollStock();
	}

	bOpen = true;

	// Blueprint: create / show the widget, RegisterMenuOpened, input mode
	OnMerchantShopOpened.Broadcast();
	return true;
}

void UMerchantSubsystem::CloseMerchantShop()
{
	if (!bOpen)
	{
		return;
	}
	bOpen = false;

	// Blueprint: remove the widget, RegisterMenuClosed
	OnMerchantShopClosed.Broadcast();

	// Outside a visit nobody comes back for the stock; during a visit it stays for "shop again"
	if (Phase == EVisitPhase::None)
	{
		ClearStock();
	}

	// During a visit the merchant speaks again after a short delay
	if (Phase == EVisitPhase::Shopping)
	{
		Phase = EVisitPhase::WrapUpWait;

		UWorld* World = GetWorld();
		if (World && Config.PostShopDelaySeconds > 0.0f)
		{
			World->GetTimerManager().SetTimer(WrapUpDelayHandle, this, &UMerchantSubsystem::StartWrapUp, Config.PostShopDelaySeconds, false);
		}
		else
		{
			StartWrapUp();
		}
	}
}

// =====================================================================
// Queries
// =====================================================================
TArray<UItemData*> UMerchantSubsystem::BuildCandidatePool() const
{
	TArray<UItemData*> Pool;

	// The ingredient ItemData list already lives on the player's CraftingComponent
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const UCraftingComponent* Crafting = Pawn ? Pawn->FindComponentByClass<UCraftingComponent>() : nullptr;
	if (!Crafting)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Merchant] No CraftingComponent on the player, the ingredient pool is empty"));
		return Pool;
	}

	for (UItemData* Data : Crafting->IngredientAssets)
	{
		if (!Data || Data->ItemID.IsNone())
		{
			continue;
		}

		// Only ingredients that have a drawer can be bought, the goods go into it
		if (!FindDrawerStorage(GetGameInstance(), Data->ItemID))
		{
			continue;
		}

		const bool bDuplicate = Pool.ContainsByPredicate([Data](const UItemData* Other) { return Other->ItemID == Data->ItemID; });
		if (!bDuplicate)
		{
			Pool.Add(Data);
		}
	}
	return Pool;
}

void UMerchantSubsystem::ClearStock()
{
	CurrentStock.Reset();
	RemainingStock.Reset();
}

void UMerchantSubsystem::RollStock()
{
	ClearStock();

	TArray<UItemData*> Pool = BuildCandidatePool();

	// Shuffle, then take the first N: N different ingredients
	for (int32 i = Pool.Num() - 1; i > 0; --i)
	{
		Pool.Swap(i, FMath::RandRange(0, i));
	}

	const int32 Count = FMath::Min(FMath::Max(1, Config.StockItemCount), Pool.Num());
	for (int32 i = 0; i < Count; ++i)
	{
		CurrentStock.Add(Pool[i]);
		if (Config.StockPiecesPerItem >= 0)
		{
			RemainingStock.Add(Pool[i]->ItemID, Config.StockPiecesPerItem);
		}
	}
}

TArray<FName> UMerchantSubsystem::GetStockItemIDs() const
{
	TArray<FName> IDs;
	for (const UItemData* Data : CurrentStock)
	{
		if (Data)
		{
			IDs.Add(Data->ItemID);
		}
	}
	return IDs;
}

UItemData* UMerchantSubsystem::GetStockItemData(FName ItemID) const
{
	for (UItemData* Data : CurrentStock)
	{
		if (Data && Data->ItemID == ItemID)
		{
			return Data;
		}
	}
	return nullptr;
}

int32 UMerchantSubsystem::GetItemPrice(FName ItemID) const
{
	const UItemData* Data = GetStockItemData(ItemID);
	return Data ? FMath::Max(0, Data->Price) : -1;
}

int32 UMerchantSubsystem::GetBundleSize(FName ItemID) const
{
	const UItemData* Data = GetStockItemData(ItemID);
	return Data ? FMath::Max(1, Data->PriceBundleSize) : 0;
}

int32 UMerchantSubsystem::GetRemainingStock(FName ItemID) const
{
	const int32* Remaining = RemainingStock.Find(ItemID);
	return Remaining ? *Remaining : -1;
}

int32 UMerchantSubsystem::GetPriceForQuantity(FName ItemID, int32 Pieces) const
{
	const int32 Step = GetBundleSize(ItemID);
	if (Step <= 0 || Pieces <= 0 || Pieces % Step != 0)
	{
		return -1;
	}
	return (Pieces / Step) * GetItemPrice(ItemID);
}

int32 UMerchantSubsystem::GetMaxBuyableQuantity(FName ItemID) const
{
	const int32 Step = GetBundleSize(ItemID);
	if (Step <= 0)
	{
		return 0;
	}

	// Work in bundles so the result is always a multiple of the buy step
	// The drawer's free space is always a finite limit, so it is the starting value
	int32 Bundles = GetDrawerSpace(GetGameInstance(), ItemID) / Step;

	// Pieces left (only limited items are tracked)
	if (const int32* Remaining = RemainingStock.Find(ItemID))
	{
		Bundles = FMath::Min(Bundles, *Remaining / Step);
	}

	// What the spirit stones can afford (free items have no money limit)
	const int32 BundlePrice = GetItemPrice(ItemID);
	if (BundlePrice > 0)
	{
		UGameInstance* GI = GetGameInstance();
		const UProgressionSubsystem* Progression = GI ? GI->GetSubsystem<UProgressionSubsystem>() : nullptr;
		const int32 Stones = Progression ? Progression->GetSpiritStones() : 0;
		Bundles = FMath::Min(Bundles, Stones / BundlePrice);
	}

	return FMath::Max(0, Bundles) * Step;
}

// "In bag" number of the shop UI = what is in this ingredient's drawer
int32 UMerchantSubsystem::GetBackpackQuantity(FName ItemID) const
{
	const UStorageComponent* Storage = FindDrawerStorage(GetGameInstance(), ItemID);
	return Storage ? Storage->GetItemQuantity(ItemID) : 0;
}

// =====================================================================
// Buying
// =====================================================================
EMerchantBuyResult UMerchantSubsystem::TryBuy(FName ItemID, int32 Quantity)
{
	EMerchantBuyResult Result = EMerchantBuyResult::Success;

	do
	{
		if (!bOpen)
		{
			Result = EMerchantBuyResult::ShopNotOpen;
			break;
		}

		// Must be a whole number of bundles (4 pieces = 1 stone cannot buy 5)
		const int32 TotalPrice = GetPriceForQuantity(ItemID, Quantity);
		if (!GetStockItemData(ItemID) || TotalPrice < 0)
		{
			Result = EMerchantBuyResult::InvalidItem;
			break;
		}

		// Stock check (pieces)
		const int32* Remaining = RemainingStock.Find(ItemID);
		if (Remaining && *Remaining < Quantity)
		{
			Result = EMerchantBuyResult::OutOfStock;
			break;
		}

		UGameInstance* GI = GetGameInstance();
		UProgressionSubsystem* Progression = GI ? GI->GetSubsystem<UProgressionSubsystem>() : nullptr;
		if (!Progression)
		{
			Result = EMerchantBuyResult::InvalidItem;
			break;
		}

		// Money check
		if (Progression->GetSpiritStones() < TotalPrice)
		{
			Result = EMerchantBuyResult::NotEnoughSpiritStones;
			break;
		}

		// Drawer check, done BEFORE paying so we never take money for nothing
		// (InventoryFull now means: the drawer is full or this ingredient has no drawer)
		UStorageComponent* Storage = FindDrawerStorage(GI, ItemID);
		if (!Storage || GetDrawerSpace(GI, ItemID) < Quantity)
		{
			Result = EMerchantBuyResult::InventoryFull;
			break;
		}

		if (!Storage->AddItem(ItemID, Quantity))
		{
			Result = EMerchantBuyResult::InventoryFull;
			break;
		}
		Progression->TrySpendSpiritStones(TotalPrice);

		if (Remaining)
		{
			RemainingStock[ItemID] = *Remaining - Quantity;
		}
	} while (false);

	OnMerchantPurchase.Broadcast(ItemID, Quantity, Result);
	return Result;
}