#include "HomeHuntMonster.h"
#include "HomeAdventureDirector.h"
#include "HomeAudio.h"
#include "HomeHuntDirector.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogHomeHuntAudio, Log, All);
DEFINE_LOG_CATEGORY_STATIC(LogHomeInvestigation, Log, All);

namespace
{
constexpr double Cell=34.;
constexpr float EmergeRate=1.35f;
constexpr float StandRate=1.2f;
constexpr float RiseBlendSeconds=.24f;
// Full left-right stride lengths of the authored foot-contact cycles, in cm.
constexpr float WalkStride=112.f;
constexpr float RunStride=160.f;
constexpr double C=-.90630778703665,S=.42261826174070, HomePlanUnit=3.6;
struct FZone { int32 Id; double L,T,R,B; };
// The two rectangles of Hall share the same visibility bit in BP_player.
constexpr FZone Zones[]={{1,1017,720,1248,877},{2,952,665,1248,720},{3,900,510,952,665},
    {4,656,460,900,510},{4,952,460,1102,510},{5,656,510,900,665},{6,552,286,952,460},
    {7,780,152,952,286},{8,952,338,1152,460},{9,154,328,552,420},{10,48,58,154,328},
    {11,900,665,952,720},{12,900,460,952,510},{13,48,328,154,420}};
double WideX(double X) { return X+.3*FMath::Clamp(X-900.,0.,52.); }
double WideY(double Y) { return Y+.3*FMath::Clamp(Y-460.,0.,50.)+.3*FMath::Clamp(Y-665.,0.,55.); }
FVector DrawPoint(double X,double Y,double Z)
{
    X=(WideX(X)-900.)*HomePlanUnit; Y=(WideY(Y)-460.)*HomePlanUnit;
    return FVector(X*C-Y*S,X*S+Y*C,Z);
}
int32 ZoneAt(const FVector& P)
{
    const double X=900.+(C*P.X+S*P.Y)/HomePlanUnit,Y=460.+(-S*P.X+C*P.Y)/HomePlanUnit;
    for (const FZone& Z : Zones)
        if (X>=WideX(Z.L) && X<WideX(Z.R) && Y>=WideY(Z.T) && Y<WideY(Z.B)) return Z.Id;
    return 0;
}
bool CapsuleFitsInRoom(const FVector& Center,int32 Room,double Radius)
{
    const double X=900.+(C*Center.X+S*Center.Y)/HomePlanUnit;
    const double Y=460.+(-S*Center.X+C*Center.Y)/HomePlanUnit;
    const double Margin=Radius/HomePlanUnit;
    for(const FZone& Z : Zones)
        if (Z.Id==Room && X>=WideX(Z.L)+Margin && X<WideX(Z.R)-Margin &&
            Y>=WideY(Z.T)+Margin && Y<WideY(Z.B)-Margin) return true;
    return false;
}
int32 DoorSpaceAt(const FVector& P)
{
    // A turn or visibility junction is still part of the same open hallway.
    const int32 Zone=ZoneAt(P);
    switch (Zone)
    {
    case 2: case 3: case 4: case 11: case 12: return 2;
    case 9: case 10: case 13: return 9;
    default: return Zone;
    }
}
FName Field(const TCHAR* Prefix,FName Suffix){return FName(FString(Prefix)+Suffix.ToString());}
bool Flag(UObject* Obj,FName Name)
{
    auto* P=Obj?FindFProperty<FBoolProperty>(Obj->GetClass(),Name):nullptr;
    return P && P->GetPropertyValue_InContainer(Obj);
}
void SetFlag(UObject* Obj,FName Name,bool Value)
{
    if (auto* P=FindFProperty<FBoolProperty>(Obj->GetClass(),Name)) P->SetPropertyValue_InContainer(Obj,Value);
}
void Number(UObject* Obj,FName Name,double Val)
{
    if (auto* P=FindFProperty<FNumericProperty>(Obj->GetClass(),Name))
        P->SetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Obj),Val);
}
int32 Mask(UObject* Obj)
{
    auto* P=Obj?FindFProperty<FIntProperty>(Obj->GetClass(),TEXT("HomeCurrentMask")):nullptr;
    return P?P->GetPropertyValue_InContainer(Obj):0;
}
AActor* Linked(UObject* Obj,FName Name)
{
    auto* P=FindFProperty<FObjectPropertyBase>(Obj->GetClass(),Name);
    return P?Cast<AActor>(P->GetObjectPropertyValue_InContainer(Obj)):nullptr;
}
float Length(UAnimSequence* Anim,float Fallback) { return Anim?FMath::Max(.05f,Anim->GetPlayLength()):Fallback; }
USoundBase* SelectSound(const TArray<TObjectPtr<USoundBase>>& Sounds,int32& Previous)
{
    if (Sounds.IsEmpty()) return nullptr;
    if (Sounds.Num()==1) return Sounds[0];
    const int32 Initial=FMath::RandRange(0,Sounds.Num()-2);
    Previous=Previous==INDEX_NONE?FMath::RandRange(0,Sounds.Num()-1):(Initial>=Previous?Initial+1:Initial);
    return Sounds[Previous];
}
}

