#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HomeHuntDirector.generated.h"

class AHomeHuntMonster;
class AHomeStoryDirector;
class ACharacter;
class AHUD;
class UAnimSequenceBase;
class ULightComponent;
class SHomeStoryOverlay;
class SHuntDeathScreen;
class UGameViewportClient;
class USoundBase;
class UTexture2D;

UCLASS()
class HOMESTORY_API UHomeHuntCheckpoint : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    FTransform Place;
    TMap<FName,bool> Flags;
    TMap<FName,double> DoorValues;
    TMap<FName,FTransform> PropTransforms;
    TMap<FName,bool> PropHidden;
    bool bAvailable = false;
};

UCLASS(NotBlueprintable, Transient)
class HOMESTORY_API AHomeHuntCamera : public AActor
{
    GENERATED_BODY()
public:
    FMinimalViewInfo Shot;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Result) override { Result = Shot; }
};

UENUM(BlueprintType)
enum class EHomeHuntPhase : uint8
{
    Waiting, CameraPan, Emerging, CameraReturn, Hunting, Biting, Falling, RedFade, Dead, Escaped,
    KitchenRush, KitchenFlash, KitchenDialogue, LivingRise, GoodFade, BadWalk, BadLunge,
    BadBlackout, BadWake, BadDream, BadCurtain, Ending
};

UCLASS(Blueprintable, meta=(DisplayName="走廊怪物遭遇"))
class HOMESTORY_API AHomeHuntDirector : public AActor
{
    GENERATED_BODY()
public:
    AHomeHuntDirector();
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="走廊触发点")) TObjectPtr<AActor> TriggerPoint;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="怪物爬出点")) TObjectPtr<AActor> SpawnPoint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="触发区半宽与半深（厘米）")) FVector2D TriggerExtent = FVector2D(120,40);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="怪物类型")) TSubclassOf<AHomeHuntMonster> MonsterClass;
    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="闪烁的走廊灯")) TObjectPtr<AActor> FlickerLight;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="玩家被咬动画")) TObjectPtr<UAnimSequenceBase> PlayerBiteAnim;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="玩家被抓动画")) TObjectPtr<UAnimSequenceBase> PlayerGrabAnim;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="遭遇", meta=(DisplayName="玩家倒地动画")) TObjectPtr<UAnimSequenceBase> PlayerDeathAnim;
    UPROPERTY(Transient, BlueprintReadOnly, Category="遭遇") EHomeHuntPhase Phase = EHomeHuntPhase::Waiting;
    UPROPERTY(Transient, BlueprintReadOnly, Category="遭遇") TObjectPtr<AHomeHuntMonster> Monster;
    UFUNCTION(BlueprintPure, Category="遭遇", meta=(WorldContext="WorldContextObject")) static bool CanEnterSecondBedroom(const UObject* WorldContextObject);
    UFUNCTION(BlueprintCallable, Category="遭遇", meta=(WorldContext="WorldContextObject")) static void ShowHomeHint(const UObject* WorldContextObject, FText Text);
    UFUNCTION(BlueprintCallable, Category="遭遇", meta=(WorldContext="WorldContextObject")) static void NotifyBreakerInteraction(const UObject* WorldContextObject);
    UFUNCTION(BlueprintCallable, Category="遭遇") void ContinueFromBreaker();
    bool CanContinueAfterDeath() const;
    UFUNCTION(BlueprintCallable, Category="遭遇") void PrepareKitchenScare();
    UFUNCTION(BlueprintCallable, Category="遭遇") void StartKitchenScare();
    UFUNCTION(BlueprintCallable, Category="遭遇") void StartLivingHunt();
    UFUNCTION(BlueprintCallable, Category="遭遇") void StartFinalEscape(bool bGood);
    UFUNCTION(BlueprintCallable, Category="遭遇") void StartBadEnding();
    UFUNCTION(BlueprintCallable, Category="遭遇") void StartGoodEnding();
    UFUNCTION(BlueprintPure, Category="遭遇") bool SuppressQuestDialogue() const;
    bool HasVisibleHint() const { return HintWidget.IsValid(); }
    bool IsLivingRiseDarkPulse() const { return Phase==EHomeHuntPhase::LivingRise && !bPulse; }
    bool Hint(FText Text);
    UFUNCTION(BlueprintCallable, Category="遭遇", meta=(WorldContext="WorldContextObject")) static void BeforeEnterCloset(const UObject* WorldContextObject, FName ClosetId);
    UFUNCTION(BlueprintPure, Category="遭遇", meta=(WorldContext="WorldContextObject")) static bool CanExitCloset(const UObject* WorldContextObject);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="遭遇|衣柜", meta=(DisplayName="离开衣柜长按时长（秒）", ClampMin="0.1", UIMax="3.0"))
    float ClosetExitHoldSeconds=1.f;
    bool CanStartClosetExit() const;
    float ClosetExitProgress() const;
    UFUNCTION(BlueprintPure, Category="遭遇", meta=(WorldContext="WorldContextObject")) static FName GetHiddenCloset(const UObject* WorldContextObject);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="遭遇|声音") TObjectPtr<USoundBase> KitchenScareSound;
    UPROPERTY(EditAnywhere,Category="遭遇|被抓",meta=(DisplayName="抓捕鬼影")) TSoftObjectPtr<UTexture2D> GrabGhostImage{FSoftObjectPath(TEXT("/Game/HearthHouse/Presentation/T_GrabGhost.T_GrabGhost"))};
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="遭遇|被抓",meta=(DisplayName="被抓鬼脸不透明度",ClampMin="0",ClampMax="1",ToolTip="0 隐藏鬼脸，1 完全显示。镜头震动结束时鬼脸淡出。")) float GrabGhostOpacity=.47f;
protected:
    virtual void BeginPlay() override;
