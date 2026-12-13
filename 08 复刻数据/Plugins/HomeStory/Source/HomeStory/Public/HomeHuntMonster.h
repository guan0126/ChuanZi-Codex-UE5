#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HomeHuntMonster.generated.h"

class USoundBase;
class UAnimSequence;
class UAudioComponent;
class USoundAttenuation;
class USkeletalMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EHomeMonsterState : uint8
{
    Dormant, Emerging, Standing, Approach, Ready, WaitingForSight, Chasing, ToHidingPlace,
    Searching, Leaving, DoorBash, Holding, Departed, Released, ExposeWardrobe, Confined
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHomeMonsterCaught);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHomeMonsterEscaped);

UCLASS(Blueprintable,meta=(DisplayName="走廊怪物"))
class HOMESTORY_API AHomeHuntMonster : public ACharacter
{
    GENERATED_BODY()
public:
    AHomeHuntMonster();
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|外观") TObjectPtr<USkeletalMesh> MonsterMesh;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> EmergeAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> StandAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> IdleAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> WalkAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> RunAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> GrabAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> BiteAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> ClawAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|动画") TObjectPtr<UAnimSequence> DoorBashAnim;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音") TArray<TObjectPtr<USoundBase>> Roars;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音") TArray<TObjectPtr<USoundBase>> Footsteps;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音",meta=(DisplayName="出土短叫")) TObjectPtr<USoundBase> EmergenceSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音",meta=(DisplayName="抓住玩家时的叫声")) TObjectPtr<USoundBase> CaptureSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音",meta=(DisplayName="追击时的僵尸声音")) TArray<TObjectPtr<USoundBase>> ChaseVoices;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音",meta=(DisplayName="重脚步音量倍率",ClampMin="0",UIMax="3")) float FootstepVolumeMultiplier=1.5f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音") TObjectPtr<USoundBase> DoorKnockSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|声音") TObjectPtr<USoundBase> DoorBreakSound;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|追逐",meta=(DisplayName="追击速度",ClampMin="1",Units="cm/s")) float ChaseSpeed=200.f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="怪物|追逐",meta=(DisplayName="步行速度",ClampMin="1",Units="cm/s")) float WalkSpeed=120.f;
    UPROPERTY(VisibleInstanceOnly,BlueprintReadOnly,Category="怪物") EHomeMonsterState State=EHomeMonsterState::Dormant;
    UPROPERTY(BlueprintAssignable, Category="怪物") FHomeMonsterCaught OnCaught;
    UPROPERTY(BlueprintAssignable, Category="怪物") FHomeMonsterEscaped OnEscaped;
    UFUNCTION(BlueprintCallable, Category="怪物") void StartEmergence(APawn* Player,bool bCinematic);
    UFUNCTION(BlueprintPure, Category="怪物") bool IsEmerging() const;
    UFUNCTION(BlueprintPure, Category="怪物") bool IsReadyToChase() const;
    UFUNCTION(BlueprintCallable, Category="怪物") void BeginChase(bool bRequiresSight);
    UFUNCTION(BlueprintCallable, Category="怪物") void StartSearch(FVector LastSeen);
    UFUNCTION(BlueprintCallable, Category="怪物") void ResumeHuntAfterHiding();
    UFUNCTION(BlueprintCallable, Category="怪物") void PlayGrab();
    bool WitnessesEntry() const;
    void PursueWardrobe(FVector Approach,FName ClosetId);
    bool IsApproachingWitnessedWardrobe() const;
    void PrepareRunner(APawn* Player);
    void BeginInPlace(APawn* Player);
    bool StageRush(FVector Goal,float Speed,float Delta);
    void ConfineToLiving();
    void FadeSounds(float Duration);
    void PlayEmergenceCall();
    void PlayCaptureCall();
    void StageStep(float Gain);
    void Dissolve(float Remaining);
    UPROPERTY(EditAnywhere,Category="怪物|外观") TArray<TObjectPtr<UMaterialInterface>> EndingMaterials;
    static FVector PlanPoint(float X,float Y,float Z);
    static int32 RoomZoneAt(const FVector& Location);
    static FVector RoomCenterAt(const FVector& Location);
