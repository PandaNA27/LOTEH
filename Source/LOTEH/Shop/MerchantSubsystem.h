#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MerchantSubsystem.generated.h"

class UUserWidget;
class UItemData;
class ATimeManager;
class APlayerCharacter;
class UPlayerInteractionComponent;
class UPlayerInventoryComponent;

// Everything the merchant needs from the level. Filled on the CustomerDirector, handed over in InitMerchant
USTRUCT(BlueprintType)
struct FMerchantConfig
{
	GENERATED_BODY()

	// Dialogue CSV used by all merchant lines
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Dialogue")
	TObjectPtr<UDataTable> DialogueTable = nullptr;

	// Very first meeting. Its choices set friendliness (effects MerchantFriendly / MerchantUnfriendly)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Dialogue")
	FName FirstVisitLineId;

	// Every later visit ("what do you need?"), empty = reuse the first line
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Dialogue")
	FName RevisitLineId;

	// Played after the shop UI is closed ("done shopping?"). Choice effects: MerchantDone / MerchantShopAgain
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Dialogue")
	FName WrapUpLineId;

	// How many different ingredients he brings each visit, picked at random from the ingredient ItemData
	// (the list on the player's CraftingComponent -> IngredientAssets, nothing to fill in here)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Shop", meta = (ClampMin = "1"))
	int32 StockItemCount = 9;

	// Pieces of each ingredient in stock per visit, -1 = unlimited
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Shop")
	int32 StockPiecesPerItem = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Shop")
	TSubclassOf<UUserWidget> ShopWidgetClass;

	// Real seconds between closing the shop UI and the wrap-up line (avoids input / UI overlap bugs)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Shop", meta = (ClampMin = "0.0"))
	float PostShopDelaySeconds = 0.8f;

	// ---------- Schedule ----------
	// First day the merchant comes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Schedule", meta = (ClampMin = "0"))
	int32 FirstVisitDay = 1;

	// Days between two visits when the player was friendly
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Schedule", meta = (ClampMin = "1"))
	int32 FriendlyIntervalDays = 3;

	// Days between two visits when the player was not friendly
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Schedule", meta = (ClampMin = "1"))
	int32 UnfriendlyIntervalDays = 5;

	// Game hour the merchant arrives on a visit day (6 = shop opening, so he is the first visitor)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Schedule", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float ArrivalHour = 6.0f;
};

UENUM(BlueprintType)
enum class EMerchantBuyResult : uint8
{
	Success               UMETA(DisplayName = "Success"),
	ShopNotOpen           UMETA(DisplayName = "ShopNotOpen"),
	InvalidItem           UMETA(DisplayName = "InvalidItem"),
	OutOfStock            UMETA(DisplayName = "OutOfStock"),
	NotEnoughSpiritStones UMETA(DisplayName = "NotEnoughSpiritStones"),
	InventoryFull         UMETA(DisplayName = "InventoryFull")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMerchantShopOpened);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMerchantShopClosed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMerchantVisitFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMerchantPurchase, FName, ItemID, int32, Quantity, EMerchantBuyResult, Result);