AHomeHuntMonster::AHomeHuntMonster()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(31.f,86.f);
    GetCapsuleComponent()->SetGenerateOverlapEvents(true);
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-86),FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    AutoPossessAI=EAutoPossessAI::Disabled;
}
void AHomeHuntMonster::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->DisableMovement();
    if (MonsterMesh) GetMesh()->SetSkeletalMeshAsset(MonsterMesh);
    MeshRest=GetMesh()->GetRelativeLocation();
    // The capsule and the sampled phase both move in the actor tick. Evaluate
    // the pose and its planted foot only after that move, including at turns.
    GetMesh()->AddTickPrerequisiteActor(this);
    GetMesh()->RegisterOnBoneTransformsFinalizedDelegate(
        FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&AHomeHuntMonster::GroundSupportFoot));
    SpatialAudio=NewObject<USoundAttenuation>(this);
    SpatialAudio->Attenuation.bSpatialize=true;
    // Gameplay uses a high orthographic camera. Gain follows the character,
    // while the stereo position still uses the scene's actual audio listener.
    SpatialAudio->Attenuation.bAttenuate=false;
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
}
void AHomeHuntMonster::SetState(EHomeMonsterState NewState)
{
    State=NewState; StateTime=0.f;
}
bool AHomeHuntMonster::IsEmerging() const { return State==EHomeMonsterState::Emerging || State==EHomeMonsterState::Standing; }
bool AHomeHuntMonster::IsReadyToChase() const { return State==EHomeMonsterState::Ready; }
void AHomeHuntMonster::PlayClip(UAnimSequence* Clip,bool bLoop,float Rate)
{
    if (!Clip) return;
    if (bGaitActive)
    {
        bGaitActive=false;
        PlantedFoot=NAME_None;
        GetMesh()->SetRelativeLocation(MeshRest);
    }
    GetMesh()->PlayAnimation(Clip,bLoop);
    GetMesh()->SetPlayRate(Rate);
}
void AHomeHuntMonster::PlayEmergenceStage(UAnimSequence* Clip, float Rate, float BlendInSeconds)
{
    if (!Clip) return;
    auto* Instance=GetMesh()->GetSingleNodeInstance();
    auto* Montage=UAnimMontage::CreateSlotAnimationAsDynamicMontage(Clip,TEXT("DefaultSlot"),BlendInSeconds,0.f);
    if (!Instance || !Montage)
    {
        PlayClip(Clip,false,Rate);
        return;
    }
    // Both full-body poses stay in this slot during the handoff. Changing the
    // single-node asset a second time would reset the outgoing pose immediately.
    Montage->bEnableAutoBlendOut=false;
    if (BlendInSeconds>0.f && Instance->GetCurrentActiveMontage())
    {
        Instance->Montage_Play(Montage,Rate);
    }
    else
    {
        Instance->SetAnimationAsset(Montage,false,Rate);
        Instance->SetPlaying(true);
    }
}
void AHomeHuntMonster::PlayMovementLoop()
{
    const bool bRunning=State==EHomeMonsterState::Chasing || State==EHomeMonsterState::ExposeWardrobe || bStaged;
    UAnimSequence* Clip=bRunning?RunAnim.Get():WalkAnim.Get();
    if (!Clip || (bGaitActive && bGaitRunning==bRunning)) return;
    const float OldPhase=bGaitActive?GaitPhase:(bRunning?.315f:.215f);
    PlayClip(Clip,true,0.f);
    bGaitRunning=bRunning;
    bGaitActive=true;
    GaitPhase=OldPhase;
    GetMesh()->SetPosition(GaitPhase*Clip->GetPlayLength(),false);
}
void AHomeHuntMonster::AdvanceGait(float Distance,float TurnDegrees)
{
    PlayMovementLoop();
    if (!bGaitActive) return;
    GaitStillSeconds=0.f;
    const float Stride=bGaitRunning?RunStride:WalkStride;
    const float ContactStart=bGaitRunning?.315f:.215f;
    const float Old=GaitPhase;
    // At a tight corner the feet still step around a pivot while the body
    // covers little ground. Never advance the clip from requested AI speed.
    const float PivotTravel=FMath::DegreesToRadians(FMath::Abs(TurnDegrees))*22.f;
    const float Next=Old+FMath::Max(Distance,PivotTravel)/Stride;
    GaitPhase=FMath::Fmod(Next,1.f);
    UAnimSequence* Clip=bGaitRunning?RunAnim.Get():WalkAnim.Get();
    GetMesh()->SetPosition(GaitPhase*Clip->GetPlayLength(),false);
    if (FMath::FloorToInt((Next-ContactStart)*2.f)>FMath::FloorToInt((Old-ContactStart)*2.f))
        Footfall();
}
void AHomeHuntMonster::GroundSupportFoot()
{
    if (!bGaitActive) return;
    const float Touchdown=bGaitRunning?.315f:.215f;
    const float Contact=bGaitRunning?.365f:.53f;
    const float Left=FMath::Frac(GaitPhase+1.f-Touchdown);
    const float Right=FMath::Frac(Left+.5f);
    const FName Foot=Left<Contact && Left<=Right?FName(TEXT("ball_l")):
                     Right<Contact?FName(TEXT("ball_r")):NAME_None;
    USkeletalMeshComponent* BodyMesh=GetMesh();
    FVector Offset=BodyMesh->GetRelativeLocation()-MeshRest;
    if (Foot.IsNone())
    {
        Offset*=FMath::Exp(-15.f*GetWorld()->GetDeltaSeconds());
    }
    else
    {
        const FVector Toe=BodyMesh->GetSocketLocation(Foot);
        if (Foot!=PlantedFoot) FootAnchor=Toe;
        Offset+=GetActorTransform().InverseTransformVectorNoScale(FootAnchor-Toe);
        Offset.Z=0.f;
        Offset=Offset.GetClampedToMaxSize(18.f);
    }
    PlantedFoot=Foot;
    BodyMesh->SetRelativeLocation(MeshRest+Offset);
}
FVector AHomeHuntMonster::PlanPoint(float X,float Y,float Z) {return DrawPoint(X,Y,Z);}
int32 AHomeHuntMonster::RoomZoneAt(const FVector& Location)
{
    return ZoneAt(Location);
}
FVector AHomeHuntMonster::RoomCenterAt(const FVector& Location)
{
    const int32 Room=ZoneAt(Location);
    for (const FZone& Zone:Zones)
    {
        if (Zone.Id==Room)
            return (DrawPoint(Zone.L,Zone.T,Location.Z)+DrawPoint(Zone.R,Zone.B,Location.Z))*.5;
    }
    return Location;
}
void AHomeHuntMonster::SetUpTarget(APawn* Player,bool bCinematic)
{
    Target=Player; bFullIntro=bCinematic; bTargetLocked=false;
    // The final corridor's return barrier applies to the player alone.
    if(AHomeAdventureDirector* Adventure=AHomeAdventureDirector::Find(this))
        GetCapsuleComponent()->IgnoreActorWhenMoving(Adventure,true);
    FHitResult Hit;
    const FVector Here=GetActorLocation();
    const FVector Up(0,0,1);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HomeGround),false,this);
    Params.AddIgnoredActor(Player);
    if (GetWorld()->LineTraceSingleByChannel(Hit,Here+Up*115.,Here-Up*400.,ECC_Pawn,Params)) FloorZ=Hit.ImpactPoint.Z;
    else FloorZ=Player->GetActorLocation().Z-Player->GetSimpleCollisionHalfHeight();
    SetActorLocation(FVector(Here.X,Here.Y,FloorZ+GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+1.5));
    const FVector Dir=bCinematic?(Player->GetActorLocation()-Here).GetSafeNormal2D():GetActorForwardVector();
    if (bCinematic && !Dir.IsZero()) SetActorRotation(Dir.Rotation());
    for (FName Id:{FName(TEXT("BedDoor")),FName(TEXT("LivingDoor")),FName(TEXT("BedLock")),FName(TEXT("StoreLock")),FName(TEXT("PowerDoor")),FName(TEXT("EscapeDoor"))})
    {
        FDoor D; D.Id=Id; D.Leaf=Linked(Player,Field(TEXT("DoorLeaf"),Id));
        D.OtherLeaf=Linked(Player,Field(TEXT("DoorLeafOther"),Id));
        D.Hinge=Linked(Player,Field(TEXT("Hinge"),Id)); D.Other=Linked(Player,Field(TEXT("Other"),Id));
        D.Passage=Linked(Player,Field(TEXT("Doorway"),Id));
        if (!D.Leaf.IsValid() || !D.Hinge.IsValid() || !D.Passage.IsValid()) continue;
        D.Mid=D.Passage->GetActorLocation();
        D.Normal=D.Passage->GetActorRightVector().GetSafeNormal2D();
        Doors.Add(D);
    }
    GetMesh()->SetRelativeLocation(MeshRest);
}
void AHomeHuntMonster::StartEmergence(APawn* Player,bool bCinematic)
{
    if (!Player||State!=EHomeMonsterState::Dormant) return;
    SetUpTarget(Player,bCinematic);
    NextDebrisCue=0;
    PlayEmergenceStage(EmergeAnim,EmergeRate,0.f);
    GetMesh()->TickAnimation(0.f,false); GetMesh()->RefreshBoneTransforms();
    SetActorHiddenInGame(false);
    SetState(EHomeMonsterState::Emerging);
    PlayEmergenceCall();
    NextRoar=GetWorld()->GetTimeSeconds()+(EmergenceSound?EmergenceSound->GetDuration():0.f);
}
bool AHomeHuntMonster::AllowedDoor(const FDoor& Door) const
{
    APawn* P=Target.Get();
    if (Door.Id==TEXT("BedLock")) return AHomeHuntDirector::CanEnterSecondBedroom(this) || Flag(P,TEXT("OpenBedLock"));
    if (Door.Id==TEXT("StoreLock")) return Flag(P,TEXT("StoreUnlocked"))||Flag(P,TEXT("OpenStoreLock"));
    if (Door.Id==TEXT("PowerDoor")) return Flag(P,TEXT("PowerOn"));
    return Door.Id!=TEXT("EscapeDoor");
}
bool AHomeHuntMonster::DoorSeparatesPlayer(const FDoor& Door) const
{
    if (AfterDoor!=EHomeMonsterState::Chasing || !Target.IsValid() || Flag(Target.Get(),TEXT("InHiding"))) return false;
    const int32 SideA=DoorSpaceAt(Door.Mid+Door.Normal*75.f);
    const int32 SideB=DoorSpaceAt(Door.Mid-Door.Normal*75.f);
    const int32 Hunter=DoorSpaceAt(GetActorLocation()), Player=DoorSpaceAt(Target->GetActorLocation());
    return SideA && SideB && SideA!=SideB &&
        ((Hunter==SideA && Player==SideB) || (Hunter==SideB && Player==SideA));
}
FCollisionQueryParams AHomeHuntMonster::Query(bool bIgnoreBreakableClosedDoors) const
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HomeHuntRoute),false,this);
    Params.AddIgnoredActors(GetCapsuleComponent()->GetMoveIgnoreActors());
    Params.AddIgnoredActor(Target.Get());
    if (bIgnoreBreakableClosedDoors)
        for (const FDoor& D:Doors) if (AllowedDoor(D) && !Flag(Target.Get(),Field(TEXT("Open"),D.Id)))
        {
            Params.AddIgnoredActor(D.Leaf.Get());
            if (D.OtherLeaf.IsValid()) Params.AddIgnoredActor(D.OtherLeaf.Get());
        }
    return Params;
}
bool AHomeHuntMonster::ClearSegment(const FVector& A,const FVector& B,bool bIgnoreDoors) const
{
    const double CenterZ=GetActorLocation().Z;
    const FVector From(A.X,A.Y,CenterZ),To(B.X,B.Y,CenterZ);
    const UCapsuleComponent* Capsule=GetCapsuleComponent();
    const FCollisionShape Shape=Capsule->GetCollisionShape();
    const auto Channel=Capsule->GetCollisionObjectType();
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    const auto Params=Query(bIgnoreDoors);
    if (From.Equals(To,UE_KINDA_SMALL_NUMBER))
        return ZoneAt(From)!=0 && !GetWorld()->OverlapBlockingTestByChannel(From,FQuat::Identity,Channel,Shape,Params,Responses);
    if (GetWorld()->SweepTestByChannel(From,To,FQuat::Identity,Channel,Shape,Params,Responses)) return false;
    const int32 Samples=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(A,B)/65.));
    for(int32 I=1;I<=Samples;++I) if (ZoneAt(FMath::Lerp(A,B,double(I)/Samples))==0) return false;
    return true;
}
bool AHomeHuntMonster::BuildRoute(FVector Goal)
{
    Path.Reset(); PathGoal=Goal; NextPath=GetWorld()->GetTimeSeconds()+.55f;
    const FVector Start=GetActorLocation(); Goal.Z=Start.Z;
    if (ClearSegment(Start,Goal,true)) { Path.Add(Goal); return true; }
    const auto Params=Query(true);
    const UCapsuleComponent* Capsule=GetCapsuleComponent();
    const auto Shape=Capsule->GetCollisionShape();
    const auto Channel=Capsule->GetCollisionObjectType();
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    auto Grid=[](const FVector& P){return FIntPoint(FMath::RoundToInt((P.X*C+P.Y*S)/Cell),FMath::RoundToInt((-P.X*S+P.Y*C)/Cell));};
    auto World=[&](FIntPoint P){return FVector((C*P.X-S*P.Y)*Cell,(S*P.X+C*P.Y)*Cell,Start.Z);};
    TMap<FIntPoint,bool> Free;
    auto IsFree=[&](FIntPoint N)
    {
        if (const bool* Known=Free.Find(N)) return *Known;
        const FVector P=World(N);
        const bool OK=ZoneAt(P)!=0 && !GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,Channel,Shape,Params,Responses);
        Free.Add(N,OK); return OK;
    };
    auto Nearest=[&](const FVector& Where,bool bConnectStart,FIntPoint& Best)
    {
        const FIntPoint Mid=Grid(Where); float Dist=MAX_flt;
        const int32 Zone=ZoneAt(Where);
        for(int32 R=0;R<5 && Dist==MAX_flt;++R)
            for(int32 X=-R;X<=R;++X) for(int32 Y=-R;Y<=R;++Y)
            {
                if (FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=R) continue;
                const FIntPoint N=Mid+FIntPoint(X,Y); const FVector P=World(N);
                if ((Zone && ZoneAt(P)!=Zone) || !IsFree(N)) continue;
                if (bConnectStart && GetWorld()->SweepTestByChannel(Where,P,FQuat::Identity,Channel,Shape,Params,Responses)) continue;
                const float D=FVector::DistSquared2D(P,Where); if (D<Dist){Dist=D;Best=N;}
            }
        return Dist<MAX_flt;
    };
    FIntPoint First,Last;
    if(!Nearest(Start,true,First)||!Nearest(Goal,false,Last))return false;
    auto Heuristic=[&](FIntPoint N){ int32 X=FMath::Abs(N.X-Last.X),Y=FMath::Abs(N.Y-Last.Y);return FMath::Max(X,Y)+.414214f*FMath::Min(X,Y);};
    struct FNode{FIntPoint Pt;float G,F;};
    auto Order=[](const FNode& A,const FNode& B){return A.F<B.F;};
    TArray<FNode> Queue; TMap<FIntPoint,float> Costs; TMap<FIntPoint,FIntPoint> Previous;
    Queue.HeapPush({First,0.f,Heuristic(First)},Order); Costs.Add(First,0.f);
    static const FIntPoint Steps[]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{-1,-1},{1,-1}};
    while(!Queue.IsEmpty())
    {
        FNode Current; Queue.HeapPop(Current,Order,EAllowShrinking::No);
        if (Current.G>Costs[Current.Pt]+.001f) continue;
        if (Current.Pt==Last)
        {
            TArray<FIntPoint> Reverse;
            for (FIntPoint N=Last;N!=First;N=Previous[N]) Reverse.Add(N);
            if (!Start.Equals(World(First),UE_KINDA_SMALL_NUMBER)) Path.Add(World(First));
            for (int32 I=Reverse.Num()-1;I>=0;--I) Path.Add(World(Reverse[I]));
            if (ClearSegment(World(Last),Goal,true)) Path.Add(Goal);
            return !Path.IsEmpty();
        }
        const FVector From=World(Current.Pt);
        for (const auto& Step:Steps)
        {
            const FIntPoint N=Current.Pt+Step;
            if (!IsFree(N)) continue;
            const bool Diag=Step.X!=0 && Step.Y!=0;
            if (Diag && (!IsFree(Current.Pt+FIntPoint(Step.X,0))||!IsFree(Current.Pt+FIntPoint(0,Step.Y)))) continue;
            const float G=Current.G+(Diag?1.414214f:1.f);
            const float* Old=Costs.Find(N); if (Old && G>=*Old) continue;
            // Two clear grid points can still clip a jamb on the diagonal between them.
            if (GetWorld()->SweepTestByChannel(From,World(N),FQuat::Identity,Channel,Shape,Params,Responses)) continue;
            Costs.Add(N,G); Previous.Add(N,Current.Pt); Queue.HeapPush({N,G,G+Heuristic(N)},Order);
        }
    }
    return false;
}
void AHomeHuntMonster::Face(const FVector& P,float Delta)
{
    const FVector Dir=(P-GetActorLocation()).GetSafeNormal2D();
    if (!Dir.IsZero()) SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(),Dir.Rotation(),Delta,400.f));
}
bool AHomeHuntMonster::WalkTo(const FVector& Goal,float Speed,float Delta,float Tolerance)
{
    FVector Here=GetActorLocation();
    if (FVector::Dist2D(Here,Goal)<=Tolerance) return true;
    if (GetWorld()->GetTimeSeconds()>=NextPath && (Path.IsEmpty()||FVector::Dist2D(Goal,PathGoal)>42.f)) BuildRoute(Goal);
    if (Path.IsEmpty()) return false;
    if(Path.Num()>1)
    {
        for (int32 I=FMath::Min(10,Path.Num()-1);I>0;--I)
            if(ClearSegment(Here,Path[I],true)) { Path.RemoveAt(0,I,EAllowShrinking::No);break; }
    }
    const FVector Way=Path[0]; const FVector Dir=(Way-Here).GetSafeNormal2D();
    const float Distance=FVector::Dist2D(Here,Way);
    const float PreviousYaw=GetActorRotation().Yaw;
    Face(Way,Delta);
    const float Turn=FMath::FindDeltaAngleDegrees(PreviousYaw,GetActorRotation().Yaw);
    FHitResult Ahead;
    const UCapsuleComponent* Capsule=GetCapsuleComponent();
    GetWorld()->SweepSingleByChannel(Ahead,Here,Here+Dir*FMath::Min(64.f,Distance+6.f),FQuat::Identity,
        Capsule->GetCollisionObjectType(),Capsule->GetCollisionShape(),Query(false),
        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()));
    if (Ahead.bBlockingHit)
    {
        for(int32 I=0;I<Doors.Num();++I)
        {
            FDoor& D=Doors[I];
            if (!AllowedDoor(D)||(D.Leaf.Get()!=Ahead.GetActor()&&D.OtherLeaf.Get()!=Ahead.GetActor())) continue;
            if (!Flag(Target.Get(),Field(TEXT("Open"),D.Id)))
            {
                HitDoor=I; Knocks=0; DoorRest=D.Hinge->GetActorRotation();
                if (D.Other.IsValid()) OtherRest=D.Other->GetActorRotation();
                AfterDoor=State;
                bKnockBeforeBash=DoorSeparatesPlayer(D);
                UE_LOG(LogHomeInvestigation,Verbose,TEXT("door=%s mode=%s state=%d"),*D.Id.ToString(),
                    bKnockBeforeBash?TEXT("knock_twice"):TEXT("direct"),int32(AfterDoor));
                SetState(EHomeMonsterState::DoorBash); UpdateDoor(0.f);
                return false;
            }
            // A swung leaf is ordinary geometry. The movement sweep and path
            // planner can steer around it even if it touches the look-ahead probe.
            break;
        }
    }
    FHitResult Hit;
    const float Alignment=FMath::Clamp(FVector::DotProduct(GetActorForwardVector(),Dir),0.,1.);
    AddActorWorldOffset(Dir*FMath::Min(Speed*Delta*Alignment*Alignment,Distance),true,&Hit);
    const float Step=FVector::Dist2D(Here,GetActorLocation());
    if (Step>KINDA_SMALL_NUMBER || FMath::Abs(Turn)>.05f) AdvanceGait(Step,Turn);
    // Finish a bend at its swept waypoint. Discarding it several cm early can
    // place an otherwise valid next segment through the corner of a doorframe.
    if(FVector::DistSquared2D(GetActorLocation(),Way)<.01f) Path.RemoveAt(0,1,EAllowShrinking::No);
    else if(Hit.bBlockingHit && Step<1.f && GetWorld()->GetTimeSeconds()>=NextPath) BuildRoute(Goal);
    return FVector::Dist2D(GetActorLocation(),Goal)<=Tolerance;
}

