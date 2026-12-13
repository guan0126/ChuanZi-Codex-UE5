#include "HomeAdventureDirector.h"
#include "HomeAudio.h"
#include "HomeAdventureUI.h"
#include "HomeHuntDirector.h"
#include "HomeHuntMonster.h"
#include "HomeStoryDirector.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Font.h"
#include "Engine/Light.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace
{
constexpr int32 Bedroom=1, SouthHall=2, SpineHall=3, Parents=5, Living=6, Kitchen=7, Store=8, ExitHall=9, ExitTurn=10;
constexpr int32 StoreDoorId=4, PowerDoorId=5, BreakerId=9, BottleId=14, ComputerId=15, PadId=16;
constexpr double StoreSwingTravel=165., StoreOpenAngle=174.;
constexpr double KeypadReach=85.;
// The indoor passages and both junctions share a circuit and one lighter setting.
bool IsIndoorHall(int32 Area)
{
    return Area==SouthHall || Area==SpineHall || Area==4 || Area==11 || Area==12;
}
bool IsBlackoutArea(int32 Area)
{
    return Area==Living || Area==Kitchen || IsIndoorHall(Area);
}
double Number(const UObject* Object,FName Name,double Default=0)
{
    const auto* P=Object?FindFProperty<FNumericProperty>(Object->GetClass(),Name):nullptr;
    if (!P) return Default;
    const void* V=P->ContainerPtrToValuePtr<void>(Object);
    return P->IsFloatingPoint()?P->GetFloatingPointPropertyValue(V):P->GetSignedIntPropertyValue(V);
}
void NumberTo(UObject* Obj,FName Name,double Value)
{
    if(auto* P=FindFProperty<FNumericProperty>(Obj->GetClass(),Name))
    {
        void* V=P->ContainerPtrToValuePtr<void>(Obj);
        if(P->IsFloatingPoint()) P->SetFloatingPointPropertyValue(V,Value);
        else P->SetIntPropertyValue(V,static_cast<int64>(Value));
    }
}
bool Flag(const UObject* Obj,FName Name)
{
    const auto* P=Obj?FindFProperty<FBoolProperty>(Obj->GetClass(),Name):nullptr;
    return P && P->GetPropertyValue_InContainer(Obj);
}
void FlagTo(UObject* Obj,FName Name,bool Value)
{
    if(auto* P=FindFProperty<FBoolProperty>(Obj->GetClass(),Name))P->SetPropertyValue_InContainer(Obj,Value);
}
AActor* Ref(UObject* Obj,FName Name)
{
    const auto* P=Obj?FindFProperty<FObjectPropertyBase>(Obj->GetClass(),Name):nullptr;
    return P?Cast<AActor>(P->GetObjectPropertyValue_InContainer(Obj)):nullptr;
}
TArray<FText> Pages(std::initializer_list<const TCHAR*> Text)
{
    TArray<FText> Result;
    for(auto* Line:Text) Result.Add(FText::FromString(Line));
    return Result;
}
}

