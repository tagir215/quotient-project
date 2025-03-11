// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TextRenderActor.h"
#include "DividedMathUtility.h"
#include "Components/TextRenderComponent.h"
#include "MyTextRenderActor.generated.h"

/**
 * 
 */
UCLASS()
class DIVIDED_API AMyTextRenderActor : public ATextRenderActor
{
	GENERATED_BODY()
	
public:
	AMyTextRenderActor();

	void SetLineText(const Line& Line);
};
