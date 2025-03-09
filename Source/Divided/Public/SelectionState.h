#pragma once
#include "CoreMinimal.h"
#include "DividedMathUtility.h"


struct DIVIDED_API SelectionState
{
	TMap<uint64, FVector> SelectedPoints;
	TMap<uint64, FVector> CompletedPoints;

	TArray<Line> CompletedLines;
	int ToFinalizeCount = 0;

	const float MIN_DIST = 100000;
	float ClosestPDist = BIG_NUMBER;

	uint8 ActivePoints = 0;
	FVector DividendP1;
	FVector DividendP2;
	FVector DivisorP1;
	FVector DivisorP2;
	TArray<Line> ActiveFaceLines;

	FVector ClosestP;
};