AHomeAdventureDirector::AHomeAdventureDirector()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}
AHomeAdventureDirector* AHomeAdventureDirector::Find(const UObject* Context)
{
    if (!Context || !Context->GetWorld())return nullptr;
    for(TActorIterator<AHomeAdventureDirector> It(Context->GetWorld());It;++It)return *It;
    return nullptr;
}
FString AHomeAdventureDirector::Slot() const
{
    FString TestSlot;
    if (FParse::Value(FCommandLine::Get(),TEXT("HomeAdventureTestSlot="),TestSlot) && !TestSlot.IsEmpty())
        return TEXT("HomeEscape_Test_")+FPaths::MakeValidFileName(TestSlot);
    return TEXT("HomeEscape_Adventure_v1");
}
bool AHomeAdventureDirector::HasCheckpoint() const
{
    if(!UGameplayStatics::DoesSaveGameExist(Slot(),0))return false;
    const auto* Saved=Cast<UHomeAdventureSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0));
    return Saved && Saved->Version==1 && !Saved->bCompleted;
}
bool AHomeAdventureDirector::WantsResume() const
{
    const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode():nullptr;
    if (Mode && UGameplayStatics::HasOption(Mode->OptionsString,TEXT("HomeNewGame")))return false;
    return HasCheckpoint();
}
bool AHomeAdventureDirector::IsBedroom(int32 Room)
{
    return Room==Bedroom || Room==Parents;
}
void AHomeAdventureDirector::BeginPlay()
{
    Super::BeginPlay();
    for(TActorIterator<AActor> It(GetWorld());It;++It)
    {
        AActor* A=*It;
        if (A->ActorHasTag(TEXT("HomeCodeDisplay")))
        {
            if (auto* Display = A->FindComponentByClass<UTextRenderComponent>())
            {
                if (auto* Face = LoadObject<UFont>(nullptr, TEXT("/Game/HearthHouse/Presentation/F_YaHei_KeypadDisplay.F_YaHei_KeypadDisplay")))
                    Display->SetFont(Face);
            }
        }
        for(FName Id:{FName(TEXT("HomeBottle")),FName(TEXT("HomeDisc")),FName(TEXT("HomeComputer")),FName(TEXT("HomeKeypad")),FName(TEXT("HomeBadTrigger")),FName(TEXT("HomeBreakerPanel"))})
            if(A->ActorHasTag(Id))Points.Add(Id,A);
        const bool InExit=A->ActorHasTag(TEXT("HomeExitLight"))||A->ActorHasTag(TEXT("HomeExitGlow"));
        const auto* Fixture=Cast<ALight>(A);
        const auto* Local=Fixture?Cast<ULocalLightComponent>(Fixture->GetLightComponent()):nullptr;
        const int32 LampRoom=Local ? AHomeHuntMonster::RoomZoneAt(Local->GetComponentLocation()) : 0;
        if(IsBedroom(LampRoom))
        {
            (LampRoom==Bedroom ? BedroomLights : ParentsLights).Add(A);
            OriginalHidden.Add(A,A->IsHidden());
            continue;
        }
        const bool HallLight=IsIndoorHall(LampRoom);
        const bool InRoom=!InExit && (HallLight || A->ActorHasTag(TEXT("HomeBlackoutLight")) || A->ActorHasTag(TEXT("HomeBlackoutGlow")));
        const bool Fill=A->IsA<ADirectionalLight>() || A->IsA<ASkyLight>();
        if(InRoom)RoomLights.Add(A);
        if(InExit)ExitLights.Add(A);
        if(Fill)
        {
            auto* Directional=A->FindComponentByClass<UDirectionalLightComponent>();
            if(Directional && A->ActorHasTag(TEXT("HomeAmbientFill")))
            {
                AmbientFill=Directional;
                PoweredFillIntensity=Directional->Intensity;
            }
            else FillLights.Add(A);
        }
        if(InRoom||InExit||Fill)OriginalHidden.Add(A,A->IsHidden());
    }
    BindGame();
}
void AHomeAdventureDirector::BindGame()
{
    if (bReady)return;
    Player=UGameplayStatics::GetPlayerCharacter(this,0);
    for(TActorIterator<AHomeStoryDirector> It(GetWorld());It;++It){Story=*It;break;}
    for(TActorIterator<AHomeHuntDirector> It(GetWorld());It;++It){Hunt=*It;break;}
    APlayerController* PC=Player?Cast<APlayerController>(Player->GetController()):nullptr;
    if(!PC || !Hunt || !Story || !Story->Presentation)return;
    EnableInput(PC);
    if(InputComponent)
        InputComponent->BindKey(EKeys::E,IE_Pressed,this,&AHomeAdventureDirector::ToggleLighter).bConsumeInput=false;
    UI=Story->Presentation;
    CameraArm=Player->FindComponentByClass<USpringArmComponent>();
    PlayerCamera=Player->FindComponentByClass<UCameraComponent>();
    Story->OnScenePage.AddUObject(this,&AHomeAdventureDirector::Page);
    Story->OnSceneFinished.AddUObject(this,&AHomeAdventureDirector::EndDialogue);
    UI->OnChoice.AddUObject(this,&AHomeAdventureDirector::Choice);
    UI->OnCodeAccepted.AddUObject(this,&AHomeAdventureDirector::CodeAccepted);
    Items={TEXT("Lighter")};
    Flame=NewObject<UPointLightComponent>(Player,TEXT("HomeLighterFlame"));
    Player->AddInstanceComponent(Flame);
    Flame->SetupAttachment(Player->GetMesh(),TEXT("hand_r"));
    Flame->SetMobility(EComponentMobility::Movable);
    Flame->SetRelativeLocation(FVector(0,0,5));
    Flame->SetLightColor(FLinearColor(1.f,.68f,.38f));
    Flame->SetIntensityUnits(ELightUnits::Lumens);
    Flame->SetIntensity(10.f);
    Flame->SetSourceRadius(3.5f);
    Flame->SetCastShadows(true);
    Flame->SetVisibility(false);
    Flame->RegisterComponent();
    // A soft pool centered over the capsule reveals floor edges around and behind the hand.
    LighterGroundLight=NewObject<USpotLightComponent>(Player,TEXT("HomeLighterGroundLight"));
    Player->AddInstanceComponent(LighterGroundLight);
    LighterGroundLight->SetupAttachment(Player->GetRootComponent());
    LighterGroundLight->SetMobility(EComponentMobility::Movable);
    LighterGroundLight->SetRelativeRotation(FRotator(-90,0,0));
    LighterGroundLight->bUseInverseSquaredFalloff=false;
    LighterGroundLight->SetLightFalloffExponent(1.f);
    LighterGroundLight->SetIntensity(3.4f);
    LighterGroundLight->SetLightColor(FLinearColor(1.f,.80f,.60f));
    LighterGroundLight->SetSourceRadius(12.f);
    LighterGroundLight->SetSpecularScale(.12f);
    LighterGroundLight->SetIndirectLightingIntensity(0.f);
    LighterGroundLight->SetCastShadows(true);
    LighterGroundLight->SetVisibility(false);
    SetLighterReach(FMath::Max(1.,Number(Player,TEXT("LighterRadius"),150.)));
    LighterGroundLight->RegisterComponent();
    if(LighterClass)
    {
        FActorSpawnParameters Params;Params.Owner=Player;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        LighterModel=GetWorld()->SpawnActor<AActor>(LighterClass,Player->GetActorTransform(),Params);
        if(LighterModel)
        {
            LighterModel->SetActorEnableCollision(false);
            LighterModel->AttachToComponent(Player->GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("hand_r"));
            LighterModel->SetActorHiddenInGame(true);
        }
    }
    bReady=true;
    UI->SetItems(Items);
    if(WantsResume())RestoreAdventure();
    UpdateBedroomLights();
}
bool AHomeAdventureDirector::CanStartCorridor() const{return Quest==EHomeQuest::FindParents && bScareDone;}
bool AHomeAdventureDirector::CanOpenBedroom() const{return bParents;}
bool AHomeAdventureDirector::CanOpenMap() const
{
    return bReady && Story->Stage==EHomeDialogueStage::Idle && !Flag(Player,TEXT("bHomeStoryInputLocked"))
        && !Flag(Player,TEXT("bHomeHuntVictimAnimation")) && Quest!=EHomeQuest::Opening && Quest!=EHomeQuest::Finale && Quest!=EHomeQuest::Complete;
}
void AHomeAdventureDirector::SetQuest(EHomeQuest Next)
{
    if(Quest==Next)return;
    Quest=Next;
    if(Next==EHomeQuest::KitchenDialogue) UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::Bottle);
    if(Next==EHomeQuest::FindDisc) UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::ParentsRoom);
    UpdateObjective();
}
void AHomeAdventureDirector::UpdateObjective()
{
    FString Text;
    TArray<FVector> Targets;
    auto Mark=[&](AActor* A){if(A)Targets.Add(A->GetActorLocation());};
    switch(Quest)
    {
    case EHomeQuest::Kitchen:
        if(TutorialStep==0)Text=TEXT("用WASD键自由移动，按shift键加速");
        else if(TutorialStep==1)Text=TEXT("按Q打开地图，查看厨房位置");
        else Text=TEXT("前往厨房查看");
        if(TutorialStep>=1)Mark(Points.FindRef(TEXT("HomeBottle")));
        break;
    case EHomeQuest::CheckBreaker:
        Text=TEXT("查看电闸");Mark(Points.FindRef(TEXT("HomeBreakerPanel")));break;
    case EHomeQuest::FindParents:case EHomeQuest::ReturnToParents:
        Text=TEXT("寻找保险丝（可以去父母房间查看一下）");Mark(Ref(Player,TEXT("DoorwayBedLock")));break;
    case EHomeQuest::FindDisc:Mark(Points.FindRef(TEXT("HomeDisc")));break;
    case EHomeQuest::FindFuse:Mark(Ref(Player,TEXT("SafePivot")));break;
    case EHomeQuest::Hide:
        Text=TEXT("找到可躲藏的柜子躲起来");
        for(FName Id:{FName(TEXT("HomeClosetA")),FName(TEXT("HomeClosetB")),FName(TEXT("HomeClosetC")),FName(TEXT("HomeClosetD"))})
        {
            TArray<AActor*> Found;
            UGameplayStatics::GetAllActorsWithTag(this,Id,Found);
            if(!Found.IsEmpty())Mark(Found[0]);
        }
        break;
    case EHomeQuest::UseComputer:case EHomeQuest::ComputerQuestion:case EHomeQuest::Choose:case EHomeQuest::PasswordDialogue:
        Text=TEXT("把光盘放入卧室电脑查看");Mark(Points.FindRef(TEXT("HomeComputer")));break;
    case EHomeQuest::UnlockStore:
        Text=TEXT("开启杂物间的密码门（密码：1-3-2-7）");Mark(Points.FindRef(TEXT("HomeKeypad")));break;
    case EHomeQuest::InstallFuse:case EHomeQuest::OpenExit:
        Text=TEXT("给电闸安装保险丝，然后开启大门离开这");
        Mark(bInstalled ? Ref(Player,TEXT("DoorwayPowerDoor")) : Points.FindRef(TEXT("HomeBreakerPanel")).Get());break;
    default:break;
    }
    const bool bShowMapHint = Quest != EHomeQuest::Kitchen || TutorialStep >= 2;
    UI->SetObjective(Text, Targets, bShowMapHint);
}
void AHomeAdventureDirector::SetFlame(bool On)
{
    bLightOn=On;
    if(Flame)Flame->SetVisibility(On);
    if(LighterGroundLight)LighterGroundLight->SetVisibility(On);
    if(LighterModel)LighterModel->SetActorHiddenInGame(!On||Flag(Player,TEXT("InHiding")));
}
void AHomeAdventureDirector::SetLighterReach(float GroundRadius)
{
    if(FMath::IsNearlyEqual(CurrentGroundRadius,GroundRadius))return;
    CurrentGroundRadius=GroundRadius;
    const float HalfHeight=Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const float Height=2.f*HalfHeight+12.f;
    const float ConeAngle=FMath::RadiansToDegrees(FMath::Atan2(GroundRadius,Height));
    LighterGroundLight->SetRelativeLocation(FVector(0,0,Height-HalfHeight));
    LighterGroundLight->SetOuterConeAngle(ConeAngle);
    LighterGroundLight->SetInnerConeAngle(ConeAngle*.82f);
    LighterGroundLight->SetAttenuationRadius(1.45f*FMath::Sqrt(FMath::Square(Height)+FMath::Square(GroundRadius)));
    Flame->SetAttenuationRadius(GroundRadius*.72f);
}
void AHomeAdventureDirector::ToggleLighter()
{
    if(!bReady || !bPowerLost || bInstalled || bForceLighter || !CanOpenMap()
        || UI->Modal!=EHomeModal::None || Flag(Player,TEXT("InHiding")))return;
    const int32 Area=Number(Player,TEXT("AreaID"));
    if(IsBlackoutArea(Area))SetFlame(!bLightOn);
}
void AHomeAdventureDirector::UpdateFlame(int32 Area)
{
    const bool DarkRoom=bPowerLost && !bInstalled && IsBlackoutArea(Area);
    const bool DarkExit=!bGood && (Quest==EHomeQuest::ExitRoute||Quest==EHomeQuest::Finale) && (Area==ExitHall||Area==ExitTurn);
    const bool Dark=DarkRoom||DarkExit;
    const bool WithinHall=IsIndoorHall(Area) && IsIndoorHall(LastArea);
    SetLighterReach(FMath::Max(1.,Number(Player,TEXT("LighterRadius"),150.)));
    if(bForceLighter || DarkExit)SetFlame(true);
    else if(!Dark || Quest==EHomeQuest::KitchenDialogue)SetFlame(false);
    else if(!bInDark || (Area!=LastArea && !WithinHall))SetFlame(true);
    if(LighterModel)LighterModel->SetActorHiddenInGame(!bLightOn||Flag(Player,TEXT("InHiding")));
    bInDark=Dark;
    SetLights();
}
void AHomeAdventureDirector::UpdateBedroomLights()
{
    // BP_player blends the two visibility masks for 0.45s. Keep the outgoing
    // lights until the last visible frame, including the view through an open door.
    int32 Visible=static_cast<int32>(Number(Player,TEXT("HomeCurrentMask")));
    if(Number(Player,TEXT("HomeViewBlend"),1.)<1.)
        Visible|=static_cast<int32>(Number(Player,TEXT("HomeLastMask")));
    const int32 Occupied=AHomeHuntMonster::RoomZoneAt(Player->GetActorLocation());
    const auto InView=[Visible](int32 Room){ return (Visible & (1 << (Room-1)))!=0; };
    auto Apply=[&](const TArray<TWeakObjectPtr<AActor>>& Fixtures,int32 Room,int32 Hall,FName Open,FName Angle)
    {
        // The opening request precedes the first sliver of door visibility.
        // During closing the flag clears before the leaf has finished moving.
        constexpr double DoorRevealAngle=85.*.001; // Matching the door material's openness cutoff.
        const bool Revealed=Occupied==Room || InView(Room) ||
            (InView(Hall) && (Flag(Player,Open) || FMath::Abs(Number(Player,Angle))>DoorRevealAngle));
        const bool Lit=Revealed && !Hunt->IsLivingRiseDarkPulse();
        for(const auto& Fixture:Fixtures)
            if(AActor* Light=Fixture.Get())
            {
                const bool Hidden=!Lit || OriginalHidden.FindRef(Fixture);
                if(Light->IsHidden()!=Hidden) Light->SetActorHiddenInGame(Hidden);
            }
    };
    Apply(BedroomLights,Bedroom,SouthHall,TEXT("OpenBedDoor"),TEXT("AlphaBedDoor"));
    Apply(ParentsLights,Parents,SpineHall,TEXT("OpenBedLock"),TEXT("AlphaBedLock"));
}
void AHomeAdventureDirector::SetLights()
{
    const bool RoomDark=bPowerLost&&!bInstalled;
    const bool ExitDark=!bGood && (Quest==EHomeQuest::ExitRoute||Quest==EHomeQuest::Finale);
    auto Apply=[&](const TArray<TWeakObjectPtr<AActor>>& Actors,bool Hide,bool& Applied)
    {
        if(Hide==Applied)return;
        for(auto A:Actors)if(A.IsValid())A->SetActorHiddenInGame(Hide||OriginalHidden.FindRef(A));
        Applied=Hide;
    };
    Apply(RoomLights,RoomDark,bRoomDarkApplied);
    Apply(ExitLights,ExitDark,bExitDarkApplied);
    if(AmbientFill.IsValid() && bInDark!=bFillDarkApplied)
    {
        // With the fixtures off, the camera-side bounce acts as dark-adapted vision.
        AmbientFill->SetIntensity(bInDark ? 1.3f*PoweredFillIntensity : PoweredFillIntensity);
    }
    Apply(FillLights,bInDark,bFillDarkApplied);
}
void AHomeAdventureDirector::RefreshRoomLights()
{
    if(!bReady)return;
    bRoomDarkApplied=!(bPowerLost&&!bInstalled);
    bExitDarkApplied=!(!bGood && (Quest==EHomeQuest::ExitRoute||Quest==EHomeQuest::Finale));
    SetLights();
}
void AHomeAdventureDirector::Hint(const TCHAR* Text)
{
    if(Hunt&&!Hunt->SuppressQuestDialogue())AHomeHuntDirector::ShowHomeHint(this,FText::FromString(Text));
}
void AHomeAdventureDirector::Page(int32 Index)
{
    if(Quest!=EHomeQuest::KitchenDialogue)return;
    if(Index==2 && !bPowerLost)
    {
        bPowerLost=true;SetLights();
        UHomeAudioSubsystem::Play2D(this,LightsOffSound);
    }
    if(Index==3){bForceLighter=true;SetFlame(true);}
}
void AHomeAdventureDirector::EndDialogue()
{
    if(bFirstLivingDialoguePlaying)
    {
        bFirstLivingDialoguePlaying=false;
        SaveCheckpoint();
        return;
    }
    switch(Quest)
    {
    case EHomeQuest::Opening:
        if(Story->bWasOpeningScene)
        {
            SetQuest(EHomeQuest::Kitchen);
            SaveCheckpoint();
        }
        break;
    case EHomeQuest::KitchenDialogue:
        if(!bPowerLost)Page(2);
        Page(3);SetQuest(EHomeQuest::CheckBreaker);Hunt->PrepareKitchenScare();break;
    case EHomeQuest::ComputerQuestion:
        SetQuest(EHomeQuest::Choose);UI->OpenChoice();break;
    case EHomeQuest::PasswordDialogue:
        bCode=true;SetQuest(EHomeQuest::UnlockStore);SaveCheckpoint();break;
    default:break;
    }
}
void AHomeAdventureDirector::Choice(bool Good)
{
    if(Quest!=EHomeQuest::Choose)return;
    bGood=Good;
    SetQuest(EHomeQuest::PasswordDialogue);
    Story->PlayPages(Pages({TEXT("为什么我的电脑会有这个奇怪的问题"),TEXT("1、3、2、7")}));
}
void AHomeAdventureDirector::CodeAccepted()
{
    if(!bCode || bDoorUnlocked || Quest!=EHomeQuest::UnlockStore)return;
    bDoorUnlocked=true;
    OpenStoreDoor(false);
}
void AHomeAdventureDirector::OpenStoreDoor(bool bRestore)
{
    AActor* Passage=Ref(Player,TEXT("DoorwayStoreLock"));
    AActor* Hinge=Ref(Player,TEXT("HingeStoreLock"));
    if(!Passage || !Hinge)return;
    // The room lies on local -Y of this passage. The shared Blueprint animates
    // the hinge by multiplying its 0..165 opening curve by this signed factor.
    Passage->Tags.AddUnique(TEXT("HomeKeypadHeldOpen"));
    FlagTo(Player,TEXT("StoreUnlocked"),true);
    NumberTo(Player,TEXT("SwingStoreLock"),-StoreOpenAngle/StoreSwingTravel);
    FlagTo(Player,TEXT("OpenStoreLock"),true);
    if(!bRestore)return;

    // A continued game restores the already-open pose without replaying its audio.
    NumberTo(Player,TEXT("AlphaStoreLock"),StoreSwingTravel);
    NumberTo(Player,TEXT("ClearSecondsStoreLock"),1.);
    Hinge->SetActorRotation(FRotator(0.,Passage->GetActorRotation().Yaw-StoreOpenAngle,0.));
    if(AActor* Leaf=Ref(Player,TEXT("DoorLeafStoreLock")))
        if(auto* Collider=Cast<UPrimitiveComponent>(Leaf->GetRootComponent()))
            Collider->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    FlagTo(Player,TEXT("DoorYieldStoreLock"),true);
}
void AHomeAdventureDirector::OnCorridorStarted()
{
    if(Quest!=EHomeQuest::FindParents)return;
    SetQuest(EHomeQuest::Emergence);
    SetFlame(true);
}
void AHomeAdventureDirector::OnHuntChaseStarted(){if(Quest==EHomeQuest::Emergence)SetQuest(EHomeQuest::Hide);}
void AHomeAdventureDirector::OnHuntEscaped()
{
    if(Quest==EHomeQuest::Hide)
    {
        bParents=true;
        bExitClosetHintPending=true;
        SetQuest(EHomeQuest::ReturnToParents);
    }
}
void AHomeAdventureDirector::OnScareFinished(){bScareDone=true;bForceLighter=false;}
void AHomeAdventureDirector::OnEndingFinished(bool Good)
{
    SetQuest(EHomeQuest::Complete);
    SetFlame(false);UI->ClearPrompt();UI->ShowEnding(Good);
    if(auto* Saved=Cast<UHomeAdventureSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0)))
    {
        Saved->bCompleted=true;
        UGameplayStatics::SaveGameToSlot(Saved,Slot(),0);
    }
}
void AHomeAdventureDirector::RefreshFocus(const UObject* Context)
{
    if(auto* D=Find(Context);D && D->bReady)D->UpdateFocus();
}
void AHomeAdventureDirector::SetClosetAnchor(const UObject* Context,FVector Anchor)
{
    if(auto* D=Find(Context))D->PrepareClosetView(Anchor);
}
void AHomeAdventureDirector::PrepareClosetView(FVector Anchor)
{
    ClosetAnchor=Anchor;
    if(!CameraArm.IsValid() || !PlayerCamera.IsValid())return;
    if(!bAdjustingClosetView)NormalCameraOffset=CameraArm->TargetOffset;
    // The hiding Blueprint moves the capsule into the cabinet after this call.
    LastClosetPivot=CameraArm->GetComponentLocation();
    CabinetCenter=Anchor;
    CabinetExtent=FVector(55.,55.,90.);
    double Closest=DBL_MAX;
    for(const TCHAR* Tag:{TEXT("HomeClosetA"),TEXT("HomeClosetB"),TEXT("HomeClosetC"),TEXT("HomeClosetD")})
    {
        TArray<AActor*> Cabinets;
        UGameplayStatics::GetAllActorsWithTag(this,Tag,Cabinets);
        for(AActor* Cabinet:Cabinets)
        {
            const double Distance=FVector::DistSquared2D(Anchor,Cabinet->GetActorLocation());
            if(Distance<Closest)
            {
                Closest=Distance;
                Cabinet->GetActorBounds(false,CabinetCenter,CabinetExtent);
            }
        }
    }
    bAdjustingClosetView=true;
    bCameraWasInCloset=false;
}

