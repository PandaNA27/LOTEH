#include "MerchantSubsystem.h"
#include "ProgressionSubsystem.h"
#include "DialogueSubsystem.h"
#include "PlayerInventoryComponent.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

bool UMerchantSubsystem::OpenMerchantShop(UDataTable* InStockTable, TSubclassOf<UUserWidget> WidgetClass)
{
	if (bOpen || !InStockTable || !WidgetClass)
	{
		return false;
	}

	// A dialogue would reset the input mode when it ends, so open the shop after it
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		if (Dialogue->IsDialogueActive())
		{
			UE_LOG(LogTemp, Warning, TEXT("[Merchant] Dialogue still active, open the shop after OnDialogueEnded"));
			return false;
		}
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

	StockTable = InStockTable;

	// Only items with a limit need tracking
	RemainingStock.Reset();
	StockTable->ForeachRow<FMerchantStockRow>(TEXT("OpenMerchantShop"), [this](const FName& Key, const FMerchantStockRow& Row)
		{
			if (Row.StockLimit >= 0)
			{
				RemainingStock.Add(Key, Row.StockLimit);
			}
		});

	bOpen = true;
	Widget->AddToViewport(90);

	bPrevShowMouseCursor = PC->bShowMouseCursor;

	// During shopping: show mouse, input goes to UI
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Widget->TakeWidget());
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;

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

	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	StockTable = nullptr;
	RemainingStock.Reset();

	// Restore the input mode the same way the dialogue does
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

	OnMerchantShopClosed.Broadcast();
}

int32 UMerchantSubsystem::GetItemPrice(FName ItemID) const
{
	const FMerchantStockRow* Row = StockTable ? StockTable->FindRow<FMerchantStockRow>(ItemID, TEXT("GetItemPrice")) : nullptr;
	return Row ? Row->Price : -1;
}

int32 UMerchantSubsystem::GetRemainingStock(FName ItemID) const
{
	const int32* Remaining = RemainingStock.Find(ItemID);
	return Remaining ? *Remaining : -1;
}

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

		const FMerchantStockRow* Row = StockTable ? StockTable->FindRow<FMerchantStockRow>(ItemID, TEXT("TryBuy")) : nullptr;
		if (!Row || Quantity <= 0)
		{
			Result = EMerchantBuyResult::InvalidItem;
			break;
		}

		// Stock check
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
		const int32 TotalPrice = Row->Price * Quantity;
		if (Progression->GetSpiritStones() < TotalPrice)
		{
			Result = EMerchantBuyResult::NotEnoughSpiritStones;
			break;
		}

		// Inventory check, done BEFORE paying so we never take money for nothing
		UWorld* World = GetWorld();
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UPlayerInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UPlayerInventoryComponent>() : nullptr;
		if (!Inventory || !Inventory->CanAddItem(ItemID, Quantity))
		{
			Result = EMerchantBuyResult::InventoryFull;
			break;
		}

		Inventory->AddItem(ItemID, Quantity);
		Progression->TrySpendSpiritStones(TotalPrice);

		if (Remaining)
		{
			RemainingStock[ItemID] = *Remaining - Quantity;
		}
	} while (false);

	OnMerchantPurchase.Broadcast(ItemID, Quantity, Result);
	return Result;
}