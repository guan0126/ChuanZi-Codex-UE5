#pragma once
#include "CoreMinimal.h"
#include "Engine/TargetPoint.h"
#include "HomeLivingScarePoint.generated.h"

// Place the marker's origin on the living room floor. The editor arrow does not render in game.
UCLASS(Blueprintable,meta=(DisplayName="客厅惊吓怪物出生点"))
class HOMESTORY_API AHomeLivingScarePoint : public ATargetPoint
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="惊吓",meta=(DisplayName="冲向玩家速度",Units="cm/s",ClampMin="1"))
    float RushSpeed=855.f;
};
