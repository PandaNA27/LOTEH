// Fill out your copyright notice in the Description page of Project Settings.


#include "MixingStage.h"

void UMixingStage::AddPowder()
{
    bPowderAdded = true;
}

void UMixingStage::AddStickyAgent()
{
    bStickyAdded = true;
}

void UMixingStage::Knead(float Amount)
{
    if (!bPowderAdded)
        return;

    if (!bStickyAdded)
        return;

    MixingProgress += Amount;

    if (MixingProgress >= RequiredProgress)
    {
        FinishState();
    }
}