void AHomeAdventureDirector::UpdateClosetView(float Dt)
{
    if(!bAdjustingClosetView || !CameraArm.IsValid() || !PlayerCamera.IsValid())return;
    auto* PC=Cast<APlayerController>(Player->GetController());
    if(!PC)return;
    const bool Hidden=Flag(Player,TEXT("InHiding"));
    const FVector Pivot=CameraArm->GetComponentLocation();
    if(Hidden!=bCameraWasInCloset)
        CameraArm->TargetOffset+=LastClosetPivot-Pivot;
    LastClosetPivot=Pivot;
    bCameraWasInCloset=Hidden;
    FVector Goal=NormalCameraOffset;
    if(Hidden)
    {
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        const double Aspect=PlayerCamera->bConstrainAspectRatio || W<=0 || H<=0
            ? FMath::Max(.1f,PlayerCamera->AspectRatio) : double(W)/H;
        const double HalfWidth=PlayerCamera->OrthoWidth*.5;
        const FVector RoomCenter=AHomeHuntMonster::RoomCenterAt(ClosetAnchor);
        const FVector Start=Pivot+NormalCameraOffset;
        const FVector Pan=FVector(RoomCenter.X-Start.X,RoomCenter.Y-Start.Y,0.);
        // Move along the image plane, keeping the entire cabinet inside a padded frame.
        auto FramedOffset=[&](const FVector& Axis,double HalfView)
        {
            const double Center=FVector::DotProduct(CabinetCenter-Start,Axis);
            const double Extent=FVector::DotProduct(CabinetExtent,Axis.GetAbs());
            const double Room=FMath::Max(0.,.88*HalfView-Extent);
            return Axis*FMath::Clamp(FVector::DotProduct(Pan,Axis),Center-Room,Center+Room);
        };
        Goal+=FramedOffset(PlayerCamera->GetRightVector(),HalfWidth)
            +FramedOffset(PlayerCamera->GetUpVector(),HalfWidth/Aspect);
    }
    FVector& Offset=CameraArm->TargetOffset;
    Offset=FMath::Lerp(Offset,Goal,1.-FMath::Exp(-8.*Dt));
    if(Offset.Equals(Goal,.35))
    {
        Offset=Goal;
        if(!Hidden)bAdjustingClosetView=false;
    }
}

