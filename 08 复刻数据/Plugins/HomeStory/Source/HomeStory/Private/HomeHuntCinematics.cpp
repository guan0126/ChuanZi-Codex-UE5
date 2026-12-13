#include "HomeHuntDirector.h"
#include "HomeAudio.h"
#include "HomeLivingScarePoint.h"
#include "HomeAdventureDirector.h"
#include "HomeAdventureUI.h"
#include "HomeHuntMonster.h"
#include "HomeStoryDirector.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Light.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"

namespace
{
constexpr float GoodFadeSeconds=2.3f;
constexpr float GoodWhiteHold=.38f;
constexpr float DreamRevealSeconds=1.35f;
constexpr float DreamPushSeconds=3.f;
constexpr float FinalBlackHold=.65f;

float BlackFlash(float Time,float Start,float Duration,float Peak)
{
    const float Phase=(Time-Start)/Duration;
    return Peak*FMath::SmoothStep(0.f,.26f,Phase)*(1.f-FMath::SmoothStep(.58f,1.f,Phase));
}

bool LightsPlayerRoom(int32 LampRoom,int32 PlayerRoom)
{
    // The two indoor junctions borrow their wall lamps from the adjoining hall segments.
    switch(PlayerRoom)
    {
    case 11: return LampRoom==11 || LampRoom==2 || LampRoom==3;
    case 12: return LampRoom==12 || LampRoom==3 || LampRoom==4;
    default: return LampRoom==PlayerRoom;
    }
}

AHomeHuntDirector* GetEncounter(const UObject* Context)
{
    auto* World=GEngine?GEngine->GetWorldFromContextObject(Context,EGetWorldErrorMode::ReturnNull):nullptr;
    if(World)for(TActorIterator<AHomeHuntDirector> I(World);I;++I)return *I;
    return nullptr;
}
void MarkCutsceneGait(ACharacter* Player,bool Enabled)
{
    if(auto* P=FindFProperty<FBoolProperty>(Player->GetClass(),TEXT("bHomeHuntVictimAnimation")))
        P->SetPropertyValue_InContainer(Player,Enabled);
}
}

