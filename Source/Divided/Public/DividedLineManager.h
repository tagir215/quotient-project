#pragma once

#include "CoreMinimal.h"
#include "DividedMathUtility.h"


class DividedLineManager {
	TQueue<uint32>FreeIndicies;
	TMap<uint64, Gindex> GindexMap;
	TArray<Line> LineArray;

	DividedLineManager() {
		for (uint32 i = 0; i < UINT32_MAX; ++i) {
			FreeIndicies.Enqueue(i);
		}
	}

	void CreateLine(uint64 Key) {

			}

	void RemoveLine(uint64 Key) {
		if (!GindexMap.Contains(Key)) return;

		Gindex GInd = GindexMap[Key];
		GInd.Increment();
		FreeIndicies.Enqueue(GInd.GetIndex());
	}


	void GetLine(uint64 Key) {
		Gindex GInd = GindexMap[Key];
	}
};

