#include "HomeHuntDirector.h"
#include "HomeAudio.h"
#include "HomeAdventureDirector.h"
#include "HomeAdventureUI.h"
#include "HomeHuntMonster.h"
#include "HomeHuntScreen.h"
#include "HomeMenu.h"
#include "HomeStoryDirector.h"
#include "SHomeStoryOverlay.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "SceneView.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

namespace
{
bool ReadQuestFlag(UObject* Obj,FName Name)
{
    const auto* P=Obj?FindFProperty<FBoolProperty>(Obj->GetClass(),Name):nullptr;
    return P && P->GetPropertyValue_InContainer(Obj);
}
void WriteQuestFlag(UObject* Obj,FName Name,bool Value)
{
    if (auto* P=Obj?FindFProperty<FBoolProperty>(Obj->GetClass(),Name):nullptr) { P->SetPropertyValue_InContainer(Obj,Value); }
}
double Number(UObject* Obj,FName Name)
{
    if (auto* P=FindFProperty<FNumericProperty>(Obj->GetClass(),Name); P && P->IsFloatingPoint())
        return P->GetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Obj));
    return 0;
}
void SetNumber(UObject* Obj,FName Name,double Value)
{
    if (auto* P=FindFProperty<FNumericProperty>(Obj->GetClass(),Name); P && P->IsFloatingPoint())
        P->SetFloatingPointPropertyValue(P->ContainerPtrToValuePtr<void>(Obj),Value);
}
AActor* Binding(UObject* Obj,FName Name)
{
    auto* P=FindFProperty<FObjectPropertyBase>(Obj->GetClass(),Name);
    return P?Cast<AActor>(P->GetObjectPropertyValue_InContainer(Obj)):nullptr;
}
AHomeHuntDirector* Director(const UObject* Context)
{
    UWorld* World=GEngine?GEngine->GetWorldFromContextObject(Context,EGetWorldErrorMode::ReturnNull):nullptr;
    if (World) { for(TActorIterator<AHomeHuntDirector> It(World);It;++It) return *It; }
    return nullptr;
}
bool IsRetry(UWorld* World)
{
    const AGameModeBase* Mode=World->GetAuthGameMode();
    return Mode && UGameplayStatics::HasOption(Mode->OptionsString,TEXT("HomeHuntRetry"));
}
constexpr float PanTime=1.45f;
constexpr float ReturnTime=.8f;
const TCHAR* const Doors[]={TEXT("BedDoor"),TEXT("LivingDoor"),TEXT("BedLock"),TEXT("StoreLock"),TEXT("PowerDoor"),TEXT("EscapeDoor"),TEXT("KitchenArch")};
const TCHAR* const QuestFlags[]={TEXT("VisitedKitchen"),TEXT("VisitedLiving"),TEXT("KeyTaken"),TEXT("FuseTaken"),TEXT("CarryKey"),TEXT("CarryFuse"),TEXT("PowerOn"),TEXT("StoreUnlocked")};
FName QuestField(const TCHAR* Prefix,const TCHAR* Name){return FName(*(FString(Prefix)+Name));}
}

