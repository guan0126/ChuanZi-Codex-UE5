#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HomeLoading.generated.h"

struct FStreamableHandle;
class SHomeLoadingScreen;
class UGameViewportClient;
class UTexture2D;

// The game instance and its viewport survive the menu world's teardown during OpenLevel.
UCLASS()
class UHomeLoading : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    bool Begin(FName Map, const FString& Options, UTexture2D* Image);
    bool IsActive() const { return Screen.IsValid(); }
    virtual void Deinitialize() override;

private:
    bool TickTravel(float DeltaSeconds);
    void Close();
    TWeakObjectPtr<UGameViewportClient> Viewport;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Artwork;
    TSharedPtr<SHomeLoadingScreen> Screen;
    TSharedPtr<FStreamableHandle> Resources;
    FTSTicker::FDelegateHandle TickHandle;
    FDelegateHandle FailureHandle;
    FName TargetMap;
    FString TravelOptions;
    bool bOpened=false;
};
