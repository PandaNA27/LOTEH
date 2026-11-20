#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MerchantSubsystem.generated.h"

class UUserWidget;
class UTexture2D;

// One row of the merchant stock table. Row Name = ingredient ID (must match the inventory ItemID)
USTRUCT(BlueprintType)
struct FMerchantStockRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant")
	TSoftObjectPtr<UTexture2D> Icon;

	// Price per piece in spirit stones
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant", meta = (ClampMin = "0"))
	int32 Price = 10;

	// Stock this visit, -1 = unlimited
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Merchant")
	int32 StockLimit = -1;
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
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnMerchantPurchase, FName, ItemID, int32, Quantity, EMerchantBuyResult, Result);

// Merchant buying: the shop UI stays open until the player presses Back / Esc
UCLASS()
class LOTEH_API UMerchantSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Open the shop UI. Fails if a dialogue is still active
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	bool OpenMerchantShop(UDataTable* InStockTable, TSubclassOf<UUserWidget> WidgetClass);

	// Back button / Esc call this
	UFUNCTION(BlueprintCallable, Category = "Merchant")
	void CloseMerchantShop();

	UFUNCTION(BlueprintCallable, Category = "Merchant")
	EMerchantBuyResult TryBuy(FName ItemID, int32 Quantity);

	UFUNCTION(BlueprintPure, Category = "Merchant")
	bool IsMerchantShopOpen() const { return bOpen; }

	// Price per piece, -1 if the item is not sold
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetItemPrice(FName ItemID) const;

	// Remaining stock, -1 = unlimited
	UFUNCTION(BlueprintPure, Category = "Merchant")
	int32 GetRemainingStock(FName ItemID) const;

	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantShopOpened OnMerchantShopOpened;

	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantShopClosed OnMerchantShopClosed;

	// Fired after every buy attempt, UI refreshes / shows a message
	UPROPERTY(BlueprintAssignable, Category = "Merchant|Events")
	FOnMerchantPurchase OnMerchantPurchase;

private:
	UPROPERTY()
	TObjectPtr<UDataTable> StockTable;

	UPROPERTY()
	TObjectPtr<UUserWidget> Widget;

	// Remaining stock of limited items only
	TMap<FName, int32> RemainingStock;

	bool bOpen = false;
	bool bPrevShowMouseCursor = false;
};