#include "HoverTooltipHost.h"
#include "TooltipTuningData.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "TimerManager.h"

void UHoverTooltipHost::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	if (!bTooltipEnabled || !TooltipWidgetClass)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().ClearTimer(HoverTimerHandle);

	HideTooltip();

	const float Delay = TooltipTuning ? TooltipTuning->HoverDelay : 0.5f;

	if (Delay <= 0.f)
	{
		ShowTooltip();
	}
	else
	{
		World->GetTimerManager().SetTimer(
			HoverTimerHandle,
			this,
			&UHoverTooltipHost::ShowTooltip,
			Delay,
			false
		);
	}
}

void UHoverTooltipHost::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(HoverTimerHandle);
	}

	HideTooltip();
}

void UHoverTooltipHost::NativeDestruct()
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(HoverTimerHandle);
	}

	HideTooltip();

	Super::NativeDestruct();
}

void UHoverTooltipHost::ShowTooltip()
{
    APlayerController* PC = GetOwningPlayer();
    if (!PC || !TooltipWidgetClass)
    {
        return;
    }

    ActiveTooltip = CreateWidget<UUserWidget>(PC, TooltipWidgetClass);
    if (!ActiveTooltip)
    {
        return;
    }

    OnTooltipCreated(ActiveTooltip);

    ActiveTooltip->SetVisibility(ESlateVisibility::HitTestInvisible);
    ActiveTooltip->AddToViewport(100);

    ActiveTooltip->ForceLayoutPrepass();

    float MouseX = 0.f;
    float MouseY = 0.f;
    PC->GetMousePosition(MouseX, MouseY);

    const float Scale = UWidgetLayoutLibrary::GetViewportScale(this);
    if (Scale > 0.f)
    {
        MouseX /= Scale;
        MouseY /= Scale;
    }

    const FVector2D Offset = TooltipTuning ? TooltipTuning->CursorOffset : FVector2D(15.f, 15.f);
    FVector2D TooltipPos = FVector2D(MouseX, MouseY) + Offset;

    FVector2D ViewportSize;
    if (GEngine && GEngine->GameViewport)
    {
        GEngine->GameViewport->GetViewportSize(ViewportSize);
        if (Scale > 0.f)
        {
            ViewportSize /= Scale;
        }
    }

    const FVector2D TooltipSize = ActiveTooltip->GetDesiredSize();

    if (TooltipPos.X + TooltipSize.X > ViewportSize.X)
    {
        TooltipPos.X = MouseX - Offset.X - TooltipSize.X;
    }

    if (TooltipPos.Y + TooltipSize.Y > ViewportSize.Y)
    {
        TooltipPos.Y = MouseY - Offset.Y - TooltipSize.Y;
    }

    TooltipPos.X = FMath::Max(TooltipPos.X, 0.f);
    TooltipPos.Y = FMath::Max(TooltipPos.Y, 0.f);

    ActiveTooltip->SetPositionInViewport(TooltipPos, false);
}

void UHoverTooltipHost::HideTooltip()
{
	if (ActiveTooltip)
	{
		ActiveTooltip->RemoveFromParent();
		ActiveTooltip = nullptr;
	}
}
