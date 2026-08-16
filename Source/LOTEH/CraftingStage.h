// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingStage.generated.h"

UENUM(BlueprintType)
enum class ECraftingStage : uint8
{
	Invalid UMETA(Hidden),
	None,
	Grinding,
	Mixing,
	Molding,
	Furnace,
	Completed
};