AHomeHuntDirector::AHomeHuntDirector()
{
    PrimaryActorTick.bCanEverTick=true;
}
void AHomeHuntDirector::BeginPlay()
{
    Super::BeginPlay();
    bRetry=IsRetry(GetWorld()) && GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>()->bAvailable;
    if(!bRetry) GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>()->bAvailable=false;
    if(FlickerLight) Lamp=FlickerLight->FindComponentByClass<ULightComponent>();
    if(Lamp.IsValid()) BaseIntensity=Lamp->Intensity;
    for(TActorIterator<AHomeStoryDirector> It(GetWorld()); It; ++It)
    {
        DialogueStyle=*It;
        break;
    }
    EnsurePlayer();
    if (Player.IsValid()) DeskStart=Player->GetActorTransform();
}
bool AHomeHuntDirector::EnsurePlayer()
{
    if(!Player.IsValid() || !PC.IsValid())
    {
        PC=UGameplayStatics::GetPlayerController(this,0);
        Player=UGameplayStatics::GetPlayerCharacter(this,0);
        if(PC.IsValid() && PC->GetLocalPlayer()) Viewport=PC->GetLocalPlayer()->ViewportClient;
    }
    if(!Player.IsValid() || !PC.IsValid()) return false;
    if(bRetry && !bRestored)
    {
        if (AHomeAdventureDirector::Find(this)) bRestored=true;
        else RestoreCheckpoint();
    }
    return true;
}
void AHomeHuntDirector::SetPhase(EHomeHuntPhase Next)
{
    if(Phase==EHomeHuntPhase::LivingRise && Next!=Phase)SceneLights(false);
    switch(Next)
    {
    case EHomeHuntPhase::Emerging:
    case EHomeHuntPhase::LivingRise: UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::Emergence); break;
    case EHomeHuntPhase::Hunting:
        if (!bFinalEscape || bGoodEscape) UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::Chase);
        break;
    case EHomeHuntPhase::Biting: UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::Capture); break;
    case EHomeHuntPhase::Escaped: UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::HuntGone); break;
    case EHomeHuntPhase::GoodFade: UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::GoodDoor); break;
    case EHomeHuntPhase::BadCurtain: UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::BadZoom); break;
    default: break;
    }
    Phase=Next;
    Time=0;
}
bool AHomeHuntDirector::CanEnterSecondBedroom(const UObject* Context)
{
    if (auto* Adventure=AHomeAdventureDirector::Find(Context)) return Adventure->CanOpenBedroom();
    const auto* D=Director(Context); return D && D->Phase==EHomeHuntPhase::Escaped;
}
void AHomeHuntDirector::ShowHomeHint(const UObject* Context,FText Text)
{
    if(auto* D=Director(Context)) D->Hint(MoveTemp(Text));
}
void AHomeHuntDirector::NotifyBreakerInteraction(const UObject* Context)
{
    if(auto* D=Director(Context); D && D->EnsurePlayer() && D->Phase==EHomeHuntPhase::Waiting)
    {
        D->bInteracted=true;
        if(!AHomeAdventureDirector::Find(Context)) D->CaptureCheckpoint();
    }
}
void AHomeHuntDirector::CaptureCheckpoint()
{
    auto* CP=GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>();
    CP->bAvailable=true;
    CP->Place=Player->GetActorTransform();
    CP->Flags.Empty(); CP->DoorValues.Empty(); CP->PropTransforms.Empty(); CP->PropHidden.Empty();
    for(auto Key:QuestFlags) CP->Flags.Add(Key,ReadQuestFlag(Player.Get(),Key));
    auto SaveProp=[&](FName Key)
    {
        if (AActor* Prop = Binding(Player.Get(), Key))
        {
            CP->PropHidden.Add(Key, Prop->IsHidden());
            const USceneComponent* Root = Prop->GetRootComponent();
            if (Root && Root->Mobility == EComponentMobility::Movable)
                CP->PropTransforms.Add(Key, Prop->GetActorTransform());
        }
    };
    for(auto Key: {TEXT("PowerLamp"),TEXT("KeyModel"),TEXT("SafePivot"),TEXT("FuseIndicator")}) SaveProp(Key);
    for(auto Name:Doors)
    {
        for(auto P:{TEXT("Open"),TEXT("DoorYield")}) {auto Key=QuestField(P,Name); CP->Flags.Add(Key,ReadQuestFlag(Player.Get(),Key));}
        for(auto P:{TEXT("Alpha"),TEXT("Swing"),TEXT("ClearSeconds")}) {auto Key=QuestField(P,Name); CP->DoorValues.Add(Key,Number(Player.Get(),Key));}
        SaveProp(QuestField(TEXT("Hinge"),Name)); SaveProp(QuestField(TEXT("Other"),Name));
    }
}
void AHomeHuntDirector::RestoreCheckpoint()
{
    auto* CP=GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>();
    bRestored=true; bInteracted=true;
    Player->SetActorTransform(CP->Place,false,nullptr,ETeleportType::TeleportPhysics);
    for(const auto& Pair:CP->Flags) WriteQuestFlag(Player.Get(),Pair.Key,Pair.Value);
    for(const auto& Pair:CP->DoorValues) SetNumber(Player.Get(),Pair.Key,Pair.Value);
    for (const auto& Pair : CP->PropHidden)
    {
        if (AActor* Prop = Binding(Player.Get(), Pair.Key))
        {
            const FTransform* SavedTransform = CP->PropTransforms.Find(Pair.Key);
            const USceneComponent* Root = Prop->GetRootComponent();
            if (SavedTransform && Root && Root->Mobility == EComponentMobility::Movable &&
                !Prop->GetActorTransform().Equals(*SavedTransform))
                Prop->SetActorTransform(*SavedTransform);
            Prop->SetActorHiddenInGame(Pair.Value);
        }
    }
    for(auto Name:Doors) for(auto Prefix:{TEXT("DoorLeaf"),TEXT("DoorLeafOther")})
    {
        if(auto* A=Binding(Player.Get(),QuestField(Prefix,Name)))
            if(auto* C=A->FindComponentByClass<UPrimitiveComponent>())
                C->SetCollisionResponseToChannel(ECC_Pawn,ReadQuestFlag(Player.Get(),QuestField(TEXT("DoorYield"),Name))?ECR_Ignore:ECR_Block);
    }
    Player->GetCharacterMovement()->StopMovementImmediately();
}
bool AHomeHuntDirector::Hint(FText Text)
{
    if(!EnsurePlayer() || !Viewport.IsValid() || bLocked || SuppressQuestDialogue() || ReadQuestFlag(Player.Get(),TEXT("bHomeStoryInputLocked")))return false;
    if(!HintWidget)
    {
        SAssignNew(HintWidget,SHomeStoryOverlay);
        HintWidget->SetBlackout(0);
        Viewport->AddViewportWidgetContent(HintWidget.ToSharedRef(),45);
    }
    HintText=MoveTemp(Text); HintTime=0; HintLetters=0;
    UpdateHint(0);
    return true;
}
void AHomeHuntDirector::UpdateHint(float Dt)
{
    if(!HintWidget)return;
    HintTime+=Dt;
    if(HintTime>=5.f){RemoveHint();return;}
    const float Opacity=FMath::SmoothStep(0.f,.22f,HintTime)*(1.f-FMath::SmoothStep(4.65f,5.f,HintTime));
    const FString Full=HintText.ToString();
    const AHomeStoryDirector* Style=DialogueStyle.IsValid()?DialogueStyle.Get():GetDefault<AHomeStoryDirector>();
    const float Interval=FMath::Max(.01f,Style->SecondsPerCharacter);
    const int32 VisibleCount=FMath::Min(Full.Len(),1+FMath::FloorToInt(HintTime/Interval));
    if(VisibleCount>HintLetters && Style->TypingSound)
    {
        UHomeAudioSubsystem::Play2D(this,Style->TypingSound);
    }
    HintLetters=VisibleCount;
    HintWidget->SetDialogue(FText::FromString(Full.Left(VisibleCount)),Opacity,Style->PanelHeight,
        Style->BottomOpacity,Style->TopOpacity,Style->FontSize,Style->SubtitlePosition);
}
void AHomeHuntDirector::RemoveHint()
{
    if(HintWidget && Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(HintWidget.ToSharedRef());
    HintWidget.Reset();
}
void AHomeHuntDirector::SetLocked(bool Locked)
{
    if(bLocked==Locked || !PC.IsValid() || !Player.IsValid())return;
    if (Locked && DialogueStyle.IsValid() && DialogueStyle->Presentation)
        DialogueStyle->Presentation->CloseModal();
    bLocked=Locked;
    WriteQuestFlag(Player.Get(),TEXT("bHomeStoryInputLocked"),Locked);
    PC->FlushPressedKeys(); PC->SetIgnoreMoveInput(Locked); PC->SetIgnoreLookInput(Locked);
    Player->ConsumeMovementInputVector(); Player->GetCharacterMovement()->StopMovementImmediately();
    if(Locked)
    {
        RemoveHint();
        if(AHUD* H=PC->GetHUD(); H && H->bShowHUD){HiddenHUD=H;H->bShowHUD=false;}
    }
    else if(HiddenHUD.IsValid()){HiddenHUD->bShowHUD=true;HiddenHUD.Reset();}
}
void AHomeHuntDirector::StartCamera()
{
    if(!PC->PlayerCameraManager)return;
    StartView=PC->PlayerCameraManager->GetCameraCacheView();
    Camera=GetWorld()->SpawnActor<AHomeHuntCamera>();
    if(Camera){Camera->Shot=StartView;PC->SetViewTarget(Camera);}
}
void AHomeHuntDirector::UpdateCamera(float Pan,float Shake)
{
    if(!Camera)return;
    auto V=StartView;
    V.Location+=Pan*FocusOffset;
    if(Shake>0)
    {
        const double T=GetWorld()->GetTimeSeconds();
        const FVector Right=FRotationMatrix(V.Rotation).GetUnitAxis(EAxis::Y);
        const FVector Up=FRotationMatrix(V.Rotation).GetUnitAxis(EAxis::Z);
        V.Location+=Shake*(Right*(FMath::Sin(T*36)+.43*FMath::Sin(T*57))+Up*(.78*FMath::Cos(T*41)+.35*FMath::Sin(T*71)));
        V.Rotation.Roll+=Shake*.055*FMath::Sin(T*33);
    }
    Camera->Shot=V;
}
void AHomeHuntDirector::ReleaseCamera()
{
    if(Camera)
    {
        if(PC.IsValid() && Player.IsValid())PC->SetViewTarget(Player.Get());
        Camera->Destroy();Camera=nullptr;
    }
}
void AHomeHuntDirector::Flicker(bool Enabled)
{
    if(!Lamp.IsValid() || !IsValid(Lamp->GetOwner()))return;
    if(Enabled)
    {
        if(!bLampModified)
        {
            // Momentarily flash the unpowered hall fixture, then return it to blackout.
            BaseIntensity=Lamp->Intensity;
            bLampWasHidden=Lamp->GetOwner()->IsHidden();
            if(bLampWasHidden)Lamp->GetOwner()->SetActorHiddenInGame(false);
            bLampModified=true;
        }
        const float T=Time;
        const float Pulse=FMath::Sin(T*14.1f)+.5f*FMath::Sin(T*23.f+.8f);
        const float Intensity=BaseIntensity*(Pulse<-.48f?.12f:(Pulse>.86f?1.12f:.69f));
        if(!FMath::IsNearlyEqual(Lamp->Intensity,Intensity))
        {
            Lamp->SetIntensity(Intensity);
            PlayFlickerSound();
        }
    }
    else if(bLampModified)
    {
        Lamp->SetIntensity(BaseIntensity);
        if(bLampWasHidden)Lamp->GetOwner()->SetActorHiddenInGame(true);
        bLampModified=false;
    }
}
void AHomeHuntDirector::PlayFlickerSound()
{
    UHomeAudioSubsystem::Flicker(this);
}
AHomeHuntMonster* AHomeHuntDirector::CreateMonsterAt(FVector Here,bool bConnectHunt)
{
    if(!MonsterClass || !Player.IsValid())return nullptr;
    const FVector LookAt=Player->GetActorLocation();
    FRotator Facing=(LookAt-Here).Rotation(); Facing.Pitch=Facing.Roll=0;
    const AHomeHuntMonster* CDO=MonsterClass.GetDefaultObject();
    FVector Pos=Here+FVector(0,0,CDO->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2);
    FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    auto* NewMonster=GetWorld()->SpawnActor<AHomeHuntMonster>(MonsterClass,Pos,Facing,Params);
    if(bConnectHunt && NewMonster)
    {
        NewMonster->OnCaught.AddDynamic(this,&AHomeHuntDirector::Caught);
        NewMonster->OnEscaped.AddDynamic(this,&AHomeHuntDirector::Escaped);
    }
    return NewMonster;
}
bool AHomeHuntDirector::SpawnMonster()
{
    if(!SpawnPoint)return false;
    Monster=CreateMonsterAt(SpawnPoint->GetActorLocation(),true);
    if(!Monster)return false;
    Monster->StartEmergence(Player.Get(),true);
    return true;
}
void AHomeHuntDirector::StartEncounter()
{
    if(auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->OnCorridorStarted();
    SetLocked(true);
    StartCamera();
    FocusOffset = SpawnPoint->GetActorLocation() - Player->GetActorLocation();
    FocusOffset.Z = 0;
    SetPhase(EHomeHuntPhase::CameraPan);
}
void AHomeHuntDirector::Caught()
{
    if(Phase!=EHomeHuntPhase::Hunting || !Player.IsValid() || ReadQuestFlag(Player.Get(),TEXT("InHiding")) || !Monster)return;
    if(DialogueStyle.IsValid())
    {
        if(DialogueStyle->Presentation) DialogueStyle->Presentation->CloseModal();
        DialogueStyle->AbortPages();
    }
    bWardrobeWitnessed=false; WardrobeId=NAME_None;
    SetLocked(true); WriteQuestFlag(Player.Get(),TEXT("bHomeHuntVictimAnimation"),true);
    auto Facing=(Monster->GetActorLocation()-Player->GetActorLocation()).Rotation(); Facing.Pitch=Facing.Roll=0;
    Player->SetActorRotation(Facing);
    ReleaseCamera();
    StartCamera(); FocusOffset=FVector::ZeroVector;
    GrabDuration=Monster->GrabAnim ? Monster->GrabAnim->GetPlayLength() : 0.f;
    if(PlayerGrabAnim && GrabDuration>0.f)
    {
        Player->GetMesh()->PlayAnimation(PlayerGrabAnim,false);
        Player->GetMesh()->SetPlayRate(PlayerGrabAnim->GetPlayLength()/GrabDuration);
    }
    bPlayingBite=false;
    BiteDuration=PlayerBiteAnim?FMath::Max(.5f,PlayerBiteAnim->GetPlayLength()):1.8f;
    SetPhase(EHomeHuntPhase::Biting); PaintDeath(.35f,0,false);
}
void AHomeHuntDirector::Escaped()
{
    if(Phase==EHomeHuntPhase::Hunting)
    {
        SetPhase(EHomeHuntPhase::Escaped);
        if(!bLivingHunt && !bFinalEscape)
            if (auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->OnHuntEscaped();
    }
}
void AHomeHuntDirector::PaintDeath(float Edge,float Bg,bool Menu)
{
    if(!Viewport.IsValid())return;
    if(!DeathWidget)
    {
        SAssignNew(DeathWidget,SHuntDeathScreen).OnContinue(FOnClicked::CreateWeakLambda(this,[this]()
        {ContinueFromBreaker(); return FReply::Handled();}));
        Viewport->AddViewportWidgetContent(DeathWidget.ToSharedRef(),11000);
    }
    if(!LoadedGrabGhost && Phase==EHomeHuntPhase::Biting)LoadedGrabGhost=GrabGhostImage.LoadSynchronous();
    const float ShakeWeight=Phase==EHomeHuntPhase::Biting?1.f:
        (Phase==EHomeHuntPhase::Falling?FMath::Clamp(1.f-Time/FMath::Max(.01f,FallDuration),0.f,1.f):0.f);
    FVector2f Offset=FVector2f::ZeroVector;
    float Roll=0.f;
    if (LoadedGrabGhost && GrabGhostOpacity>0.f && ShakeWeight>0.f && Camera && Player.IsValid() && PC.IsValid())
    {
        // Project the same point at the victim's depth before and after the actual camera shake.
        // This uses the game's projection, including the orthographic camera and viewport aspect.
        const ULocalPlayer* Local=PC->GetLocalPlayer();
        FSceneViewProjectionData Projection;
        int32 Width=0, Height=0;
        PC->GetViewportSize(Width,Height);
        if (Local && Width>0 && Height>0 && Local->GetProjectionData(Viewport->Viewport,Projection))
        {
            const FVector Forward=StartView.Rotation.Vector();
            const double Depth=FMath::Max(1.,FVector::DotProduct(Player->GetActorLocation()-StartView.Location,Forward));
            const FVector Anchor=StartView.Location+Forward*Depth;
            auto Project=[&](const FMinimalViewInfo& View,FVector2D& Pixel)
            {
                FMatrix ViewMatrix, ProjectionMatrix, ViewProjection;
                UGameplayStatics::CalculateViewProjectionMatricesFromMinimalView(View,Projection.ProjectionMatrix,ViewMatrix,ProjectionMatrix,ViewProjection);
                return FSceneView::ProjectWorldToScreen(Anchor,Projection.GetConstrainedViewRect(),ViewProjection,Pixel);
            };
            FVector2D Rest, Shaken;
            if (Project(StartView,Rest) && Project(Camera->Shot,Shaken))
                Offset=FVector2f((Shaken.X-Rest.X)/Width,(Shaken.Y-Rest.Y)/Height);
        }
        Roll=FMath::DegreesToRadians(float(StartView.Rotation.Roll-Camera->Shot.Rotation.Roll));
    }
    DeathWidget->Update(Edge,Bg,Menu,LoadedGrabGhost,GrabGhostOpacity*ShakeWeight,Offset,Roll);
}
bool AHomeHuntDirector::CanContinueAfterDeath() const
{
    const auto* Adventure=AHomeAdventureDirector::Find(this);
    return Phase==EHomeHuntPhase::Dead && (Adventure?Adventure->HasCheckpoint():GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>()->bAvailable);
}
void AHomeHuntDirector::ContinueFromBreaker()
{
    if(!CanContinueAfterDeath())return;
    PC->SetInputMode(FInputModeGameOnly()); PC->bShowMouseCursor=false;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true,TEXT("HomeHuntRetry"));
}
bool AHomeHuntDirector::CanStartClosetExit() const
{
    if(!Player.IsValid() || !PC.IsValid() || bLocked || !ReadQuestFlag(Player.Get(),TEXT("InHiding"))
       || ReadQuestFlag(Player.Get(),TEXT("bHomeStoryInputLocked")) || GetWorld()->GetTimeSeconds()-WardrobeEnteredAt<1.)
        return false;
    return !(bWardrobeWitnessed && IsValid(Monster) && Monster->IsApproachingWitnessedWardrobe());
}
float AHomeHuntDirector::ClosetExitProgress() const
{
    if(ClosetHoldStartedAt<0. || !CanStartClosetExit() || !PC->IsInputKeyDown(EKeys::LeftMouseButton))return 0.f;
    const double Held=GetWorld()->GetTimeSeconds()-ClosetHoldStartedAt;
    return FMath::Clamp(float(Held)/FMath::Max(.1f,ClosetExitHoldSeconds),0.f,1.f);
}
void AHomeHuntDirector::Tick(float Dt)
{
    Super::Tick(Dt); if(!EnsurePlayer())return;
    // The press that hid the player must never count as a request to leave.
    const bool bLeftDown=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    if(!bLeftDown || !CanStartClosetExit())
        ClosetHoldStartedAt=-1.;
    else if(!bClosetMouseDown)
        ClosetHoldStartedAt=GetWorld()->GetTimeSeconds();
    bClosetMouseDown=bLeftDown;
    Time+=Dt; UpdateHint(Dt);
    switch(Phase)
    {
    case EHomeHuntPhase::Waiting:
    {
        const auto* Adventure=AHomeAdventureDirector::Find(this);
        const bool bArmed=Adventure?Adventure->CanStartCorridor():bInteracted && (bRetry || ReadQuestFlag(Player.Get(),TEXT("VisitedKitchen")));
        if(bArmed && TriggerPoint && SpawnPoint && MonsterClass && !ReadQuestFlag(Player.Get(),TEXT("InHiding")))
        {
            const FVector P=TriggerPoint->GetActorTransform().InverseTransformPositionNoScale(Player->GetActorLocation());
            if(FMath::Abs(P.X)<=TriggerExtent.X && FMath::Abs(P.Y)<=TriggerExtent.Y && FMath::Abs(P.Z)<220.)StartEncounter();
        }
        break;
    }
    case EHomeHuntPhase::CameraPan:
        UpdateCamera(FMath::SmoothStep(0.f,PanTime,Time),0);
        if(Time>=PanTime)
        {
            if(SpawnMonster())SetPhase(EHomeHuntPhase::Emerging);
            else{ReleaseCamera();SetLocked(false);SetPhase(EHomeHuntPhase::Waiting);}
        }
        break;
    case EHomeHuntPhase::Emerging:
        if(Monster)
        {
            Flicker(Monster->IsEmerging());
            UpdateCamera(1,Monster->IsEmerging()?3.2f:0);
            if(Monster->IsReadyToChase())
            {
                Flicker(false);
                PC->SetViewTargetWithBlend(Player.Get(),ReturnTime,VTBlend_Cubic,0,true);
                SetPhase(EHomeHuntPhase::CameraReturn);
                StartCinematicDialogue({FText::FromString(TEXT("串子杀人魔！"))},true);
            }
        }
        break;
    case EHomeHuntPhase::CameraReturn:
        if(Camera && Time>=ReturnTime)ReleaseCamera();
        if (Time>=ReturnTime && (!DialogueStyle.IsValid() || DialogueStyle->Stage==EHomeDialogueStage::Idle) && Monster)
        {
            SetLocked(false);
            SetPhase(EHomeHuntPhase::Hunting);
            if(auto* Adventure=AHomeAdventureDirector::Find(this)) Adventure->OnHuntChaseStarted();
            Monster->BeginChase(false);
        }
        break;
    case EHomeHuntPhase::Hunting:
    {
        const bool Hiding=ReadQuestFlag(Player.Get(),TEXT("InHiding"));
        if(Monster && Hiding && !bWasHiding)
        {
            const FVector Last(Number(Player.Get(),TEXT("ExitX")),Number(Player.Get(),TEXT("ExitY")),Number(Player.Get(),TEXT("ExitZ")));
            Monster->StartSearch(Last);
        }
        if(Monster && !Hiding && bWasHiding)Monster->ResumeHuntAfterHiding();
        bWasHiding=Hiding; break;
    }
    case EHomeHuntPhase::Biting:
        UpdateCamera(0,8.0f); PaintDeath(.62f+.12f*FMath::Sin(Time*14.f),0,false);
        if(!bPlayingBite && Time>=GrabDuration)
        {
            bPlayingBite=true;
            if(PlayerBiteAnim){Player->GetMesh()->PlayAnimation(PlayerBiteAnim,false);Player->GetMesh()->SetPlayRate(1.f);}
        }
        if(Time>=GrabDuration+BiteDuration)
        {
            if(PlayerDeathAnim) Player->GetMesh()->PlayAnimation(PlayerDeathAnim,false);
            FallDuration=PlayerDeathAnim?FMath::Max(.2f,PlayerDeathAnim->GetPlayLength()):1.2f;
            SetPhase(EHomeHuntPhase::Falling);
        }
        break;
    case EHomeHuntPhase::Falling:
        UpdateCamera(0,3.f*FMath::Max(0.f,1.f-Time/FallDuration)); PaintDeath(.63f,0,false);
        if(Time>=FallDuration)SetPhase(EHomeHuntPhase::RedFade);
        break;
    case EHomeHuntPhase::RedFade:
        PaintDeath(.63f, FMath::SmoothStep(0.f,1.25f,Time),false);
        if(Time>=1.25f)
        {
            SetPhase(EHomeHuntPhase::Dead);
            if(auto* Adventure=AHomeAdventureDirector::Find(this))Adventure->RecordBiteDeath();
            auto* Menus = GetWorld()->GetSubsystem<UHomeMenuSubsystem>();
            if (Menus && Menus->Profile)
            {
                PaintDeath(.6f,1.f,false);
                Menus->Show(EHomeMenuPage::Death);
            }
            else
            {
                PaintDeath(.6f,1.f,true);
                PC->bShowMouseCursor=true;
                FInputModeUIOnly Mode; Mode.SetWidgetToFocus(DeathWidget); PC->SetInputMode(Mode);
            }
        }
        break;
    default: TickAdventureShot(Dt); break;
    }
}
void AHomeHuntDirector::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveHint(); Flicker(false); SceneLights(false); ReleaseCamera(); SetLocked(false);
    if(DeathWidget && Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(DeathWidget.ToSharedRef());
    DeathWidget.Reset();
    Super::EndPlay(Reason);
}
