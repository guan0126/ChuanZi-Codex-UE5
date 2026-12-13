#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/WorldSubsystem.h"
#include "HomeMenu.generated.h"

class AHomeHuntDirector;
class AHomeStoryDirector;
class IInputProcessor;
class SHomeMenu;
class SWidget;
class UTexture2D;
class UGameViewportClient;

UENUM(BlueprintType)
enum class EHomeMenuPage : uint8 { None, Main, Pause, Settings, Credits, Good, Bad, Death };

UCLASS()
class HOMESTORY_API AHomeMenuMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHomeMenuMode();
};

UCLASS()
class HOMESTORY_API UHomeMenuProfile : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly,Category="菜单") bool bStarted=false;
    UPROPERTY(BlueprintReadOnly,Category="设置") float Master=1.f;
    UPROPERTY(BlueprintReadOnly,Category="设置") float MusicVolume=1.f;
    UPROPERTY(BlueprintReadOnly,Category="设置") float EffectsVolume=1.f;
    UPROPERTY(BlueprintReadOnly,Category="设置") float Brightness=1.f;
    UPROPERTY(BlueprintReadOnly,Category="设置") int32 FrameLimit=60;
};

UCLASS()
class HOMESTORY_API UHomeMenuSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;
    virtual void Tick(float Dt) override;
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHomeMenuSubsystem,STATGROUP_Tickables); }
    UFUNCTION(BlueprintPure,Category="菜单") static UHomeMenuSubsystem* ForWorld(const UObject* Context);
    UFUNCTION(BlueprintCallable,Category="菜单") void Show(EHomeMenuPage Page);
    UFUNCTION(BlueprintCallable,Category="菜单") void Back();
    UFUNCTION(BlueprintCallable,Category="菜单") void StartNewGame();
    UFUNCTION(BlueprintCallable,Category="菜单") void ContinueGame();
    UFUNCTION(BlueprintCallable,Category="菜单") void ReturnToMenu();
    UFUNCTION(BlueprintCallable,Category="菜单") void Quit();
    UPROPERTY(Transient, BlueprintReadOnly, Category="菜单") EHomeMenuPage Current=EHomeMenuPage::None;
    UPROPERTY(Transient,BlueprintReadOnly,Category="菜单") TObjectPtr<UHomeMenuProfile> Profile;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Artwork;
    bool PauseKey(const FKey& Key,bool bRepeat);
    UFUNCTION(BlueprintCallable,Category="设置") void SetMaster(float Value);
    UFUNCTION(BlueprintCallable,Category="设置") void SetMusicVolume(float Value);
    UFUNCTION(BlueprintCallable,Category="设置") void SetEffectsVolume(float Value);
    UFUNCTION(BlueprintCallable,Category="设置") void SetBrightness(float Value);
    UFUNCTION(BlueprintCallable,Category="设置") void SetFrameLimit(int32 Value);
    void RestoreDefaultSettings();
    void SaveProfile();
    bool HasDeathCheckpoint() const;
    void RestoreAfterFailedTravel();
    bool IsMenuLevel() const { return bMainWorld; }
protected:
    virtual bool DoesSupportWorldType(EWorldType::Type Type) const override;
private:
    void ApplySettings();
    void ApplyAudioSettings();
    void ResumePlay();
    void Travel(const TCHAR* Map,const TCHAR* Options);
    void FindControllers();
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakObjectPtr<AHomeStoryDirector> Story;
    TWeakObjectPtr<AHomeHuntDirector> Hunt;
    TSharedPtr<IInputProcessor> Keys;
    TSharedPtr<SHomeMenu> Widget;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> LoadingArtwork;
    TWeakPtr<SWidget> PreviousFocus;
    EHomeMenuPage ParentPage=EHomeMenuPage::None;
    bool bHomeWorld=false,bMainWorld=false,bTravel=false,bSavedCursor=false,bPauseOwned=false,bHadUIFocus=false;
    bool bEntrySet=false,bGraphicsApplied=false;
    float OriginalMaxFPS=0.f,OriginalGamma=2.2f;
    FString ProfileSlot,AdventureSlot;
};
