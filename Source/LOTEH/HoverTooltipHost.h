#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HoverTooltipHost.generated.h"

class UTooltipTuningData;

UCLASS()
class LOTEH_API UHoverTooltipHost : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	TSubclassOf<UUserWidget> TooltipWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	UTooltipTuningData* TooltipTuning = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	bool bTooltipEnabled = false;

protected:
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeDestruct() override;

	// Override in Blueprint to populate the tooltip with data (item name, description, etc.)
	UFUNCTION(BlueprintImplementableEvent, Category = "Tooltip")
	void OnTooltipCreated(UUserWidget* CreatedTooltip);

	UFUNCTION(BlueprintCallable, Category = "Tooltip")
	UUserWidget* GetActiveTooltip() const { return ActiveTooltip; }

private:
	void ShowTooltip();
	void HideTooltip();

	FTimerHandle HoverTimerHandle;

	UPROPERTY()
	UUserWidget* ActiveTooltip = nullptr;
};
