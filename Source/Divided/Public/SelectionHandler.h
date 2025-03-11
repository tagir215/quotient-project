// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "SelectionState.h"
#include "DividedMathUtility.h"
#include "CoreMinimal.h"

/**
 * 
 */
class DIVIDED_API SelectionHandler
{
public:
	SelectionHandler();
	~SelectionHandler();

	void HandleInteract(SelectionState* SelectionState, UWorld* World, const FVector& HitLocation, const FVector& HitNormal, TArray<Line>& Lines);

	void SelectA(SelectionState* SelectionState, UWorld* World);
	void SelectB(SelectionState* SelectionState, UWorld* World);

	void LockSolution(SelectionState* SelectionState);
	void Clear(SelectionState* SelectionState);
	void FinalizeSolution(SelectionState* SelectionState);
	void ResetSolution(SelectionState* SelectionState);
	void DeleteLines(SelectionState* SelectionState);

private:

	bool CheckLineDoesntIntersect(bool IsA, SelectionState* SelectionState, UWorld* World);

	void FilterLines(const Face& FAce, TArray<Line>& FilteredLines);
};
