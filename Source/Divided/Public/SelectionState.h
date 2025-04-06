#pragma once
#include "CoreMinimal.h"
#include "DividedMathUtility.h"


struct DIVIDED_API SelectionState
{
	TMap<uint64, Point> Points;
	TArray<Line> Lines;
	int ToFinalizeCount = 0;

	const float MIN_DIST = 100000;
	float ClosestPDist = BIG_NUMBER;
	FVector ClosestNormal;
	uint8 ActivePoints = 0;
	FVector DividendP1;
	FVector DividendP2;
	FVector DivisorP1;
	FVector DivisorP2;
	FVector ClosestP;

	FVector CurrentProblemP;
};