double AHomeAdventureDirector::GetExitDepthCm() const
{
    const AActor* Doorway=Ref(Player,TEXT("DoorwayPowerDoor"));
    if(!Doorway)return -DBL_MAX;
    const FVector ToCorridor=(AHomeHuntMonster::PlanPoint(551,375,0)-AHomeHuntMonster::PlanPoint(552,375,0)).GetSafeNormal2D();
    return FVector::DotProduct(Player->GetActorLocation()-Doorway->GetActorLocation(),ToCorridor);
}

void AHomeAdventureDirector::UpdateExitPassage()
{
    // Let the player's entire capsule clear the threshold before closing the return path.
    constexpr float HalfDepth=5.f;
    if(ExitReturnBarrier || GetExitDepthCm()<Player->GetCapsuleComponent()->GetScaledCapsuleRadius()+HalfDepth+1.f)return;
    AActor* Doorway=Ref(Player,TEXT("DoorwayPowerDoor"));
    AActor* Hinge=Ref(Player,TEXT("HingePowerDoor"));
    if(!Doorway || !Hinge)return;
    const FVector Center=Doorway->GetActorLocation();
    const FVector AlongDoor=(Hinge->GetActorLocation()-Center).GetSafeNormal2D();
    const double HalfWidth=FVector::Dist2D(Hinge->GetActorLocation(),Center);
    ExitReturnBarrier=NewObject<UBoxComponent>(this,TEXT("HomeExitReturnBarrier"));
    AddInstanceComponent(ExitReturnBarrier);
    ExitReturnBarrier->InitBoxExtent(FVector(HalfWidth+8.,HalfDepth,135.));
    ExitReturnBarrier->SetWorldLocationAndRotation(FVector(Center.X,Center.Y,Hinge->GetActorLocation().Z+100.),AlongDoor.Rotation());
    ExitReturnBarrier->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ExitReturnBarrier->SetCollisionResponseToAllChannels(ECR_Ignore);
    ExitReturnBarrier->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    ExitReturnBarrier->SetGenerateOverlapEvents(false);
    ExitReturnBarrier->SetCanEverAffectNavigation(false);
    ExitReturnBarrier->CanCharacterStepUpOn=ECB_No;
    ExitReturnBarrier->RegisterComponent();
}

