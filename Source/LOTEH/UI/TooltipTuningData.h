#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TooltipTuningData.generated.h"

UCLASS(BlueprintType)
class LOTEH_API UTooltipTuningData : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (ClampMin = "0.0"))
	float HoverDelay = 0.5f;

	// Offset from cursor when the tooltip appears
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	FVector2D CursorOffset = FVector2D(15.f, 15.f);
};
