// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/**
 * 
 */
class DIVIDED_API DividedMathUtility
{
public:
	DividedMathUtility();
	~DividedMathUtility();

	static void IntersectBetweenLines(FVector PA1, FVector PA2, FVector PB1, FVector PB2, bool* Intersects, FVector* IntersectPoint);


	static uint64 GetKey(const FVector& Vec) {
		return Morton(Vec.X, Vec.Y, Vec.Z);
	}

private:
	static uint64 Morton(uint32 x, uint32 y, uint32 z);
};