// Merchant (panda): visit schedule, friendliness, visit flow and the buying logic
//
// Visit flow: arrives -> greeting dialogue -> shop UI (until Back / Esc) -> short delay
//             -> "done shopping?" dialogue -> leaves (or back to the shop UI if the player says not yet)
UCLASS()
class LOTEH_API UMerchantSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// ---------- Setup ----------
	// Called by the CustomerDirector on BeginPlay. The schedule is only initialised once
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void InitMerchant(const FMerchantConfig& InConfig);

	// New game: forget friendliness and schedule (call it where ResetProgress is called)
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void ResetMerchantState();

	// ---------- Friendliness & schedule ----------
	UFUNCTION(BlueprintPure, Category = "Merchant")
	bool IsMerchantFriendly() const { return bIsFriendly; }

	// Dialogue effects call this too, the latest answer wins
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void SetMerchantFriendly(bool bFriendly) { bIsFriendly = bFriendly; }

	// Days between visits right now (3 if friendly, 5 if not, by default)
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetVisitIntervalDays() const;

	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetNextVisitDay() const { return NextVisitDay; }

	UFUNCTION(BlueprintPure, Category = "Merchant")
	float GetArrivalHour() const { return Config.ArrivalHour; }

	// Director asks once per queue refresh. True = queue a merchant visit for this day (returned once per day)
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	bool ConsumeMerchantVisitForDay(int32 Day);

	// ---------- Visit flow (called by the CustomerDirector) ----------
	// The merchant stands at the counter: start the greeting dialogue. False = cannot start
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	bool BeginMerchantVisit(TSubclassOf<UUserWidget> DialogueWidgetClass);

	// Cancel a running visit without touching the schedule (level change / forced close)
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void AbortMerchantVisit();

	UFUNCTION(BlueprintPure, Category = "Merchant")
	bool IsMerchantVisitActive() const { return Phase != EVisitPhase::None; }

	// ---------- Shop UI ----------
	// Pick this visit's random stock (done automatically when a visit starts)
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void RollStock();

	// Open the shop UI (rolls the stock if there is none). Fails if a dialogue is still active
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	bool OpenMerchantShop(TSubclassOf<UUserWidget> WidgetClass);

	// Back button / Esc call this
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void CloseMerchantShop();

	// Quantity = number of PIECES, and it must be a multiple of GetBundleSize (4 pieces = 1 stone -> 4, 8, 12...)
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	EMerchantBuyResult TryBuy(FName ItemID, int32 Quantity);

	UFUNCTION(BlueprintPure, Category = "Merchant")
	bool IsMerchantShopOpen() const { return bOpen; }

	// ---------- Queries for the shop UI ----------
	// This visit's ingredient IDs (up to StockItemCount), use them to build the list
	UFUNCTION(BlueprintPure, Category = "Merchant")
	TArray<FName> GetStockItemIDs() const;

	// The ItemData itself: name, icon, description, effects are all read from it. Null if not on sale
	UFUNCTION(BlueprintPure, Category = "Merchant")
	UItemData* GetStockItemData(FName ItemID) const;

	// Spirit stones for ONE bundle (GetBundleSize pieces), -1 if not on sale
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetItemPrice(FName ItemID) const;

	// Smallest amount that can be bought at once = the buy step of the +/- buttons (1 for per-piece items), 0 if not on sale
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetBundleSize(FName ItemID) const;

	// Pieces left, -1 = unlimited
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetRemainingStock(FName ItemID) const;

	// Spirit stones needed for this many pieces, -1 if not on sale or not a multiple of the buy step
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetPriceForQuantity(FName ItemID, int32 Pieces) const;

	// "Can buy" number in pieces, always a multiple of the buy step:
	// min(stock left, what the spirit stones afford, what the backpack can hold)
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetMaxBuyableQuantity(FName ItemID) const;

	// "In backpack" number in pieces
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetBackpackQuantity(FName ItemID) const;

	// ---------- Events ----------
	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantShopOpened OnMerchantShopOpened;

	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantShopClosed OnMerchantShopClosed;

	// Fired after every buy attempt, UI refreshes / shows a message
	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantPurchase OnMerchantPurchase;

	// The visit is completely over (the player confirmed), the merchant can walk out
	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantVisitFinished OnMerchantVisitFinished;

private:
	enum class EVisitPhase : uint8
	{
		None,
		Greeting,   // greeting dialogue running
		Shopping,   // shop UI open
		WrapUpWait, // shop UI closed, waiting before the wrap-up line
		WrapUp      // "done shopping?" dialogue running
	};

	// ----- Dialogue handling -----
	UFUNCTION()
	void HandleDialogueEffect(FName EffectId);

	UFUNCTION()
	void HandleDialogueEnded();

	// Start Config line PendingLineId, retries while the dialogue system is busy
	void TryStartVisitDialogue();
	void BindDialogueEvents(bool bBind);

	// What happens after a visit dialogue is over
	void AdvanceAfterDialogue();

	// ----- Visit steps -----
	void OpenShopForVisit();
	void StartWrapUp();
	void FinishVisit();

	// ----- Helpers -----
	// Every ingredient the merchant may bring. Filter here later (unlocked ingredients, rarity...)
	TArray<UItemData*> BuildCandidatePool() const;
	void ClearStock();

	void PauseClock();
	void ResumeClock();
	void LockPlayerForShop(bool bLock);
	UPlayerInventoryComponent* GetPlayerInventory() const;

	// UPROPERTY so the tables / widget class inside are kept alive across level changes
	UPROPERTY()
	FMerchantConfig Config;

	// This visit's random stock
	UPROPERTY()
	TArray<TObjectPtr<UItemData>> CurrentStock;

	UPROPERTY()
	TObjectPtr<UUserWidget> Widget;

	UPROPERTY()
	TSubclassOf<UUserWidget> DialogueWidgetClassCache;

	// Pieces left of limited items only
	TMap<FName, int32> RemainingStock;

	// ----- Persistent state (survives level changes) -----
	bool bIsFriendly = true;
	bool bScheduleInitialised = false;
	int32 NextVisitDay = 1;
	int32 ScheduledDay = -1; // Day already handed to the director
	int32 VisitCount = 0;

	// ----- Current visit -----
	EVisitPhase Phase = EVisitPhase::None;
	FName PendingLineId = NAME_None;
	int32 DialogueRetryCount = 0;
	bool bShopAgainRequested = false;
	bool bVisitDialogueRunning = false;
	FTimerHandle DialogueRetryHandle;
	FTimerHandle WrapUpDelayHandle;

	TWeakObjectPtr<ATimeManager> PausedTimeManager;

	// Player lock while shopping
	TWeakObjectPtr<APlayerCharacter> LockedPlayer;
	TWeakObjectPtr<UPlayerInteractionComponent> LockedInteraction;
	uint8 PrevPlayerMode = 0;
	bool bPrevInteractionPaused = false;
	bool bPlayerLocked = false;

	bool bOpen = false;
	bool bPrevShowMouseCursor = false;

	static constexpr int32 MaxDialogueRetries = 20;
	static constexpr float DialogueRetrySeconds = 0.5f;
};