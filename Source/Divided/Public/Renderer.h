// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SelectionState.h"
#include "DividedMathUtility.h"
#include "GameFramework/Character.h"
#include "MyTextRenderActor.h"
#include "Renderer.generated.h"


/**
 *
 */
UCLASS(Blueprintable, EditInlineNew)
class URenderer : public UObject
{
	GENERATED_BODY()

public:
	URenderer();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	float ScaleDivisor = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	float MaxScalorDistance = 1000;



	UFUNCTION(BlueprintCallable)
	void RenderLine(const FVector& P1, const FVector& P2, ELineType type, ACharacter* Character);

	void RenderAllLines(const TArray<Line>& Lines, ACharacter* Character);

	void DrawText(const FString& String, const FVector& Pos, FColor Color, ACharacter* Character);

	void DrawTextState(const SelectionState& SelectionState, ACharacter* Character);

	void RenderSelectionState(const SelectionState& SelectionState, ACharacter* Character);

	void RenderInspectedPoint(const FVector& P, ACharacter* Character);

	void RenderSnappingPoint(const FVector& P, ACharacter* Character);

private:
	float GetDrawScale(const FVector& Point, ACharacter* Character);

	TMap<uint64, AMyTextRenderActor*> TextRenderMap;

};