FName AHomeHuntDirector::GetHiddenCloset(const UObject* Context)
{
    const auto* Hunt=GetEncounter(Context);
    return Hunt?Hunt->WardrobeId:NAME_None;
}
void AHomeHuntDirector::BeforeEnterCloset(const UObject* Context,FName ClosetId)
{
    auto* Hunt=GetEncounter(Context);
    if(!Hunt||!Hunt->EnsurePlayer())return;
    Hunt->WardrobeId=ClosetId;
    Hunt->WardrobeEnteredAt=Hunt->GetWorld()->GetTimeSeconds();
    Hunt->ClosetHoldStartedAt=-1.;
    Hunt->bWardrobeWitnessed=Hunt->Phase==EHomeHuntPhase::Hunting && IsValid(Hunt->Monster) && Hunt->Monster->WitnessesEntry();
    if(Hunt->bWardrobeWitnessed) Hunt->Monster->PursueWardrobe(Hunt->Player->GetActorLocation(),ClosetId);
}
bool AHomeHuntDirector::CanExitCloset(const UObject* Context)
{
    const auto* Hunt=GetEncounter(Context);
    return Hunt && Hunt->ClosetExitProgress()>=1.f;
}
bool AHomeHuntDirector::SuppressQuestDialogue() const
{
    if(Phase==EHomeHuntPhase::LivingRise)return true;
    return Phase==EHomeHuntPhase::Hunting && IsValid(Monster) &&
           Monster->State!=EHomeMonsterState::Departed && Monster->State!=EHomeMonsterState::Confined;
}
FVector AHomeHuntDirector::Marker(FName Tag,FVector Fallback) const
{
    TArray<AActor*> Found;
    UGameplayStatics::GetAllActorsWithTag(this,Tag,Found);
    return Found.IsEmpty()?Fallback:Found[0]->GetActorLocation();
}
void AHomeHuntDirector::PrepareKitchenScare()
{
    if(!EnsurePlayer() || IsValid(ScareMonster) || Phase!=EHomeHuntPhase::Waiting)return;
    FVector Ground=Marker(TEXT("HomeLivingSpawn"),AHomeHuntMonster::PlanPoint(791,383,1));
    for(TActorIterator<AHomeLivingScarePoint> It(GetWorld());It;++It)
    {
        Ground=It->GetActorLocation();KitchenRushSpeed=FMath::Max(1.f,It->RushSpeed);
        break;
    }
    ScareMonster=CreateMonsterAt(Ground,false);
    if(ScareMonster)ScareMonster->PrepareRunner(Player.Get());
}
void AHomeHuntDirector::StartKitchenScare()
{
    if(Phase!=EHomeHuntPhase::Waiting || !EnsurePlayer())return;
    PrepareKitchenScare();
    if(!IsValid(ScareMonster))
    {
        if(auto* Adventure=AHomeAdventureDirector::Find(this))Adventure->OnScareFinished();
        return;
    }
    SetLocked(true);
    StartCamera();
    UHomeAudioSubsystem::Play2D(this,KitchenScareSound);
    SetPhase(EHomeHuntPhase::KitchenRush);
}
bool AHomeHuntDirector::StartCinematicDialogue(const TArray<FText>& Pages,bool bAutomatic)
{
    if(!DialogueStyle.IsValid() || DialogueStyle->Stage!=EHomeDialogueStage::Idle)return false;
    // The dialogue takes over the same input guard and HUD in this frame.
    SetLocked(false);
    if(DialogueStyle->PlayPages(Pages,bAutomatic))return true;
    SetLocked(true);
    return false;
}
void AHomeHuntDirector::StartLivingHunt()
{
    if(!EnsurePlayer() || bFinalEscape || Phase==EHomeHuntPhase::LivingRise || Phase==EHomeHuntPhase::Hunting)return;
    TArray<AActor*> SpawnPoints;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("HomeLivingPursuitSpawn"),SpawnPoints);
    if(SpawnPoints.IsEmpty())return;
    const AActor* Spawn=SpawnPoints[0];
    if(IsValid(Monster))Monster->Destroy();
    Monster=CreateMonsterAt(Spawn->GetActorLocation(),true);
    if(!Monster)return;
    bLivingHunt=true;
    Monster->StartEmergence(Player.Get(),true);
    Monster->SetActorRotation(FRotator(0.,Spawn->GetActorRotation().Yaw,0.));
    RemoveHint();
    StartCamera();
    NextLightPulse=0.f;bPulse=false;
    SetPhase(EHomeHuntPhase::LivingRise);
    SceneLights(true);
}
void AHomeHuntDirector::StartFinalEscape(bool bGood)
{
    if(bFinalEscape || !EnsurePlayer())return;
    bFinalEscape=true;bGoodEscape=bGood;bLivingHunt=true;
    ReleaseCamera();
    if(bGood)
    {
        if(!IsValid(Monster) || Monster->State==EHomeMonsterState::Departed)
        {
            // Bring the pursuer from the living room even if its previous hunt ended.
            Monster=CreateMonsterAt(Marker(TEXT("HomeLivingSpawn"),AHomeHuntMonster::PlanPoint(791,383,1)),true);
        }
        if(Monster)Monster->BeginInPlace(Player.Get());
    }
    else if(IsValid(Monster) && Monster->State!=EHomeMonsterState::Departed)
    {
        Monster->ConfineToLiving();
    }
    SetPhase(EHomeHuntPhase::Hunting);
}
void AHomeHuntDirector::StartGoodEnding()
{
    if(!EnsurePlayer() || Phase==EHomeHuntPhase::GoodFade || Phase==EHomeHuntPhase::Ending)return;
    if (auto* Ref = FindFProperty<FObjectPropertyBase>(Player->GetClass(),TEXT("DoorwayEscapeDoor")))
        if (auto* Door = Cast<AActor>(Ref->GetObjectPropertyValue_InContainer(Player.Get())))
            Door->Tags.AddUnique(TEXT("HomeFinalExitHeldOpen"));
    bGoodIllustrationStarted=false;
    SetLocked(true);ReleaseCamera();
    if(IsValid(Monster))
    {
        Monster->FadeSounds(2.f);
        Monster->SetActorEnableCollision(false);
        Monster->SetActorTickEnabled(false);
    }
    SetEndingCover(FLinearColor::White,0.f);
    SetPhase(EHomeHuntPhase::GoodFade);
}
void AHomeHuntDirector::StartBadEnding()
{
    if(!EnsurePlayer() || !bFinalEscape || bGoodEscape || Phase>=EHomeHuntPhase::BadWalk)return;
    if(IsValid(Monster))
    {
        Monster->FadeSounds(1.2f);
        Monster->Destroy();
        Monster=nullptr;
    }
    SetLocked(true);ReleaseCamera();StartCamera();
    const FVector Here=Player->GetActorLocation();
    FVector Door=AHomeHuntMonster::PlanPoint(100,58,Here.Z);
    if(auto* Prop=FindFProperty<FObjectPropertyBase>(Player->GetClass(),TEXT("DoorwayEscapeDoor")))
        if(auto* ExitDoor=Cast<AActor>(Prop->GetObjectPropertyValue_InContainer(Player.Get())))Door=ExitDoor->GetActorLocation();
    Door.Z=Here.Z;
    BadWalkDirection=(Door-Here).GetSafeNormal2D();
    HallDestination=Door-BadWalkDirection*112.f;
    Player->SetActorRotation(BadWalkDirection.Rotation());
    MarkCutsceneGait(Player.Get(),true);
    if(auto* Walk=LoadObject<UAnimSequenceBase>(nullptr,TEXT("/Game/HearthHouse/Motion/A_Walk.A_Walk")))Player->GetMesh()->PlayAnimation(Walk,true);
    const float Half=Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    ScareMonster=CreateMonsterAt(Here-BadWalkDirection*600.-FVector(0,0,Half),false);
    if(ScareMonster)
    {
        ScareMonster->PrepareRunner(Player.Get());
        ScareMonster->PlayEmergenceCall();
    }
    NextHeavyStep=.25f;
    SetPhase(EHomeHuntPhase::BadWalk);
}

