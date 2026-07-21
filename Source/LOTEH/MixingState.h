// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "MixingStage.generated.h"

class UMixingState : public UCraftingState
{

private:
    bool isPowderAdded = false;
    bool isStickyAdded = false;
    float MixingProgress = 0;

    UPROPERTY(EditDefaultsOnly, Category = "Mixing")
    float RequiredProgress = 100.f;

public:
    void AddPowder();
    void AddStickyAgent();
    void Knead(float Amount);
};
