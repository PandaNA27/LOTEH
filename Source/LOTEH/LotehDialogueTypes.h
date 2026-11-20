#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LotehDialogueTypes.generated.h"

UENUM(BlueprintType)
enum class EDialogueSpeaker : uint8
{
	Player UMETA(DisplayName = "Player"),
	DaBai UMETA(DisplayName = "DaBai"),
	NPC UMETA(DisplayName = "NPC"),
	Merchant UMETA(DisplayName = "Merchant")
};

// One row = one line, Row Name is the line ID
USTRUCT(BlueprintType)
struct FDialogueLine : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	EDialogueSpeaker Speaker = EDialogueSpeaker::DaBai;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FText Text;

	// Go to next line when no choices, empty = end
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NextLineId;

	// Effect fired when this line shows (optional)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName LineEffect;

	// Seconds to wait before this line shows, 0 = no wait. The dialogue box is hidden meanwhile
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (ClampMin = "0.0"))
	float DelayBefore = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Choice")
	FText ChoiceAText;

	// Line after picking A, empty = end
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Choice")
	FName ChoiceANext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Choice")
	FName ChoiceAEffect;

	// Choice B, empty text = only one choice
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Choice")
	FText ChoiceBText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Choice")
	FName ChoiceBNext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue|Choice")
	FName ChoiceBEffect;

	bool HasChoices() const { return !ChoiceAText.IsEmpty(); }
};