void AHomeHuntMonster::RestoreDoor()
{
    if (!Doors.IsValidIndex(HitDoor)) return;
    const FDoor& D=Doors[HitDoor];
    if (!Flag(Target.Get(),Field(TEXT("Open"),D.Id)))
    {
        if(D.Hinge.IsValid()) D.Hinge->SetActorRotation(DoorRest);
        if(D.Other.IsValid()) D.Other->SetActorRotation(OtherRest);
    }
}
void AHomeHuntMonster::UpdateDoor(float Delta)
{
    if(!Doors.IsValidIndex(HitDoor)||!Target.IsValid()) return;
    FDoor& D=Doors[HitDoor];
    Face(D.Mid,Delta);
    if (Flag(Target.Get(),Field(TEXT("Open"),D.Id)))
    {
        HitDoor=INDEX_NONE; Path.Reset();NextPath=0.f;SetState(AfterDoor); PlayMovementLoop(); return;
    }
    const float Beats[]={0.f,.83f,1.72f};
    if (bKnockBeforeBash && !DoorSeparatesPlayer(D)) bKnockBeforeBash=false;
    if (bKnockBeforeBash && Knocks<2 && StateTime>=Beats[Knocks])
    {
        ++Knocks; PlayClip(DoorBashAnim?DoorBashAnim:ClawAnim,false,1.15f);
        Emit(DoorKnockSound,.95f,D.Mid);
    }
    if (!bKnockBeforeBash && Knocks==0)
    {
        PlayClip(DoorBashAnim?DoorBashAnim:ClawAnim,false,1.6f);
        ++Knocks;
    }
    if (StateTime>=(bKnockBeforeBash?Beats[2]:.18f))
    {
        RestoreDoor();
        const double Signed=FVector::DotProduct(GetActorLocation()-D.Mid,D.Normal);
        // Both horizontal and vertical aperture normals are the yawed hinge's local +Y.
        double Swing=Signed<0.?1.:-1.;
        // Bedroom one's right hinge is handled by the original SwingDoorBedDoor graph.
        Number(Target.Get(),Field(TEXT("Swing"),D.Id),Swing);
        Number(Target.Get(),Field(TEXT("ClearSeconds"),D.Id),0.);
        Number(Target.Get(),Field(TEXT("Alpha"),D.Id),62.);
        SetFlag(Target.Get(),Field(TEXT("Open"),D.Id),true);
        Emit(DoorBreakSound,1.1f,D.Mid);
        HitDoor=INDEX_NONE; Path.Reset();NextPath=0.f;SetState(AfterDoor); PlayMovementLoop();
        return;
    }
    if (!bKnockBeforeBash) return;
    const float T=StateTime-Beats[FMath::Clamp(Knocks-1,0,1)];
    const double Rattle=FMath::Sin(T*52.)*FMath::Exp(-T*13.)*6.;
    if (D.Hinge.IsValid()) D.Hinge->SetActorRotation(DoorRest+FRotator(0,Rattle,0));
    if (D.Other.IsValid()) D.Other->SetActorRotation(OtherRest-FRotator(0,Rattle,0));
}
bool AHomeHuntMonster::CanSeeTarget(bool bWitnessingCloset) const
{
    if (!Target.IsValid()||Flag(Target.Get(),TEXT("InHiding"))) return false;
    const FVector Delta=Target->GetActorLocation()-GetActorLocation();
    if (Delta.SizeSquared2D()>FMath::Square(2450.f))return false;
    const double Facing=GetActorForwardVector().Dot(Delta.GetSafeNormal2D());
    if (bWitnessingCloset ? Facing<0. : Delta.SizeSquared2D()>FMath::Square(135.f) && Facing<-.1) return false;
    const FVector Eyes=GetActorLocation()+FVector(0,0,38);
    const FVector Player=Target->GetActorLocation();
    const auto Params=Query(false);
    if (!GetWorld()->LineTraceTestByChannel(Eyes,Player+FVector(0,0,32),ECC_Pawn,Params)) return true;
    return bWitnessingCloset && !GetWorld()->LineTraceTestByChannel(Eyes,Player+FVector(0,0,58),ECC_Pawn,Params);
}
bool AHomeHuntMonster::OnPlayersScreen() const
{
    if (!Target.IsValid())return false;
    APlayerController* PC=Cast<APlayerController>(Target->GetController());
    if(!PC)return false;
    int32 W=0,H=0;PC->GetViewportSize(W,H);
    const FVector Here=GetActorLocation();
    bool InView=W==0||H==0;
    for(float Z:{-75.f,0.f,88.f})
    {
        FVector2D Screen;
        if(PC->ProjectWorldLocationToScreen(Here+FVector(0,0,Z),Screen) && Screen.X>=-30 && Screen.Y>=-30 && Screen.X<W+30 && Screen.Y<H+30)
        {InView=true;break;}
    }
    if(!InView)return false;
    const int32 Zone=ZoneAt(Here),Visibility=Mask(Target.Get());
    if (Zone==0||Visibility==0)return true;
    if ((Visibility & (1<<(Zone-1)))!=0) return true;
    // A closed private room is black. Through an open aperture the player still
    // sees a short slice of the opposite room, including the kitchen arch.
    for(const FDoor& D:Doors)
        if(Flag(Target.Get(),Field(TEXT("Open"),D.Id)) && FVector::DistSquared2D(Here,D.Mid)<FMath::Square(215.f)) return true;
    if((Zone==6||Zone==7) && FVector::DistSquared2D(Here,DrawPoint(866,286,0))<FMath::Square(235.f)) return true;
    return false;
}
void AHomeHuntMonster::BeginChase(bool bRequiresSight)
{
    if(!Target.IsValid()||State==EHomeMonsterState::Holding||State==EHomeMonsterState::Released||State==EHomeMonsterState::Departed)return;
    if(State==EHomeMonsterState::DoorBash){RestoreDoor();HitDoor=INDEX_NONE;}
    Path.Reset();NextPath=0.f;
    if ((bRequiresSight || (!bFullIntro && !bTargetLocked)) && !CanSeeTarget())
    {
        bTargetLocked=false;
        SetState(EHomeMonsterState::WaitingForSight); PlayClip(IdleAnim,true);return;
    }
    bTargetLocked=true;
    SetState(EHomeMonsterState::Chasing); PlayMovementLoop();
    Vocalize();
}
void AHomeHuntMonster::StartSearch(FVector LastSeen)
{
    // A wardrobe-enter event is only meaningful if this monster was actually
    // tracking the player. Never restart an existing search for an unseen re-entry.
    const bool ChasingAtDoor=State==EHomeMonsterState::DoorBash && AfterDoor==EHomeMonsterState::Chasing;
    if(!bTargetLocked || !Flag(Target.Get(),TEXT("InHiding")) || (State!=EHomeMonsterState::Chasing && !ChasingAtDoor))return;
    bTargetLocked=false;
    if(ChasingAtDoor)
    {
        RestoreDoor();HitDoor=INDEX_NONE;
    }
    HidingSpot=LastSeen; HidingSpot.Z=GetActorLocation().Z;
    SearchZone=ZoneAt(HidingSpot);
    FurnitureHits=0; CurrentSearchProp.Reset(); SearchProps.Reset();
    SearchTime=0.f;ClawRemaining=0.f;Path.Reset();NextPath=0.f;
    TArray<AActor*> Props;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("HuntSearchProp"),Props);
    for (AActor* Prop:Props)
    {
        if (!Prop || Prop->ActorHasTag(TEXT("HomeWardrobeMesh"))) continue;
        FVector Center,Extent;
        Prop->GetActorBounds(false,Center,Extent);
        if (ZoneAt(Center)==SearchZone) SearchProps.Add(Prop);
    }
    SetState(EHomeMonsterState::ToHidingPlace); PlayMovementLoop();
}
void AHomeHuntMonster::ResumeHuntAfterHiding()
{
    if ((State==EHomeMonsterState::WaitingForSight||State==EHomeMonsterState::ToHidingPlace||State==EHomeMonsterState::Searching||
         State==EHomeMonsterState::Leaving||(State==EHomeMonsterState::DoorBash && AfterDoor!=EHomeMonsterState::Chasing)) && CanSeeTarget()) BeginChase(false);
}
bool AHomeHuntMonster::WitnessesEntry() const
{
    if (!Target.IsValid() || bStaged) return false;
    const bool bObserving = State==EHomeMonsterState::WaitingForSight || State==EHomeMonsterState::Chasing || State==EHomeMonsterState::Searching ||
        State==EHomeMonsterState::ToHidingPlace || State==EHomeMonsterState::Leaving || State==EHomeMonsterState::DoorBash;
    return bObserving && ZoneAt(Target->GetActorLocation())==ZoneAt(GetActorLocation()) && CanSeeTarget(true);
}
void AHomeHuntMonster::PursueWardrobe(FVector Approach,FName ClosetId)
{
    if(State==EHomeMonsterState::DoorBash){ RestoreDoor();HitDoor=INDEX_NONE; }
    // Interaction can start an arm's length away. Bring the victim out at the
    // cabinet itself, on the face they entered from and clear of its collision.
    const FString Suffix=ClosetId.ToString().RightChop(4); // HideA ... HideD
    TArray<AActor*> Closets;
    UGameplayStatics::GetAllActorsWithTag(this,FName(*(TEXT("HomeCloset")+Suffix)),Closets);
    const UCapsuleComponent* VictimCapsule=Target.IsValid()?Target->FindComponentByClass<UCapsuleComponent>():nullptr;
    if (!Closets.IsEmpty() && VictimCapsule)
    {
        FVector Center,Extent;
        Closets[0]->GetActorBounds(false,Center,Extent);
        Center.Z=Approach.Z;
        const FVector Away=(Approach-Center).GetSafeNormal2D();
        FHitResult CabinetHit;
        const FCollisionResponseParams Responses(VictimCapsule->GetCollisionResponseToChannels());
        if (GetWorld()->SweepSingleByChannel(CabinetHit,Approach,Center,FQuat::Identity,
            VictimCapsule->GetCollisionObjectType(),VictimCapsule->GetCollisionShape(),Query(false),Responses) &&
            !CabinetHit.bStartPenetrating && CabinetHit.GetActor() &&
            CabinetHit.GetActor()->ActorHasTag(FName(*(TEXT("HomeWardrobe")+Suffix))))
        {
            Approach=FMath::Lerp(Approach,Center,CabinetHit.Time)+Away*2.f;
        }
    }
    HidingSpot=Approach;
    SearchGoal=Approach;SearchTime=0.f;
    Path.Reset();NextPath=0.f;
    SetState(EHomeMonsterState::ExposeWardrobe);
    PlayMovementLoop();
}
bool AHomeHuntMonster::IsApproachingWitnessedWardrobe() const
{
    return State==EHomeMonsterState::ExposeWardrobe ||
           (State==EHomeMonsterState::DoorBash && AfterDoor==EHomeMonsterState::ExposeWardrobe);
}
bool AHomeHuntMonster::TryReachWitnessedWardrobe(float Delta)
{
    const FVector Before=GetActorLocation();
    const bool Direct=SearchGoal.Equals(HidingSpot,1.f);
    const bool bReached=WalkTo(SearchGoal,ChaseSpeed,Delta,Direct?65.f:8.f);
    if(State!=EHomeMonsterState::ExposeWardrobe)return false;
    const FVector Here=GetActorLocation();
    if(bReached && ZoneAt(Here)==ZoneAt(HidingSpot) && FVector::DistSquared2D(Here,HidingSpot)<=FMath::Square(84.f) &&
       !GetWorld()->LineTraceTestByChannel(Here,HidingSpot,ECC_Pawn,Query(false))) return true;
    SearchTime=FVector::Dist2D(Before,Here)>Delta*8.f ? 0.f : SearchTime+Delta;
    if (SearchTime>=1.f)
    {
        // The player's capsule can fit in a narrower space beside a cupboard.
        // Approach from another reachable side, keeping the monster on its physical route.
        SearchTime=0.f;
        const FVector TowardHunter=(Here-HidingSpot).GetSafeNormal2D();
        for(int32 Angle : {0,45,-45,90,-90,135,-135,180})
        {
            FVector Candidate=HidingSpot+TowardHunter.RotateAngleAxis(Angle,FVector::UpVector)*68.f;
            Candidate.Z=Here.Z;
            if(Candidate.Equals(SearchGoal,4.f) || ZoneAt(Candidate)!=ZoneAt(HidingSpot) ||
               GetWorld()->LineTraceTestByChannel(Candidate,HidingSpot,ECC_Pawn,Query(false)))continue;
            if(ClearSegment(Candidate,Candidate,false) && BuildRoute(Candidate) && Path.Last().Equals(Candidate,8.f))
            {
                SearchGoal=Candidate;
                return false;
            }
        }
        SearchGoal=HidingSpot;Path.Reset();NextPath=0.f;
    }
    return false;
}
void AHomeHuntMonster::PrepareRunner(APawn* Player)
{
    if(!Player)return;
    if(State==EHomeMonsterState::Dormant)SetUpTarget(Player,true);
    bStaged=true;
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    SetState(EHomeMonsterState::Approach);
    PlayClip(IdleAnim,true);
}
void AHomeHuntMonster::BeginInPlace(APawn* Player)
{
    if(State==EHomeMonsterState::Dormant)SetUpTarget(Player,true);
    SetActorHiddenInGame(false);SetActorEnableCollision(true);
    bStaged=false;
    BeginChase(false);
}
bool AHomeHuntMonster::StageRush(FVector Goal,float Speed,float Delta)
{
    SetActorHiddenInGame(false);
    const FVector Here=GetActorLocation();
    FVector Dir=(Goal-Here).GetSafeNormal2D();
    const float Dist=FVector::Dist2D(Goal,Here);
    if(Dist<2.f)return true;
    SetActorRotation(Dir.Rotation());
    const float Step=FMath::Min(Dist,Speed*Delta);
    AddActorWorldOffset(Step*Dir,false);
    AdvanceGait(Step,0.f);
    return Dist-Step<2.f;
}
void AHomeHuntMonster::ConfineToLiving()
{
    if(State==EHomeMonsterState::DoorBash){RestoreDoor();HitDoor=INDEX_NONE;}
    SetState(EHomeMonsterState::Confined);
    bTargetLocked=false;
    Path.Reset();NextPath=0.f;
    SearchGoal=DrawPoint(791,383,GetActorLocation().Z);
    if(ZoneAt(GetActorLocation())==6) PlayClip(IdleAnim,true);
    else PlayMovementLoop();
}
void AHomeHuntMonster::FadeSounds(float Duration)
{
    for (const auto& Sound:PlayingSounds) if(Sound.IsValid())Sound->FadeOut(Duration,0.f);
    NextRoar=TNumericLimits<float>::Max();
}
void AHomeHuntMonster::PlayEmergenceCall()
{
    LastVoice=Emit(EmergenceSound,1.f,GetActorLocation());
}
void AHomeHuntMonster::StageStep(float Gain){Footfall(Gain);}
void AHomeHuntMonster::Dissolve(float Remaining)
{
    if(DissolveMIDs.IsEmpty() && EndingMaterials.Num()>0)
    {
        for(int32 I=0; I<GetMesh()->GetNumMaterials();++I)
        {
            if(EndingMaterials.IsValidIndex(I) && EndingMaterials[I])
                DissolveMIDs.Add(GetMesh()->CreateDynamicMaterialInstance(I,EndingMaterials[I]));
        }
    }
    for(UMaterialInstanceDynamic* Mat:DissolveMIDs)if(Mat)Mat->SetScalarParameterValue(TEXT("Visibility"),Remaining);
}
void AHomeHuntMonster::PickSearchTarget()
{
    CurrentSearchProp.Reset();
    ClawRemaining=0.f; SearchTime=0.f; bClawHasHit=false;
    Path.Reset(); NextPath=0.f;
    if (FurnitureHits>=2) { BeginLeaving(); return; }
    const FVector Here=GetActorLocation();
    while(!SearchProps.IsEmpty())
    {
        const int32 Index=FMath::RandHelper(SearchProps.Num());
        AStaticMeshActor* Prop=Cast<AStaticMeshActor>(SearchProps[Index].Get());
        SearchProps.RemoveAtSwap(Index);
        if (!Prop || !Prop->GetStaticMeshComponent()->GetStaticMesh()) continue;
        const UStaticMeshComponent* PropMesh=Prop->GetStaticMeshComponent();
        const FTransform Frame=PropMesh->GetComponentTransform();
        const FBox Art=PropMesh->GetStaticMesh()->GetBoundingBox();
        const FVector Center=Frame.TransformPosition(Art.GetCenter());
        FVector Out=(Here-Center).GetSafeNormal2D();
        if(Out.IsNearlyZero()) Out=GetActorForwardVector();
        for (double Angle : {0.,45.,-45.,90.,-90.,135.,-135.,180.})
        {
            const FVector Dir=Out.RotateAngleAxis(Angle,FVector::UpVector);
            // Measure to the rotated mesh surface. A fixed distance to its pivot can
            // put the claws inside a wide desk or a full stride short of a small chair.
            const FVector Axis=Frame.InverseTransformVector(Dir);
            const FVector Half=Art.GetExtent();
            const double Edge=FMath::Min(FMath::Abs(Axis.X)>UE_SMALL_NUMBER?Half.X/FMath::Abs(Axis.X):DBL_MAX,
                                         FMath::Abs(Axis.Y)>UE_SMALL_NUMBER?Half.Y/FMath::Abs(Axis.Y):DBL_MAX);
            FVector Surface=Center+Dir*Edge;
            for (float Gap : {50.f,68.f})
            {
                FVector Candidate=Surface+Dir*Gap;
                Candidate.Z=Here.Z;
                if (ZoneAt(Candidate)!=SearchZone || !ClearSegment(Candidate,Candidate,false)) continue;
                FHitResult Hit;
                FVector ProbeStart=Candidate; ProbeStart.Z=Surface.Z;
                if (GetWorld()->LineTraceSingleByChannel(Hit,ProbeStart,Surface,ECC_Pawn,Query(false)) &&
                    Hit.GetActor()!=Prop && FVector::Dist2D(Hit.ImpactPoint,Surface)>20.f) continue;
                if (FVector::Dist2D(Candidate,Here)>12.f &&
                    (!BuildRoute(Candidate) || FVector::Dist2D(Path.Last(),Candidate)>12.f)) continue;
                CurrentSearchProp=Prop; FurnitureTarget=Surface; SearchGoal=Candidate;
                UE_LOG(LogHomeInvestigation,Verbose,TEXT("investigate zone=%d target=%s"),SearchZone,*Prop->GetName());
                return;
            }
        }
    }
    BeginLeaving();
}
void AHomeHuntMonster::InvestigateFurniture(float Delta)
{
    if (CanSeeTarget()) { BeginChase(false); return; }
    if (!CurrentSearchProp.IsValid()) { PickSearchTarget(); return; }
    const float ClipSeconds=Length(ClawAnim,1.f);
    if (ClawRemaining>0.f)
    {
        Face(FurnitureTarget,Delta);
        ClawRemaining-=Delta;
        if (!bClawHasHit && ClawRemaining<=ClipSeconds*.55f)
        {
            bClawHasHit=true;
            ++FurnitureHits;
            UHomeAudioSubsystem::BreakObjects(this,FurnitureTarget);
            UE_LOG(LogHomeInvestigation,Verbose,TEXT("strike zone=%d number=%d target=%s"),
                SearchZone,FurnitureHits,*CurrentSearchProp->GetName());
        }
        if (ClawRemaining<=0.f) PickSearchTarget();
        return;
    }
    const FVector Before=GetActorLocation();
    if (!WalkTo(SearchGoal,WalkSpeed,Delta,12.f))
    {
        if (State!=EHomeMonsterState::Searching) return;
        SearchTime=FVector::Dist2D(Before,GetActorLocation())>Delta*4.f ? 0.f : SearchTime+Delta;
        if (SearchTime>2.5f) PickSearchTarget();
        return;
    }
    Face(FurnitureTarget,Delta);
    if (FVector::DotProduct(GetActorForwardVector(),(FurnitureTarget-GetActorLocation()).GetSafeNormal2D())<.97f) return;
    PlayClip(ClawAnim,false);
    ClawRemaining=ClipSeconds;
    UHomeAudioSubsystem::ClawSwing(this,GetActorLocation());
}
void AHomeHuntMonster::BeginLeaving()
{
    UE_LOG(LogHomeInvestigation,Verbose,TEXT("leave zone=%d strikes=%d"),SearchZone,FurnitureHits);
    SetState(EHomeMonsterState::Leaving); PlayMovementLoop(); Path.Reset();NextPath=0.f;
    const double H=GetActorLocation().Z;
    TArray<FVector> Candidates;
    if(SearchZone==1) Candidates.Add(DrawPoint(1090,685,H)); // past the bedroom doorway
    if(SearchZone==7) Candidates.Add(DrawPoint(805,360,H));  // out through the kitchen arch
    if(SearchZone==8) Candidates.Add(DrawPoint(990,485,H));
    if(SearchZone==5) Candidates.Add(DrawPoint(927,563,H));
    Candidates.Append({DrawPoint(927,600,H),DrawPoint(750,430,H),DrawPoint(1080,688,H)});
    for(const FVector& P:Candidates)
    {
        if(ZoneAt(P)==SearchZone)continue;
        if(BuildRoute(P)){SearchGoal=P;return;}
    }
    SearchGoal=DrawPoint(927,600,H);
}
void AHomeHuntMonster::PlayGrab()
{
    if(State==EHomeMonsterState::Holding||State==EHomeMonsterState::Released)return;
    if(State==EHomeMonsterState::DoorBash){RestoreDoor();HitDoor=INDEX_NONE;}
    SetState(EHomeMonsterState::Holding);bBiting=false;bTargetLocked=false;Path.Reset();
    if(Target.IsValid())Face(Target->GetActorLocation(),1.f);
    PlayClip(GrabAnim?GrabAnim:BiteAnim,false);
    PlayCaptureCall();
}
void AHomeHuntMonster::PlayCaptureCall()
{
    for(const auto& Sound : PlayingSounds)
        if(Sound.IsValid()) Sound->Stop();
    PlayingSounds.Reset();
    // The final attack removes the cinematic actor on impact while its roar finishes in the world.
    LastVoice=Emit(CaptureSound,1.f,GetActorLocation(),false,GetWorld());
}
UAudioComponent* AHomeHuntMonster::Emit(USoundBase* Sound,float Volume,FVector Where,bool bTail,const UObject* PlaybackContext)
{
    const auto Clip=UHomeAudioSubsystem::Effect(this,Sound);
    if(!Clip.Sound || Clip.Volume<=0.f || !Target.IsValid())return nullptr;
    const float Dist=FVector::Dist2D(Where,Target->GetActorLocation());
    const float Gain=1.f-FMath::SmoothStep(150.f,2250.f,Dist);
    if(Gain<=.003f)return nullptr;
    UAudioComponent* Audio=UGameplayStatics::SpawnSoundAtLocation(PlaybackContext ? PlaybackContext : this,Clip.Sound,Where,FRotator::ZeroRotator,
        Volume*Gain*Clip.Volume,1.f,0.f,SpatialAudio);
    if(Audio)
    {
        PlayingSounds.RemoveAll([](const TWeakObjectPtr<UAudioComponent>& Previous)
        {
            return !Previous.IsValid() || !Previous->IsPlaying();
        });
        PlayingSounds.Add(Audio);
        if(bTail) Audio->FadeOut(3.3f,0.f);
        UE_LOG(LogHomeHuntAudio,VeryVerbose,TEXT("play state=%d sound=%s gain=%.3f time=%.3f"),
            static_cast<int32>(State),*Sound->GetPathName(),Volume*Gain,GetWorld()->GetTimeSeconds());
    }
    return Audio;
}
void AHomeHuntMonster::Vocalize(bool bTail)
{
    const float Now=GetWorld()->GetTimeSeconds();
    if(LastVoice.IsValid() && LastVoice->IsPlaying() && LastVoice->Sound==EmergenceSound)
    {
        NextRoar=Now+.1f;
        return;
    }
    USoundBase* Chosen=nullptr;
    const bool Chasing=State==EHomeMonsterState::Chasing ||
        (State==EHomeMonsterState::DoorBash && AfterDoor==EHomeMonsterState::Chasing);
    if(Chasing)
        Chosen=SelectSound(ChaseVoices,LastChaseVoice);
    else if(Roars.Num()>=4)
    {
        const int32 First=(State==EHomeMonsterState::Searching||State==EHomeMonsterState::ToHidingPlace||bTail)?2:0;
        LastRoar=(LastRoar==First?First+1:(LastRoar==First+1?First:First+FMath::RandRange(0,1)));
        Chosen=Roars[LastRoar];
    }else Chosen=SelectSound(Roars,LastRoar);
    if(LastVoice.IsValid()) LastVoice->FadeOut(.1f,0.f);
    const float Volume=Chasing?.85f:(bTail?.72f:1.f);
    LastVoice=Emit(Chosen,Volume,GetActorLocation(),bTail);
    if(LastVoice.IsValid() && !bTail)
        LastVoice->AttachToComponent(GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
    const float Duration=Chosen?Chosen->GetDuration():0.f;
    NextRoar=Now+Duration+FMath::FRandRange(1.f,2.5f);
}
void AHomeHuntMonster::Footfall(float Volume,bool bTail)
{
    Emit(SelectSound(Footsteps,LastStep),Volume*FootstepVolumeMultiplier,GetActorLocation(),bTail);
}
void AHomeHuntMonster::Depart()
{
    SetState(EHomeMonsterState::Departed);SetActorHiddenInGame(true);SetActorEnableCollision(false);
    Vocalize(true);Footfall(.73f);NextRoar=.55f;
    OnEscaped.Broadcast();
}
void AHomeHuntMonster::Tick(float Delta)
{
    Super::Tick(Delta);
    if(bStaged)return;
    if(State==EHomeMonsterState::Dormant||!Target.IsValid())return;
    StateTime+=Delta;
    if (bGaitActive) GaitStillSeconds+=Delta;
    const float Now=GetWorld()->GetTimeSeconds();
    if(!IsEmerging() && State!=EHomeMonsterState::Ready && State!=EHomeMonsterState::Departed &&
       State!=EHomeMonsterState::Holding && State!=EHomeMonsterState::Released && Now>=NextRoar)
        Vocalize();
    switch(State)
    {
    case EHomeMonsterState::Emerging:
    case EHomeMonsterState::Standing:
    {
        const bool bEmerging = State == EHomeMonsterState::Emerging;
        const float CrawlingSeconds = FMath::Max(0.f, Length(EmergeAnim,2.f)/EmergeRate - RiseBlendSeconds);
        const float StandingSeconds = FMath::Max(.01f, Length(StandAnim,.9f)/StandRate);
        const float Elapsed = bEmerging ? StateTime : CrawlingSeconds + StateTime;
        const float Progress = Elapsed / (CrawlingSeconds + StandingSeconds);
        constexpr float DebrisMarks[] = {.06f, .48f, .86f};
        if (NextDebrisCue < UE_ARRAY_COUNT(DebrisMarks) && Progress >= DebrisMarks[NextDebrisCue])
        {
            UHomeAudioSubsystem::RisingDebris(this,GetActorLocation(), NextDebrisCue == 0);
            ++NextDebrisCue;
        }
        if (StateTime < (bEmerging ? CrawlingSeconds : StandingSeconds)) break;
        if (bEmerging)
        {
            SetState(EHomeMonsterState::Standing);
            PlayEmergenceStage(StandAnim,StandRate,RiseBlendSeconds);
        }
        else
        {
            SetActorEnableCollision(true);
            SetState(EHomeMonsterState::Ready);
            PlayClip(IdleAnim,true);
        }
        break;
    }
    case EHomeMonsterState::WaitingForSight:
        if(CanSeeTarget())BeginChase(false);
        break;
    case EHomeMonsterState::Chasing:
    {
        if(Flag(Target.Get(),TEXT("InHiding")))
        {
            FVector Last=Target->GetActorLocation();
            auto Read=[&](FName N,double F){auto* P=FindFProperty<FNumericProperty>(Target->GetClass(),N);
                return P?P->GetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Target.Get())):F;};
            Last.X=Read(TEXT("ExitX"),Last.X);Last.Y=Read(TEXT("ExitY"),Last.Y);
            StartSearch(Last);break;
        }
        const FVector P=Target->GetActorLocation();
        if(FVector::DistSquared2D(GetActorLocation(),P)<FMath::Square(77.f) &&
           !GetWorld()->LineTraceTestByChannel(GetActorLocation(),P,ECC_Pawn,Query(false)))
        {
            PlayGrab();OnCaught.Broadcast();break;
        }
        WalkTo(P,ChaseSpeed,Delta,4.f);
        break;
    }
    case EHomeMonsterState::ExposeWardrobe:
        if(TryReachWitnessedWardrobe(Delta))
        {
            // The player can be hidden inside a solid mesh. Complete the paired
            // action at the walkable point where the player entered instead.
            auto* Victim=Cast<ACharacter>(Target.Get());
            if(Victim)
            {
                FVector Exit=HidingSpot;
                Exit.Z=Victim->GetActorLocation().Z;
                Victim->SetActorLocation(Exit,false,nullptr,ETeleportType::TeleportPhysics);
                SetFlag(Victim,TEXT("InHiding"),false);
                Victim->SetActorHiddenInGame(false);
                Victim->SetActorEnableCollision(true);
                Victim->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            }
            PlayGrab();OnCaught.Broadcast();
        }
        break;
    case EHomeMonsterState::Confined:
        if(!OnPlayersScreen())Depart();
        else if(ZoneAt(GetActorLocation())!=6) WalkTo(SearchGoal,WalkSpeed,Delta,38.f);
        else if(bGaitActive) PlayClip(IdleAnim,true);
        else if(ZoneAt(GetActorLocation())!=6)
            WalkTo(DrawPoint(791,383,GetActorLocation().Z),WalkSpeed,Delta,75.f);
        break;
    case EHomeMonsterState::ToHidingPlace:
        if(CanSeeTarget()){BeginChase(false);break;}
        // Walk completely through the frame before turning towards the furniture.
        if(CapsuleFitsInRoom(GetActorLocation(),SearchZone,GetCapsuleComponent()->GetScaledCapsuleRadius()))
        {
            SetState(EHomeMonsterState::Searching);SearchTime=0.f;PickSearchTarget();Vocalize();break;
        }
        WalkTo(HidingSpot,WalkSpeed,Delta,40.f);break;
    case EHomeMonsterState::Searching:
        InvestigateFurniture(Delta);
        break;
    case EHomeMonsterState::Leaving:
        if(CanSeeTarget()){BeginChase(false);break;}
        if(ZoneAt(GetActorLocation())!=SearchZone && !OnPlayersScreen()){Depart();break;}
        if(WalkTo(SearchGoal,WalkSpeed,Delta,32.f) && OnPlayersScreen())
        {
            // Carry on beyond a visible doorway slice if the first waypoint
            // can still be seen from the wardrobe.
            const FVector Far=DrawPoint(SearchZone==7?925:750,SearchZone==7?604:430,GetActorLocation().Z);
            if(FVector::DistSquared2D(Far,SearchGoal)>FMath::Square(65.f)){SearchGoal=Far;Path.Reset();NextPath=0.f;}
        }
        break;
    case EHomeMonsterState::DoorBash:UpdateDoor(Delta);break;
    case EHomeMonsterState::Holding:
    {
        // Contact is detected slightly inside the paired clip's 81 cm root spacing.
        // Adjust only the monster, along the line joining the two bodies. Allow
        // the room's collision to shorten the correction against a wall.
        if(StateTime<=.2f)
        {
            const FVector Offset=GetActorLocation()-Target->GetActorLocation();
            const float Distance=Offset.Size2D();
            const float Correction=FMath::Clamp(81.f-Distance,-80.f*Delta,80.f*Delta);
            if(Distance>1.f)AddActorWorldOffset(Offset.GetSafeNormal2D()*Correction,true);
        }
        const float GrabTime=GrabAnim?Length(GrabAnim,0.f):0.f;
        if(!bBiting && StateTime>=GrabTime)
        {
            bBiting=true;
            if(BiteAnim)PlayClip(BiteAnim,false);
        }
        if(bBiting && StateTime>=GrabTime+Length(BiteAnim,.6f))
        {
            SetState(EHomeMonsterState::Released);
            PlayClip(IdleAnim,true);
            SetActorTickEnabled(false);
        }
        break;
    }
    case EHomeMonsterState::Departed:
        if(StateTime>=3.6f) {Destroy();break;}
        if(StateTime>=NextRoar){Footfall(.72f*(1.f-StateTime/3.6f));NextRoar+=.62f;}
        break;
    default:break;
    }
    if (bGaitActive && GaitStillSeconds>.16f) PlayClip(IdleAnim,true);
}
