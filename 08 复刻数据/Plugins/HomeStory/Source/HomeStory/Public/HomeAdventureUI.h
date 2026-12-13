#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HomeAdventureUI.generated.h"

class SHomeAdventureScreen;
class UGameViewportClient;
class UTexture2D;
class USoundBase;
class IInputProcessor;
class AHomeHuntDirector;
class AHUD;
class SImage;

UENUM(BlueprintType)
enum class EHomeModal : uint8 { None, Map, Choice, Keypad, GoodEnding, BadEnding };

UCLASS(ClassGroup=(UI),meta=(DisplayName="住宅任务界面"))
class HOMESTORY_API UHomeAdventureUI : public UActorComponent
{
    GENERATED_BODY()
public:
    UHomeAdventureUI();
    UFUNCTION(BlueprintCallable,Category="界面") void SetObjective(const FString& Text,const TArray<FVector>& WorldTargets,bool bShowMapHint=false);
    UFUNCTION(BlueprintCallable,Category="界面") void SetItems(const TArray<FName>& OrderedItems);
    UFUNCTION(BlueprintCallable,Category="界面") void SetPrompt(const FVector& WorldAnchor,const FString& Suffix,bool bNearby=true);
    UFUNCTION(BlueprintCallable,Category="界面") void ClearPrompt();
    UFUNCTION(BlueprintPure,Category="界面") static bool ShouldDrawLegacyPrompts(const class APlayerController* Player);
    UFUNCTION(BlueprintPure,Category="界面|交互提示",meta=(WorldContext="WorldContextObject"))
    static float GetInteractionMouseSize(const UObject* WorldContextObject);
    UFUNCTION(BlueprintCallable,Category="界面|交互提示",meta=(DefaultToSelf="HUD"))
    static void DrawInteractionMouse(AHUD* HUD, FVector2D Center);
    UFUNCTION(BlueprintCallable,Category="界面|交互提示",meta=(DefaultToSelf="HUD"))
    static void DrawAdventureInteractionMouse(AHUD* HUD);
    UFUNCTION(BlueprintCallable,Category="界面") void OpenChoice();
    UFUNCTION(BlueprintPure,Category="界面") bool AreChoiceOptionsVisible() const;
    UFUNCTION(BlueprintCallable,Category="界面") void OpenKeypad();
    UFUNCTION(BlueprintCallable,Category="界面") void OpenMap();
    UFUNCTION(BlueprintCallable,Category="界面") void CloseModal();
    UFUNCTION(BlueprintCallable,Category="界面") void ShowEnding(bool bGood);
    UFUNCTION(BlueprintCallable,Category="界面|演出") void SetCinematicCover(FLinearColor Color,float Opacity);
    UFUNCTION(BlueprintPure,Category="界面") bool IsInventoryVisible() const;
    UPROPERTY(Transient,BlueprintReadOnly,Category="界面") EHomeModal Modal=EHomeModal::None;
    UPROPERTY(Transient,BlueprintReadOnly,Category="界面") FString Objective;
    UPROPERTY(Transient,BlueprintReadOnly,Category="界面") FString KeypadDigits;
    UPROPERTY(Transient,BlueprintReadOnly,Category="界面") TArray<FName> Items;
    UPROPERTY(EditAnywhere,Category="界面|音效") TObjectPtr<USoundBase> ObjectiveSound;
    UPROPERTY(EditAnywhere,Category="界面|音效") TObjectPtr<USoundBase> WrongCodeSound;
    UPROPERTY(Transient) TObjectPtr<USoundBase> KeyPressSound;
    UPROPERTY(EditAnywhere,Category="界面|音效") TObjectPtr<USoundBase> UnlockSound;
    UPROPERTY(EditAnywhere,Category="界面|图标") TObjectPtr<UTexture2D> LighterIcon;
    UPROPERTY(EditAnywhere,Category="界面|图标") TObjectPtr<UTexture2D> DiscIcon;
    UPROPERTY(EditAnywhere,Category="界面|图标") TObjectPtr<UTexture2D> FuseIcon;
    UPROPERTY(EditAnywhere,Category="界面|图标") TObjectPtr<UTexture2D> MouseIcon;
    UPROPERTY(EditAnywhere,Category="界面|图标") TObjectPtr<UTexture2D> RingIcon;
    DECLARE_MULTICAST_DELEGATE_OneParam(FChoiceSelected,bool);
    DECLARE_MULTICAST_DELEGATE(FCodeAccepted);
    FChoiceSelected OnChoice;
    FCodeAccepted OnCodeAccepted;
    void Choose(bool bGood);
    void EnterDigit(int32 Number);
    virtual void TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    friend class SHomeAdventureScreen;
    void SetModal(EHomeModal Next);
    bool Connect();
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SHomeAdventureScreen> Screen;
    TSharedPtr<IInputProcessor> KeyRouter;
    FString DisplayObjective;
    bool bObjectiveMapHint=false;
    bool bDisplayMapHint=false;
    TArray<FVector> Targets;
    TArray<TWeakObjectPtr<AActor>> Closets;
    float TaskAlpha=0.f;
    float ChoiceTypeTime=0.f;
    int32 ChoiceCharacters=0;
    float ErrorSeconds=0.f;
    bool bPrompt=false,bNear=true,bHadCursor=false,bOwnedPawnFlag=false;
    FVector PromptAnchor=FVector::ZeroVector;
    FString PromptSuffix;
    TWeakObjectPtr<AHomeHuntDirector> HuntDirector;
    TSharedPtr<SImage> CinematicCover;
    FLinearColor CoverTint=FLinearColor::Transparent;
};
