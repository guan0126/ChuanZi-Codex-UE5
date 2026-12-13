#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "HomeDoorClearance.generated.h"

class USoundBase;

UCLASS()
class HOMESTORY_API UHomeDoorClearance : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category="Home|Doors")
    static bool IsDoorSweepOccupied(AActor* Passage, AActor* Hinge, AActor* SecondHinge, double SignedAngle);

    UFUNCTION(BlueprintCallable, Category="Home|Doors")
    static void PlayDoorMotionSound(AActor* Passage, USoundBase* Sound, float Volume);
};