void AHomeHuntDirector::EndCinematicMonster()
{
    if(IsValid(ScareMonster))ScareMonster->Destroy();
    ScareMonster=nullptr;
}
void AHomeHuntDirector::SetFade(float From,float To,float Seconds,FLinearColor Color,bool bHold)
{
    if(PC.IsValid() && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(From,To,Seconds,Color,false,bHold);
}
void AHomeHuntDirector::SetEndingCover(FLinearColor Color,float Opacity)
{
    if(DialogueStyle.IsValid() && DialogueStyle->Presentation)
        DialogueStyle->Presentation->SetCinematicCover(Color,Opacity);
    else if(PC.IsValid() && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetManualCameraFade(Opacity,Color,false);
}
void AHomeHuntDirector::CameraAtPlayer(float Zoom,float Shake)
{
    if(!Camera || !Player.IsValid())return;
    FMinimalViewInfo Natural;
    Player->CalcCamera(GetWorld()->GetDeltaSeconds(),Natural);
    const FVector Subject=Player->GetActorLocation()+FVector(0,0,52);
    Natural.Location=FMath::Lerp(Subject,Natural.Location,Zoom);
    Natural.OrthoWidth*=Zoom;
    const FVector Right=FRotationMatrix(Natural.Rotation).GetUnitAxis(EAxis::Y);
    const FVector Up=FRotationMatrix(Natural.Rotation).GetUnitAxis(EAxis::Z);
    const double T=GetWorld()->GetTimeSeconds();
    Natural.Location+=Shake*(Right*FMath::Sin(T*42.)+Up*FMath::Cos(T*49.));
    Natural.Rotation.Roll+=Shake*.07f*FMath::Sin(T*28.);
    Camera->Shot=Natural;
}
void AHomeHuntDirector::SceneLights(bool bFlash)
{
    const int32 Room=bFlash && Player.IsValid()?AHomeHuntMonster::RoomZoneAt(Player->GetActorLocation()):INDEX_NONE;
    const bool bNewPulse=bFlash && Time>=NextLightPulse;
    if(bFlash)
    {
        if(FlickerRoom==INDEX_NONE)
        {
            // Only level light actors participate. In particular the player's lighter
            // and the global bounce light continue to supply their usual ambient fill.
            for(TActorIterator<ALight> It(GetWorld());It;++It)
            {
                auto* Light=Cast<ULocalLightComponent>(It->GetLightComponent());
                if(!Light)continue;
                const int32 LampRoom=AHomeHuntMonster::RoomZoneAt(Light->GetComponentLocation());
                // Bedroom fixtures follow the same pulse, gated by the final view masks after movement.
                if(AHomeAdventureDirector::IsBedroom(LampRoom))continue;
                if(It->ActorHasTag(TEXT("HomeBlackoutLight")) || LampRoom==6 || LampRoom==7)
                    FlickerLights.Add({Light,0});
                else if(LampRoom>0)
                    FlickerLights.Add({Light,LampRoom});
            }
            TArray<AActor*> Fixtures;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("HomeBlackoutGlow"),Fixtures);
            for(AActor* Fixture:Fixtures)FlickerGlow.FindOrAdd(Fixture)=Fixture->IsHidden();
        }
        if(!bNewPulse && Room==FlickerRoom)return;
        if(bNewPulse)
        {
            bPulse=!bPulse;
            NextLightPulse=Time+FMath::FRandRange(.11f,bPulse?.32f:.68f);
        }
    }
    FlickerRoom=Room;
    for(auto& Origin:FlickerLights)
    {
        auto* Light=Origin.Light.Get();if(!Light || !IsValid(Light->GetOwner()))continue;
        if(bFlash && (Origin.Room==0 || LightsPlayerRoom(Origin.Room,Room)))
        {
            if(!Origin.bOverridden)
            {
                Origin.Intensity=Light->Intensity;
                Origin.bVisible=Light->GetVisibleFlag();
                Origin.bHidden=Light->bHiddenInGame;
                Origin.bActorHidden=Light->GetOwner()->IsHidden();
                Origin.bOverridden=true;
            }
            Light->GetOwner()->SetActorHiddenInGame(false);
            Light->SetHiddenInGame(false);
            if(bPulse && Origin.Intensity<=0.f)Light->SetIntensity(1900.f);
            Light->SetVisibility(bPulse);
        }
        else if(Origin.bOverridden)
        {
            Light->SetVisibility(Origin.bVisible);
            Light->SetIntensity(Origin.Intensity);
            Light->SetHiddenInGame(Origin.bHidden);
            Light->GetOwner()->SetActorHiddenInGame(Origin.bActorHidden);
            Origin.bOverridden=false;
        }
    }
    for(const auto& Glow:FlickerGlow)
        if(Glow.Key.IsValid())Glow.Key->SetActorHiddenInGame(bFlash?!bPulse:Glow.Value);
    if(bNewPulse && (!FlickerLights.IsEmpty() || !FlickerGlow.IsEmpty())) PlayFlickerSound();
    if(!bFlash)
    {
        const bool bHadOverride=!FlickerLights.IsEmpty() || !FlickerGlow.IsEmpty();
        FlickerLights.Reset();FlickerGlow.Reset();
        if(bHadOverride)
            if(auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->RefreshRoomLights();
    }
}
void AHomeHuntDirector::TickAdventureShot(float Dt)
{
    const auto DialogueOver=[this](){return !DialogueStyle.IsValid() || DialogueStyle->Stage==EHomeDialogueStage::Idle;};
    switch(Phase)
    {
    case EHomeHuntPhase::KitchenRush:
    {
        CameraAtPlayer(1.f,0.f);
        const FVector Goal=Player->GetActorLocation();
        if(!IsValid(ScareMonster))
        {
            ReleaseCamera();SetLocked(false);SetPhase(EHomeHuntPhase::Waiting);
            if(auto* Adventure=AHomeAdventureDirector::Find(this))Adventure->OnScareFinished();
            break;
        }
        ScareMonster->StageRush(Goal,KitchenRushSpeed,Dt);
        // This staged monster cannot block the player. Test the actual capsule surfaces,
        // including their end caps, without depending on physics overlap notifications.
        const auto* Victim=Player->GetCapsuleComponent();
        const auto* Runner=ScareMonster->GetCapsuleComponent();
        const FVector Between=Victim->GetComponentLocation()-Runner->GetComponentLocation();
        const double Radius=Victim->GetScaledCapsuleRadius()+Runner->GetScaledCapsuleRadius();
        const double SpineHeight=Victim->GetScaledCapsuleHalfHeight()+Runner->GetScaledCapsuleHalfHeight()-Radius;
        const double ExcessZ=FMath::Max(0.,FMath::Abs(Between.Z)-SpineHeight);
        if(Between.SizeSquared2D()+FMath::Square(ExcessZ)<=FMath::Square(Radius))
        {
            SetFade(0.f,1.f,.085f,FLinearColor::White,true);
            SetPhase(EHomeHuntPhase::KitchenFlash);
        }
        break;
    }
    case EHomeHuntPhase::KitchenFlash:
        CameraAtPlayer(1.f,7.f*(1.f-FMath::Min(1.f,Time/.45f)));
        if(Time>=.1f && !bLineStarted)
        {
            bLineStarted=true;EndCinematicMonster();
            SetFade(1.f,0.f,.3f,FLinearColor::White,false);
        }
        if(Time>=.47f)
        {
            ReleaseCamera();SetLocked(false);bLineStarted=false;
            SetPhase(EHomeHuntPhase::KitchenDialogue);
            if(DialogueStyle.IsValid())DialogueStyle->PlayPages({FText::FromString(TEXT("刚才那是什么？"))},false);
        }
        break;
    case EHomeHuntPhase::KitchenDialogue:
        if(DialogueOver())
        {
            SetPhase(EHomeHuntPhase::Waiting);
            if(auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->OnScareFinished();
        }
        break;
    case EHomeHuntPhase::LivingRise:
        if(!IsValid(Monster))
        {
            ReleaseCamera();SetPhase(EHomeHuntPhase::Escaped);break;
        }
        SceneLights(true);CameraAtPlayer(1.f,3.4f);
        if(Monster->IsReadyToChase())
        {
            ReleaseCamera();
            SetPhase(EHomeHuntPhase::Hunting);
            Monster->BeginChase(false);
        }
        break;
    case EHomeHuntPhase::GoodFade:
        if (bGoodIllustrationStarted)
        {
            if (!DialogueStyle.IsValid() || DialogueStyle->Stage == EHomeDialogueStage::Idle)
            {
                SetPhase(EHomeHuntPhase::Ending);
                if (auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->OnEndingFinished(true);
            }
            break;
        }
        if(IsValid(Monster))Monster->Dissolve(1.f-FMath::Clamp(Time/2.f,0.f,1.f));
        SetEndingCover(FLinearColor::White,FMath::SmoothStep(0.f,GoodFadeSeconds,Time));
        if(Time>=GoodFadeSeconds+GoodWhiteHold)
        {
            if(IsValid(Monster))Monster->Destroy();
            if (DialogueStyle.IsValid() && DialogueStyle->PlayGoodIllustration())
            {
                bGoodIllustrationStarted=true;
                SetEndingCover(FLinearColor::White,0.f);
            }
        }
        break;
    case EHomeHuntPhase::BadWalk:
    {
        const FVector Here=Player->GetActorLocation();
        const float Remaining=FVector::Dist2D(Here,HallDestination);
        Player->AddActorWorldOffset((HallDestination-Here).GetSafeNormal2D()*FMath::Min(148.f*Dt,Remaining),true);
        CameraAtPlayer(FMath::Lerp(1.f,.61f,FMath::SmoothStep(0.f,6.f,Time)),0.f);
        if(IsValid(ScareMonster))
        {
            const float Distance=FMath::Max(245.f,620.f-Time*46.f);
            FVector Back=Player->GetActorLocation()-BadWalkDirection*Distance;
            Back.Z+=ScareMonster->GetSimpleCollisionHalfHeight()-Player->GetSimpleCollisionHalfHeight();
            ScareMonster->SetActorLocation(Back,false);
            if(Time>=NextHeavyStep)
            {
                ScareMonster->StageStep(FMath::Min(1.65f,.35f+.20f*Time));
                NextHeavyStep=Time+FMath::Max(.23f,.65f-.055f*Time);
            }
        }
        if(Remaining<4.f || Time>=12.f)
        {
            if(IsValid(ScareMonster))
            {
                // Enter through the edge of the zoomed-in frame, not by popping
                // into existence just behind the player's shoulders.
                FVector2D Screen;
                int32 W,H;PC->GetViewportSize(W,H);
                for(float Distance=280.f;Distance<=2400.f;Distance+=85.f)
                {
                    FVector Back=Player->GetActorLocation()-BadWalkDirection*Distance;
                    Back.Z+=ScareMonster->GetSimpleCollisionHalfHeight()-Player->GetSimpleCollisionHalfHeight();
                    ScareMonster->SetActorLocation(Back,false);
                    if(!PC->ProjectWorldLocationToScreen(Back,Screen) || Screen.X<-75 || Screen.Y<-75 || Screen.X>W+75 || Screen.Y>H+75)break;
                }
            }
            SetPhase(EHomeHuntPhase::BadLunge);
        }
        break;
    }
    case EHomeHuntPhase::BadLunge:
        CameraAtPlayer(.61f,1.3f);
        if(IsValid(ScareMonster))ScareMonster->StageRush(Player->GetActorLocation(),1180.f,Dt);
        if(!IsValid(ScareMonster) || FVector::Dist2D(Player->GetActorLocation(),ScareMonster->GetActorLocation())<75.f)
        {
            if(IsValid(ScareMonster))
            {
                // The one-shot plays at the impact position independently of the actor.
                ScareMonster->PlayCaptureCall();
                EndCinematicMonster();
            }
            SetEndingCover(FLinearColor::Black,1.f);
            SetPhase(EHomeHuntPhase::BadBlackout);
        }
        break;
    case EHomeHuntPhase::BadBlackout:
        if(Time>=8.f)
        {
            TArray<AActor*> Poses;
            UGameplayStatics::GetAllActorsWithTag(this,TEXT("HomeStoryDeskPose"),Poses);
            FTransform Pose=Poses.IsEmpty()?DeskStart:Poses[0]->GetActorTransform();
            Pose.SetScale3D(Player->GetActorScale3D());
            Player->SetActorTransform(Pose,false,nullptr,ETeleportType::TeleportPhysics);
            if(auto* Idle=LoadObject<UAnimSequenceBase>(nullptr,TEXT("/Game/HearthHouse/Motion/A_Idle.A_Idle")))Player->GetMesh()->PlayAnimation(Idle,true);
            CameraAtPlayer(1.f,0.f);
            SetPhase(EHomeHuntPhase::BadWake);
            UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::BadWake);
        }
        break;
    case EHomeHuntPhase::BadWake:
        CameraAtPlayer(1.f,0.f);
        SetEndingCover(FLinearColor::Black,1.f-FMath::SmoothStep(0.f,DreamRevealSeconds,Time));
        if(Time>=DreamRevealSeconds)
        {
            const TArray<FText> DreamPages={FText::FromString(TEXT("..........")),FText::FromString(TEXT("这一切都是梦吗")),
                FText::FromString(TEXT("算，继续去网上开串吧")),FText::FromString(TEXT("这是什么")),FText::FromString(TEXT("串子杀人魔？"))};
            if(StartCinematicDialogue(DreamPages,false))
            {
                DreamMusicPageListener=DialogueStyle->OnScenePage.AddWeakLambda(this,[this,LastPage=DreamPages.Num()-1](int32 Page)
                {
                    if(Page==LastPage) UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::BadLastPage);
                });
                SetPhase(EHomeHuntPhase::BadDream);
            }
        }
        break;
    case EHomeHuntPhase::BadDream:
        CameraAtPlayer(1.f,0.f);
        if(DialogueOver())
        {
            if(DialogueStyle.IsValid()) DialogueStyle->OnScenePage.Remove(DreamMusicPageListener);
            SetLocked(true);
            SetPhase(EHomeHuntPhase::BadCurtain);
        }
        break;
    case EHomeHuntPhase::BadCurtain:
    {
        const float Progress=FMath::Clamp(Time/DreamPushSeconds,0.f,1.f);
        CameraAtPlayer(FMath::Lerp(1.f,.32f,Progress*Progress),0.f);
        const float FirstFlash=BlackFlash(Progress,.5593f,.0889f,.78f);
        const float SecondFlash=BlackFlash(Progress,.7333f,.0815f,.92f);
        const float Blackout=FMath::SmoothStep(.9185f,1.f,Progress);
        SetEndingCover(FLinearColor::Black,FMath::Max3(FirstFlash,SecondFlash,Blackout));
        if(Time>=DreamPushSeconds+FinalBlackHold)
        {
            SetPhase(EHomeHuntPhase::Ending);
            if(auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->OnEndingFinished(false);
        }
        break;
    }
    default:break;
    }
}
