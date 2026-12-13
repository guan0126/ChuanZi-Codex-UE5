#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HomeHallPainting.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class AHomeAdventureDirector;

UCLASS(Blueprintable,meta=(DisplayName="走廊掉落的挂画"))
class HOMESTORY_API AHomeHallPainting : public AActor
{
    GENERATED_BODY()
public:
    AHomeHallPainting();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="挂画") TObjectPtr<UStaticMeshComponent> Frame;
    UPROPERTY(EditAnywhere,Category="挂画",meta=(DisplayName="画面宽度",Units="cm",ClampMin="1")) float PaintingWidth=63.f;
    UPROPERTY(EditAnywhere,Category="挂画",meta=(DisplayName="触发范围半宽",Units="cm",ClampMin="1")) float TriggerHalfWidth=115.f;
    UPROPERTY(EditAnywhere,Category="挂画",meta=(DisplayName="向走廊延伸的触发距离",Units="cm",ClampMin="1")) float TriggerDepth=242.f;
private:
    void SetFallPosition(float T);
    UPROPERTY() TObjectPtr<USceneComponent> Hinge;
    TWeakObjectPtr<AHomeAdventureDirector> Adventure;
    float FallSeconds=0.f, DropHeight=0.f;
    bool bFalling=false;
};
