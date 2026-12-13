#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "HomeAdventureDirector.generated.h"

class AHomeHuntDirector;
class AHomeStoryDirector;
class UHomeAdventureUI;
class ACharacter;
class UCameraComponent;
class USpringArmComponent;
class UPointLightComponent;
class USpotLightComponent;
class UBoxComponent;
class UDirectionalLightComponent;
class USoundBase;

UENUM(BlueprintType)
enum class EHomeQuest : uint8
{
    Opening, Kitchen, KitchenDialogue, CheckBreaker, FindParents, Emergence, Hide,
    ReturnToParents, FindDisc, UseComputer, ComputerQuestion, Choose, PasswordDialogue,
    UnlockStore, FindFuse, InstallFuse, OpenExit, ExitRoute, Finale, Complete
};

UCLASS()
class HOMESTORY_API UHomeAdventureSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 Version = 1;
    UPROPERTY() bool bCompleted = false;
    UPROPERTY() EHomeQuest Quest = EHomeQuest::Opening;
    UPROPERTY() FTransform Place;
    UPROPERTY() TArray<FName> Items;
    UPROPERTY() bool bPowerLost = false;
    UPROPERTY() bool bScareDone = false;
    UPROPERTY() bool bGood = false;
    UPROPERTY() bool bCode = false;
    UPROPERTY() bool bDoorUnlocked = false;
    UPROPERTY() bool bParents = false;
    UPROPERTY() bool bInstalled = false;
    // Older checkpoints already passed the tutorial.
    UPROPERTY() int32 TutorialStep = 2;
    UPROPERTY() bool bLivingIntroduced = true;
    UPROPERTY() bool bVisitedLiving = true;
    UPROPERTY() bool bVisitedKitchen = true;
    UPROPERTY() bool bExitClosetHintPending = false;
    UPROPERTY() bool bHallPaintingFell = true;
    UPROPERTY() bool bFirstBiteDeath = false;
    UPROPERTY() bool bRespawnLineShown = false;
    UPROPERTY() bool bExitCheckpointReached = false;
};

UCLASS(Blueprintable,meta=(DisplayName="住宅逃生任务"))
class HOMESTORY_API AHomeAdventureDirector : public AActor
{
    GENERATED_BODY()
public:
    AHomeAdventureDirector();
    static AHomeAdventureDirector* Find(const UObject* Context);
    bool CanStartCorridor() const;
    bool CanOpenBedroom() const;
    bool CanOpenMap() const;
    bool IsGoodChoice() const { return bGood; }
    bool WantsResume() const;
    bool HasCheckpoint() const;
    void RecordBiteDeath();
    void RestoreAdventure();
    void RefreshRoomLights();
    static bool IsBedroom(int32 Room);
    void OnCorridorStarted();
    void OnHuntChaseStarted();
    void OnHuntEscaped();
    void OnScareFinished();
    void OnEndingFinished(bool bGoodEnding);
    bool HallPaintingFell() const { return bHallPaintingFell; }
    void RecordHallPaintingFall() { bHallPaintingFell=true; }
    UFUNCTION(BlueprintCallable,Category="剧情",meta=(WorldContext="Context")) static void RefreshFocus(const UObject* Context);
    UFUNCTION(BlueprintCallable,Category="剧情",meta=(WorldContext="Context")) static void UseQuestItem(const UObject* Context,FName Id);
    UFUNCTION(BlueprintCallable,Category="剧情",meta=(WorldContext="Context")) static bool AllowDoorUse(const UObject* Context,FName Id);
    UFUNCTION(BlueprintCallable,Category="剧情",meta=(WorldContext="Context")) static void SetClosetAnchor(const UObject* Context,FVector Anchor);
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Category="任务") EHomeQuest Quest=EHomeQuest::Opening;
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Category="任务") TArray<FName> Items;
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Category="任务") bool bLightOn=false;
    UPROPERTY(EditAnywhere,Category="任务|音效") TObjectPtr<USoundBase> LightsOffSound;
    UPROPERTY(EditAnywhere,Category="任务|音效") TObjectPtr<USoundBase> FuseInstallSound;
    UPROPERTY(EditAnywhere,Category="任务|道具") TSubclassOf<AActor> LighterClass;
    virtual void Tick(float DeltaSeconds) override;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    bool SaveCheckpoint();
    void SaveItemCheckpoint();
    void SetQuest(EHomeQuest Next);
    void UpdateObjective();
    void UpdateFocus();
    double GetExitDepthCm() const;
    void UpdateExitPassage();
    UPROPERTY(Transient) TObjectPtr<UBoxComponent> ExitReturnBarrier;
    void PrepareClosetView(FVector Anchor);
    void UpdateClosetView(float DeltaSeconds);
    void Use(FName Id);
    bool Door(FName Id);
    void Page(int32 Index);
    void EndDialogue();
    void Choice(bool Good);
    void CodeAccepted();
    void OpenStoreDoor(bool bRestore);
    void SetLights();
    void UpdateBedroomLights();
    void SetFlame(bool On);
    void SetLighterReach(float GroundRadius);
    void ToggleLighter();
    void UpdateFlame(int32 Area);
    void Hint(const TCHAR* Text);
    void SyncProps();
    void UpdateWorld(int32 Area);
    void BindGame();
    FString Slot() const;
    UPROPERTY(Transient) TObjectPtr<ACharacter> Player;
    UPROPERTY(Transient) TObjectPtr<AHomeStoryDirector> Story;
    UPROPERTY(Transient) TObjectPtr<AHomeHuntDirector> Hunt;
    UPROPERTY(Transient) TObjectPtr<UHomeAdventureUI> UI;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Flame;
    UPROPERTY(Transient) TObjectPtr<USpotLightComponent> LighterGroundLight;
    TWeakObjectPtr<UDirectionalLightComponent> AmbientFill;
    float PoweredFillIntensity=0.f;
    float CurrentGroundRadius=0.f;
    UPROPERTY(Transient) TObjectPtr<AActor> LighterModel;
    UPROPERTY(Transient) TMap<FName,TObjectPtr<AActor>> Points;
    TArray<TWeakObjectPtr<AActor>> RoomLights, ExitLights, FillLights;
    TArray<TWeakObjectPtr<AActor>> BedroomLights, ParentsLights;
    TMap<TWeakObjectPtr<AActor>,bool> OriginalHidden;
    FVector ClosetAnchor=FVector::ZeroVector;
    TWeakObjectPtr<USpringArmComponent> CameraArm;
    TWeakObjectPtr<UCameraComponent> PlayerCamera;
    FVector NormalCameraOffset=FVector::ZeroVector;
    FVector LastClosetPivot=FVector::ZeroVector;
    FVector CabinetCenter=FVector::ZeroVector, CabinetExtent=FVector::ZeroVector;
    bool bAdjustingClosetView=false, bCameraWasInCloset=false;
    bool bLivingEntryPending=false;
    bool bFirstLivingDialoguePlaying=false;
    bool bFirstBiteDeath=false, bRespawnLineShown=false;
    bool bExitCheckpointReached=false, bRestoreExitHunt=false;
    int32 TutorialStep=0;
    bool bLivingIntroduced=false, bExitClosetHintPending=false, bHallPaintingFell=false;
    bool bReady=false,bPowerLost=false,bInstalled=false,bScareDone=false,bScareTriggered=false,bGood=false,bCode=false,bDoorUnlocked=false,bParents=false;
    bool bForceLighter=false,bInDark=false,bRoomDarkApplied=false,bExitDarkApplied=false,bFillDarkApplied=false;
    int32 LastArea=0;
};