void AHomeAdventureDirector::UpdateFocus()
{
    if(Flag(Player,TEXT("InHiding")))
    {
        if(Hunt->CanStartClosetExit())UI->SetPrompt(ClosetAnchor,TEXT("离开"));
        else UI->ClearPrompt();
        return;
    }
    UI->ClearPrompt();
    const int32 Area=Number(Player,TEXT("AreaID"));
    double Closest=Number(Player,TEXT("Closest"),235.);
    const int32 Selected=Number(Player,TEXT("Candidate"));
    if(Selected==StoreDoorId || (Selected==PowerDoorId && ExitReturnBarrier) ||
       (Quest<EHomeQuest::CheckBreaker && (Selected==PowerDoorId || Selected==BreakerId)))
    {
        NumberTo(Player,TEXT("Candidate"),0);
        NumberTo(Player,TEXT("Closest"),235.);
        Closest=235.;
    }
    auto Candidate=[&](FName Tag,int32 Id,int32 Room,bool Enabled,double Reach=165.)
    {
        AActor* Target=Points.FindRef(Tag);
        if(!Enabled || !Target || Area!=Room)return;
        const FVector Pos=Target->GetActorLocation();
        const double Distance=FVector::Dist2D(Player->GetActorLocation(),Pos);
        if(Distance>=Closest)return;
        Closest=Distance;
        NumberTo(Player,TEXT("Closest"),Distance);
        NumberTo(Player,TEXT("Candidate"),Id);
        UI->SetPrompt(Pos,TEXT(""),Distance<Reach);
    };
    Candidate(TEXT("HomeBottle"),BottleId,Kitchen,Quest==EHomeQuest::Kitchen);
    Candidate(TEXT("HomeComputer"),ComputerId,Bedroom,Quest==EHomeQuest::UseComputer);
    Candidate(TEXT("HomeKeypad"),PadId,4,!bDoorUnlocked,KeypadReach);
}
void AHomeAdventureDirector::UseQuestItem(const UObject* Context,FName Id)
{
    if(auto* D=Find(Context);D && D->bReady)D->Use(Id);
}
void AHomeAdventureDirector::Use(FName Id)
{
    if(UI->Modal!=EHomeModal::None || Flag(Player,TEXT("InHiding")) || Flag(Player,TEXT("bHomeStoryInputLocked")))return;
    if(Id==TEXT("Custom"))
    {
        const int32 Candidate=Number(Player,TEXT("Candidate"));
        if(Candidate==BottleId && Quest==EHomeQuest::Kitchen)
        {
            SetQuest(EHomeQuest::KitchenDialogue);
            Story->PlayPages(Pages({TEXT("谁摔碎的？"),TEXT("难道家里还有其他人"),TEXT("！——"),TEXT("灯怎么突然全熄了")}));
        }
        else if(Candidate==ComputerId && Quest==EHomeQuest::UseComputer && !Hunt->SuppressQuestDialogue())
        {
            Items.Remove(TEXT("Disc"));
            SetQuest(EHomeQuest::ComputerQuestion);
            SyncProps();
            Story->PlayPages(Pages({TEXT("这是什么？")}), false, true);
        }
        else if(Candidate==PadId && !bDoorUnlocked && !Hunt->SuppressQuestDialogue())
        {
            const AActor* Pad=Points.FindRef(TEXT("HomeKeypad"));
            if(!Pad || FVector::DistSquared2D(Player->GetActorLocation(),Pad->GetActorLocation())>=FMath::Square(KeypadReach))return;
            if(!bCode)Hint(TEXT("需要得到密码才可以开门"));
            else if(Quest==EHomeQuest::UnlockStore)UI->OpenKeypad();
        }
    }
    else if(Id==TEXT("Key") && Quest==EHomeQuest::FindDisc)
    {
        Items.AddUnique(TEXT("Disc"));SetQuest(EHomeQuest::UseComputer);SyncProps();SaveItemCheckpoint();
    }
    else if(Id==TEXT("Safe") && bDoorUnlocked && Quest==EHomeQuest::FindFuse)
    {
        Items.AddUnique(TEXT("Fuse"));SetQuest(EHomeQuest::InstallFuse);SyncProps();SaveItemCheckpoint();
    }
    else if(Id==TEXT("Breaker"))
    {
        if(Quest<EHomeQuest::CheckBreaker)return;
        if(Quest==EHomeQuest::CheckBreaker && bScareDone)
        {
            SetQuest(EHomeQuest::FindParents);Hint(TEXT("去父母房间查看一下"));SaveCheckpoint();
        }
        else if(Quest==EHomeQuest::InstallFuse && Items.Contains(TEXT("Fuse")))
        {
            Items.Remove(TEXT("Fuse"));bInstalled=true;
            SetQuest(EHomeQuest::OpenExit);SyncProps();SetLights();SetFlame(false);
            UHomeAudioSubsystem::Play2D(this,FuseInstallSound);
        }
        else if(!bInstalled)Hint(TEXT("缺少保险丝"));
    }
}
bool AHomeAdventureDirector::AllowDoorUse(const UObject* Context,FName Id)
{
    if(auto* D=Find(Context);D && D->bReady)return D->Door(Id);
    return false;
}
bool AHomeAdventureDirector::Door(FName Id)
{
    if(Flag(Player,TEXT("bHomeStoryInputLocked")) || Flag(Player,TEXT("InHiding")) || UI->Modal!=EHomeModal::None)return false;
    if(Id==TEXT("PowerDoor") && (ExitReturnBarrier || Quest<EHomeQuest::CheckBreaker))return false;
    if(Id==TEXT("StoreLock"))return false;
    if(Id==TEXT("BedLock")&&!bParents){Hint(TEXT("父母的房间，暂时先不进去吧"));return false;}
    if(Id==TEXT("PowerDoor")&&!bInstalled){Hint(TEXT("没电无法开门"));return false;}
    if(Id==TEXT("EscapeDoor"))return Quest==EHomeQuest::ExitRoute && bGood;
    return true;
}
void AHomeAdventureDirector::SyncProps()
{
    UI->SetItems(Items);
    const bool HasDisc=Items.Contains(TEXT("Disc")) || Quest>=EHomeQuest::ComputerQuestion;
    const bool HasFuse=Items.Contains(TEXT("Fuse"));
    FlagTo(Player,TEXT("KeyTaken"),HasDisc);
    FlagTo(Player,TEXT("CarryKey"),false);
    FlagTo(Player,TEXT("FuseTaken"),HasFuse||bInstalled);
    FlagTo(Player,TEXT("CarryFuse"),HasFuse);
    FlagTo(Player,TEXT("PowerOn"),bInstalled);
    FlagTo(Player,TEXT("StoreUnlocked"),bDoorUnlocked);
    if(AActor* A=Ref(Player,TEXT("KeyModel")))A->SetActorHiddenInGame(HasDisc);
    if(AActor* A=Points.FindRef(TEXT("HomeDisc")))A->SetActorHiddenInGame(HasDisc);
    if(AActor* A=Ref(Player,TEXT("PowerLamp")))A->SetActorHiddenInGame(!bInstalled);
    if(AActor* A=Ref(Player,TEXT("FuseIndicator")))A->SetActorHiddenInGame(!bInstalled);
    if(AActor* A=Ref(Player,TEXT("SafePivot"));A && (HasFuse||bInstalled) && A->GetRootComponent() && A->GetRootComponent()->Mobility==EComponentMobility::Movable)
        A->SetActorRotation(FRotator(0,232,0));
}
void AHomeAdventureDirector::UpdateWorld(int32 Area)
{
    if(bFirstBiteDeath && !bRespawnLineShown)
    {
        if(Story->Stage==EHomeDialogueStage::Idle && UI->Modal==EHomeModal::None &&
           Hunt->Hint(FText::FromString(TEXT("我既然还活着？"))))
        {
            bRespawnLineShown=true;
            RecordBiteDeath();
        }
        return;
    }
    if(bRestoreExitHunt)
    {
        if(Story->Stage!=EHomeDialogueStage::Idle || Hunt->HasVisibleHint())return;
        Hunt->StartFinalEscape(bGood);
        bRestoreExitHunt=false;
    }
    if(Quest==EHomeQuest::Opening && !Story->bPlayOnBeginPlay && Story->Stage==EHomeDialogueStage::Idle)
    {
        SetQuest(EHomeQuest::Kitchen);
        SaveCheckpoint();
    }
    if(Quest==EHomeQuest::Kitchen)
    {
        const int32 Before=TutorialStep;
        if(TutorialStep==0 && Area>0 && Area!=Bedroom)TutorialStep=1;
        if(TutorialStep==1 && (UI->Modal==EHomeModal::Map || Area==Living))TutorialStep=2;
        if(Before!=TutorialStep)UpdateObjective();
        if(!bLivingIntroduced && Area==Living && UI->Modal==EHomeModal::None && Story->Stage==EHomeDialogueStage::Idle)
        {
            bFirstLivingDialoguePlaying=Story->PlayPages(Pages({TEXT("这是我家吗？"),TEXT("怎么有股既熟悉又陌生的感觉")}),false);
            bLivingIntroduced=bFirstLivingDialoguePlaying;
        }
    }
    if(bExitClosetHintPending && !Hunt->HasVisibleHint() && !Flag(Player,TEXT("InHiding")) && !Flag(Player,TEXT("bHomeStoryInputLocked")) && Story->Stage==EHomeDialogueStage::Idle &&
       UI->Modal==EHomeModal::None && !Hunt->SuppressQuestDialogue())
    {
        bExitClosetHintPending=false;
        Hint(TEXT("我得想办法离开这"));
    }
    if(Quest==EHomeQuest::CheckBreaker && Area==Living && !bScareDone && !bScareTriggered && Story->Stage==EHomeDialogueStage::Idle)
    {
        bScareTriggered=true;UI->CloseModal();Hunt->StartKitchenScare();
    }
    if(Quest==EHomeQuest::ReturnToParents && Area==Parents)
    {
        SetQuest(EHomeQuest::FindDisc);
    }
    if(Area!=Living)bLivingEntryPending=false;
    else if(bParents && Quest>=EHomeQuest::FindDisc && Quest<=EHomeQuest::OpenExit)
    {
        // Returning from the kitchen after hiding is still part of the same visit.
        if(IsIndoorHall(LastArea))bLivingEntryPending=true;
        if(bLivingEntryPending && Story->Stage==EHomeDialogueStage::Idle)
        {
            bLivingEntryPending=false;
            Hunt->StartLivingHunt();
        }
    }
    if(Quest==EHomeQuest::UnlockStore && bDoorUnlocked && Number(Player,TEXT("AlphaStoreLock"))>=StoreSwingTravel-.01)
    {
        SetQuest(EHomeQuest::FindFuse);
    }
    if(Quest==EHomeQuest::OpenExit && Flag(Player,TEXT("OpenPowerDoor")))
    {
        SetQuest(EHomeQuest::ExitRoute);Hunt->StartFinalEscape(bGood);
    }
    if(Quest==EHomeQuest::ExitRoute)
    {
        UpdateExitPassage();
        if(!bExitCheckpointReached && GetExitDepthCm()>=250. &&
           (Hunt->Phase==EHomeHuntPhase::Hunting || Hunt->Phase==EHomeHuntPhase::Escaped))
        {
            bExitCheckpointReached=true;
            if(!SaveCheckpoint())bExitCheckpointReached=false;
        }
    }
    if(Quest==EHomeQuest::ExitRoute && bGood && Flag(Player,TEXT("OpenEscapeDoor")))
    {
        SetQuest(EHomeQuest::Finale);UI->CloseModal();Hunt->StartGoodEnding();
    }
    if(Quest==EHomeQuest::ExitRoute && !bGood && (Area==ExitTurn||Area==ExitHall))
    {
        if (LastArea!=ExitTurn && LastArea!=ExitHall)
            UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::BadCorridor);
        // The marked strip spans the entire short axis, so hugging either wall
        // or crossing its depth in one frame still triggers the sequence.
        if(const AActor* Mark=Points.FindRef(TEXT("HomeBadTrigger")))
        {
            const FVector Pos=Player->GetActorLocation()-Mark->GetActorLocation();
            const FVector PlanY=FRotator(0,155,0).RotateVector(FVector::RightVector);
            if(Area==ExitTurn && FVector::DotProduct(Pos,PlanY)<44.)
            {
                SetQuest(EHomeQuest::Finale);UI->CloseModal();Hunt->StartBadEnding();
            }
        }
    }
}
void AHomeAdventureDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!bReady){BindGame();if(!bReady)return;}
    UpdateClosetView(DeltaSeconds);
    const int32 Area=Number(Player,TEXT("AreaID"));
    UpdateWorld(Area);
    if(Quest!=EHomeQuest::Complete)UpdateFlame(Area);
    UpdateBedroomLights();
    LastArea=Area;
}
void AHomeAdventureDirector::SaveItemCheckpoint()
{
    if(Hunt->Phase==EHomeHuntPhase::Waiting || Hunt->Phase==EHomeHuntPhase::Escaped)SaveCheckpoint();
}
void AHomeAdventureDirector::RecordBiteDeath()
{
    auto* S=Cast<UHomeAdventureSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0));
    if(!S || S->bCompleted || (S->bFirstBiteDeath && (!bRespawnLineShown || S->bRespawnLineShown)))return;
    // Keep the checkpoint's original transform, inventory and quest intact across death.
    S->bFirstBiteDeath=true;
    S->bRespawnLineShown=bRespawnLineShown;
    if(!UGameplayStatics::SaveGameToSlot(S,Slot(),0))UE_LOG(LogTemp,Warning,TEXT("HomeEscape could not record the first bite death"));
}
bool AHomeAdventureDirector::SaveCheckpoint()
{
    if(!bReady)return false;
    auto* S=Cast<UHomeAdventureSave>(UGameplayStatics::CreateSaveGameObject(UHomeAdventureSave::StaticClass()));
    if(!S)return false;
    S->Quest=Quest;S->Place=Player->GetActorTransform();S->Items=Items;
    S->bPowerLost=bPowerLost;S->bScareDone=bScareDone;S->bGood=bGood;S->bCode=bCode;
    S->bDoorUnlocked=bDoorUnlocked;S->bParents=bParents;S->bInstalled=bInstalled;
    S->TutorialStep=TutorialStep;S->bLivingIntroduced=bLivingIntroduced;
    S->bVisitedKitchen=Flag(Player,TEXT("VisitedKitchen"));S->bVisitedLiving=Flag(Player,TEXT("VisitedLiving"));
    S->bExitCheckpointReached=bExitCheckpointReached;
    S->bFirstBiteDeath=bFirstBiteDeath;S->bRespawnLineShown=bRespawnLineShown;
    S->bExitClosetHintPending=bExitClosetHintPending;S->bHallPaintingFell=bHallPaintingFell;
    if(UGameplayStatics::SaveGameToSlot(S,Slot(),0))return true;
    UE_LOG(LogTemp,Warning,TEXT("HomeEscape could not save checkpoint"));
    return false;
}
void AHomeAdventureDirector::RestoreAdventure()
{
    auto* S=Cast<UHomeAdventureSave>(UGameplayStatics::LoadGameFromSlot(Slot(),0));
    if(!S || S->Version!=1 || !bReady)return;
    Quest=S->Quest;Items=S->Items;bPowerLost=S->bPowerLost;bScareDone=S->bScareDone;
    bGood=S->bGood;bCode=S->bCode;bDoorUnlocked=S->bDoorUnlocked;bParents=S->bParents;bInstalled=S->bInstalled;
    UHomeAudioSubsystem::Signal(this,Quest==EHomeQuest::ExitRoute && !bGood ? EHomeAudioEvent::BadCorridor :
        Quest>=EHomeQuest::FindDisc ? EHomeAudioEvent::ParentsRoom :
        Quest>=EHomeQuest::KitchenDialogue ? EHomeAudioEvent::Bottle : EHomeAudioEvent::Opening);
    TutorialStep=S->TutorialStep;bLivingIntroduced=S->bLivingIntroduced;
    bExitClosetHintPending=S->bExitClosetHintPending;bHallPaintingFell=S->bHallPaintingFell;
    bFirstBiteDeath=S->bFirstBiteDeath;
    bRespawnLineShown=S->bRespawnLineShown;
    bExitCheckpointReached=S->bExitCheckpointReached;
    bRestoreExitHunt=Quest==EHomeQuest::ExitRoute;
    Player->GetCharacterMovement()->StopMovementImmediately();
    Player->SetActorTransform(S->Place,false,nullptr,ETeleportType::TeleportPhysics);
    FlagTo(Player,TEXT("VisitedKitchen"),S->bVisitedKitchen);FlagTo(Player,TEXT("VisitedLiving"),S->bVisitedLiving);
    SyncProps();
    if(bDoorUnlocked)OpenStoreDoor(true);
    if(bRestoreExitHunt)UpdateExitPassage();
    SetLights();UpdateObjective();
}
void AHomeAdventureDirector::EndPlay(const EEndPlayReason::Type Reason)
{
    if(UI){UI->OnChoice.RemoveAll(this);UI->OnCodeAccepted.RemoveAll(this);}
    if(Story){Story->OnScenePage.RemoveAll(this);Story->OnSceneFinished.RemoveAll(this);}
    Super::EndPlay(Reason);
}