private:
    bool EnsurePlayer();
    void CaptureCheckpoint();
    void RestoreCheckpoint();
    void SetLocked(bool Locked);
    void StartCamera();
    void SetPhase(EHomeHuntPhase Next);
    void UpdateCamera(float Pan, float Shake);
    void ReleaseCamera();
    void Flicker(bool Enabled);
    void PlayFlickerSound();
    AHomeHuntMonster* CreateMonsterAt(FVector Ground, bool bConnectHunt);
    bool SpawnMonster();
    bool StartCinematicDialogue(const TArray<FText>& Pages,bool bAutomatic);
    void TickAdventureShot(float Dt);
    void SceneLights(bool bFlash);
    void CameraAtPlayer(float Zoom, float Shake=0.f);
    void SetFade(float From,float To,float Seconds,FLinearColor Color,bool bHold);
    void SetEndingCover(FLinearColor Color,float Opacity);
    void EndCinematicMonster();
    FVector Marker(FName Tag,FVector Fallback) const;
    void StartEncounter();
    UFUNCTION() void Caught();
    UFUNCTION() void Escaped();
    void PaintDeath(float Edge, float Background, bool ShowMenu);
    void UpdateHint(float Dt);
    void RemoveHint();
    TWeakObjectPtr<APlayerController> PC;
    TWeakObjectPtr<ACharacter> Player;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakObjectPtr<AHUD> HiddenHUD;
    UPROPERTY(Transient) TObjectPtr<AHomeHuntCamera> Camera;
    FMinimalViewInfo StartView;
    FVector FocusOffset = FVector::ZeroVector;
    TWeakObjectPtr<ULightComponent> Lamp;
    bool bLampWasHidden = false;
    float BaseIntensity = 0, Time = 0, GrabDuration = 0, BiteDuration = 0, FallDuration = 0;
    bool bPlayingBite = false;
    bool bInteracted = false, bRetry = false, bRestored = false, bLocked = false, bWasHiding = false, bLampModified = false;
    TSharedPtr<SHomeStoryOverlay> HintWidget;
    TSharedPtr<SHuntDeathScreen> DeathWidget;
    FText HintText;
    float HintTime = 0;
    int32 HintLetters = 0;
    TWeakObjectPtr<AHomeStoryDirector> DialogueStyle;
    UPROPERTY(Transient) TObjectPtr<AHomeHuntMonster> ScareMonster;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> LoadedGrabGhost;
    float KitchenRushSpeed=855.f;
    bool bLivingHunt=false, bFinalEscape=false, bGoodEscape=false, bWardrobeWitnessed=false, bLineStarted=false;
    bool bGoodIllustrationStarted=false;
    FDelegateHandle DreamMusicPageListener;
    FName WardrobeId;
    double WardrobeEnteredAt=-100.;
    double ClosetHoldStartedAt=-1.;
    bool bClosetMouseDown=false;
    FVector HallDestination=FVector::ZeroVector, BadWalkDirection=FVector::ZeroVector;
    FTransform DeskStart;
    float NextLightPulse=0,NextHeavyStep=0;
    bool bPulse=false;
    int32 FlickerRoom=INDEX_NONE;
    struct FFlickerState
    {
        TWeakObjectPtr<ULightComponent> Light;
        int32 Room=0; // Zero marks a living room or kitchen circuit active throughout the rise.
        float Intensity=0.f;
        bool bVisible=false, bHidden=false, bActorHidden=false, bOverridden=false;
    };
    TArray<FFlickerState> FlickerLights;
    TMap<TWeakObjectPtr<AActor>,bool> FlickerGlow;
};
