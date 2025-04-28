// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SelectionState.h"
#include "DividedMathUtility.h"
#include "GameFramework/Character.h"
#include "MyTextRenderActor.h"
#include "ProceduralMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Renderer.generated.h"

UCLASS()
class ALine : public AActor {
	GENERATED_BODY()

public:
	UStaticMeshComponent* Mesh;
	UMaterialInstanceDynamic* Material;
	AMyTextRenderActor* Text;
};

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	UStaticMesh* LineMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	UMaterialInterface* LineMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	UMaterialInterface* ActivatorMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	float ProblemLineThickness = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	float ConnectingLineThickness = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	FColor LineAColor = FColor::Orange;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design")
	FColor LineBColor = FColor::Blue;


	UFUNCTION(BlueprintCallable)
	void RenderLine(const FVector& P1, const FVector& P2, ELineType Type, ACharacter* Character, ELineType PrevType = ELineType::NONE);

	void UpdateALines(const Line& Line, ACharacter* Character);
	ALine* CreateALine(const FVector& P1, const FVector& P2, ELineType Type, ACharacter* Character);

	void RenderAllLines(const TArray<Line>& Lines, ACharacter* Character);

	void CreateConnectingLines(const Line& Line, ACharacter* Character, ELineType LineType);

	void DrawText(const FString& String, const FVector& Pos, FColor Color, ACharacter* Character);

	void RenderSelectionState(const SelectionState& SelectionState, ACharacter* Character);

	void RenderInspectedPoint(const FVector& P, ACharacter* Character);

	void RenderSnappingPoint(const FVector& P, ACharacter* Character);

	void Init(ACharacter* Character);


private:
	float GetDrawScale(const FVector& Point, ACharacter* Character);

	TMap<uint64, TArray<ALine*>> LineMap;
	
};