private:
    struct FDoor
    {
        FName Id;
        TWeakObjectPtr<AActor> Hinge,Other,Leaf,OtherLeaf,Passage;
        FVector Mid=FVector::ZeroVector;
        FVector Normal=FVector::ZeroVector;
    };
    TWeakObjectPtr<APawn> Target;
    TArray<FDoor> Doors;
    TArray<TWeakObjectPtr<AActor>> SearchProps;
    TWeakObjectPtr<AActor> CurrentSearchProp;
    UPROPERTY(Transient) TObjectPtr<USoundAttenuation> SpatialAudio;
    TWeakObjectPtr<UAudioComponent> LastVoice;
    TArray<TWeakObjectPtr<UAudioComponent>> PlayingSounds;
    int32 LastChaseVoice=INDEX_NONE;
    FCollisionQueryParams Query(bool bIgnoreBreakableClosedDoors) const;
    void SetUpTarget(APawn* Player,bool bCinematic);
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> DissolveMIDs;
    bool AllowedDoor(const FDoor& Door) const;
    bool DoorSeparatesPlayer(const FDoor& Door) const;
    bool ClearSegment(const FVector& A,const FVector& B,bool bIgnoreDoors) const;
    bool BuildRoute(FVector Goal);
    bool WalkTo(const FVector& Goal,float Speed,float Delta,float Tolerance);
    bool TryReachWitnessedWardrobe(float Delta);
    bool CanSeeTarget(bool bWitnessingCloset=false) const;
    bool OnPlayersScreen() const;
    void Face(const FVector& Point,float Delta);
    void SetState(EHomeMonsterState NewState);
    void PlayClip(UAnimSequence* Clip,bool bLoop,float Rate=1.f);
    void PlayEmergenceStage(UAnimSequence* Clip, float Rate, float BlendInSeconds);
    void PlayMovementLoop();
    void AdvanceGait(float Distance, float TurnDegrees);
    void GroundSupportFoot();
    void PickSearchTarget();
    void InvestigateFurniture(float Delta);
    void BeginLeaving();
    void Depart();
    void UpdateDoor(float Delta);
    void RestoreDoor();
    UAudioComponent* Emit(USoundBase* Sound,float Volume,FVector Location,bool bTail=false,const UObject* PlaybackContext=nullptr);
    void Vocalize(bool bTail=false);
    void Footfall(float Volume=1.f,bool bTail=false);
    TArray<FVector> Path;
    FVector PathGoal=FVector::ZeroVector, HidingSpot=FVector::ZeroVector, SearchGoal=FVector::ZeroVector;
    FVector FurnitureTarget=FVector::ZeroVector;
    FVector MeshRest=FVector::ZeroVector;
    FRotator DoorRest,OtherRest;
    float FloorZ=0.f, StateTime=0.f, NextPath=0.f, SearchTime=0.f, ClawRemaining=0.f, NextRoar=0.f;
    int32 NextDebrisCue=0;
    float GaitPhase=0.f, GaitStillSeconds=0.f;
    bool bGaitActive=false, bGaitRunning=false;
    FName PlantedFoot=NAME_None;
    FVector FootAnchor=FVector::ZeroVector;
    int32 HitDoor=INDEX_NONE,Knocks=0,LastRoar=INDEX_NONE,LastStep=INDEX_NONE;
    int32 SearchZone=0, FurnitureHits=0;
    bool bFullIntro=false,bBiting=false,bTargetLocked=false;
    bool bClawHasHit=false,bKnockBeforeBash=false,bStaged=false;
    EHomeMonsterState AfterDoor=EHomeMonsterState::Dormant;
};
