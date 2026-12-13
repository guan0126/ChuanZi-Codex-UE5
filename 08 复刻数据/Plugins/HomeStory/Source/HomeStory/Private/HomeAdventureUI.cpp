#include "HomeAdventureUI.h"
#include "HomeAudio.h"
#include "HomeAdventureDirector.h"
#include "HomeHuntDirector.h"
#include "HomeMenu.h"
#include "HomeStoryDirector.h"
#include "EngineUtils.h"
#include "SHomeAdventureScreen.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/Package.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"

namespace
{
const FString ComputerQuestion = TEXT("你以后还敢串吗？");

const AHomeStoryDirector* FindPromptStyle(const UObject* Context)
{
    if (const auto* Story = Cast<AHomeStoryDirector>(Context)) return Story;
    if (Context && Context->GetWorld())
    {
        TActorIterator<AHomeStoryDirector> Story(Context->GetWorld());
        if (Story) return *Story;
    }
    return GetDefault<AHomeStoryDirector>();
}

class FHomeModalKeys final : public IInputProcessor
{
public:
    explicit FHomeModalKeys(UHomeAdventureUI* In):UI(In){}
    virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>) override {}
    virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event) override
    {
        if (!UI.IsValid() || UI->Modal==EHomeModal::None) return false;
        const auto Key=Event.GetKey();
        if(Key!=EKeys::Escape && !(Key==EKeys::Q && UI->Modal==EHomeModal::Map)) return false;
        if (!Event.IsRepeat() && (UI->Modal==EHomeModal::Map || UI->Modal==EHomeModal::Keypad)) UI->CloseModal();
        return true;
    }
private: TWeakObjectPtr<UHomeAdventureUI> UI;
};
FBoolProperty* InputFlag(APawn* Pawn)
{
    return Pawn?FindFProperty<FBoolProperty>(Pawn->GetClass(),TEXT("bHomeStoryInputLocked")):nullptr;
}
}

UHomeAdventureUI::UHomeAdventureUI()
{
    PrimaryComponentTick.bCanEverTick=true;
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Lighter(TEXT("/Game/HearthHouse/UI/T_Lighter"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Disc(TEXT("/Game/HearthHouse/UI/T_DataDisc"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Fuse(TEXT("/Game/HearthHouse/UI/T_Fuse"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Mouse(TEXT("/Game/HearthHouse/UI/T_InteractLeftMouse"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Ring(TEXT("/Game/HearthHouse/UI/T_Ring"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> Task(TEXT("/Game/HearthHouse/UI/S_Objective"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> Wrong(TEXT("/Game/HorrorPuzzleMiniPack/Audio/SFX_HP_AccessDenied"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> KeyPress(TEXT("/Game/HorrorPuzzleMiniPack/Audio/SFX_HP_KeyPress"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> Open(TEXT("/Game/HorrorPuzzleMiniPack/Audio/SFX_HP_DoorUnlock"));
    LighterIcon=Lighter.Get(); DiscIcon=Disc.Get(); FuseIcon=Fuse.Get(); MouseIcon=Mouse.Get(); RingIcon=Ring.Get();
    ObjectiveSound=Task.Get(); WrongCodeSound=Wrong.Get(); UnlockSound=Open.Get();
    KeyPressSound=KeyPress.Get();
    Items.Add(TEXT("Lighter"));
}

bool UHomeAdventureUI::Connect()
{
    if (Screen.IsValid()) return Controller.IsValid() && Viewport.IsValid();
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    ULocalPlayer* Local=PC?PC->GetLocalPlayer():nullptr;
    if(!Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) return false;
    Controller=PC;
    Viewport=Local->ViewportClient;
    for(TActorIterator<AHomeHuntDirector> It(GetWorld());It;++It) { HuntDirector=*It; break; }
    for(TActorIterator<AActor> It(GetWorld());It;++It)
        if(It->ActorHasTag(TEXT("HomeClosetA")) || It->ActorHasTag(TEXT("HomeClosetB")) ||
           It->ActorHasTag(TEXT("HomeClosetC")) || It->ActorHasTag(TEXT("HomeClosetD"))) Closets.Add(*It);
    SAssignNew(Screen,SHomeAdventureScreen).Presentation(this);
    Viewport->AddViewportWidgetContent(Screen.ToSharedRef(),9200);
    Screen->SetVisibility(EVisibility::HitTestInvisible);
    // Story dialogue is at 10000 and the death HUD at 11000; this image covers
    // both, even when the game camera's exposure or post-processing changes.
    SAssignNew(CinematicCover,SImage)
        .Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .ColorAndOpacity(CoverTint)
        .Visibility(CoverTint.A>0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
    Viewport->AddViewportWidgetContent(CinematicCover.ToSharedRef(),12000);
    KeyRouter=MakeShared<FHomeModalKeys>(this);
    FSlateApplication::Get().RegisterInputPreProcessor(KeyRouter,0);
    return true;
}

void UHomeAdventureUI::SetItems(const TArray<FName>& OrderedItems)
{
    Items=OrderedItems;
    if(Items.Num()>4) Items.SetNum(4);
}
void UHomeAdventureUI::SetObjective(const FString& Text,const TArray<FVector>& WorldTargets,bool bShowMapHint)
{
    Objective=Text; Targets=WorldTargets;
    bObjectiveMapHint = bShowMapHint && !Text.IsEmpty();
}
void UHomeAdventureUI::SetPrompt(const FVector& Anchor,const FString& Suffix,bool bNearby)
{
    PromptAnchor=Anchor;PromptSuffix=Suffix;bNear=bNearby;bPrompt=true;
}
void UHomeAdventureUI::ClearPrompt(){bPrompt=false;}
float UHomeAdventureUI::GetInteractionMouseSize(const UObject* WorldContextObject)
{
    return FMath::Max(1.f, FindPromptStyle(WorldContextObject)->InteractionMouseIconSize);
}
void UHomeAdventureUI::DrawInteractionMouse(AHUD* HUD, FVector2D Center)
{
    if (!HUD || !HUD->bShowHUD) return;
    const auto* Menu = UHomeMenuSubsystem::ForWorld(HUD);
    if (Menu && Menu->Current != EHomeMenuPage::None) return;

    const AHomeStoryDirector* Story = FindPromptStyle(HUD);
    const UHomeAdventureUI* UI = Story->Presentation.Get();
    if (UI && UI->Modal != EHomeModal::None) return;
    UTexture2D* Texture = UI && UI->MouseIcon ? UI->MouseIcon.Get() : GetDefault<UHomeAdventureUI>()->MouseIcon.Get();
    if (!Texture) return;

    const int32 Width = Texture->GetSizeX();
    const int32 Height = Texture->GetSizeY();
    if (Width < 1 || Height < 1) return;
    FIntRect Art(0, 0, Width, Height);
    static const FName MousePackage(TEXT("/Game/HearthHouse/UI/T_InteractLeftMouse"));
    static const FName MouseAsset(TEXT("T_InteractLeftMouse"));
    if (Width == 32 && Height == 32 && Texture->GetFName() == MouseAsset &&
        Texture->GetOutermost()->GetFName() == MousePackage)
    {
        // Tight bounds of the authored mouse sprite, including its dark outline.
        Art = FIntRect(5, 1, 28, 31);
    }
    const int32 DrawHeight = FMath::RoundToInt(GetInteractionMouseSize(Story));
    const int32 DrawWidth = FMath::Max(1, FMath::RoundToInt(double(DrawHeight) * Art.Width() / Art.Height()));
    const int32 Left = FMath::RoundToInt(Center.X - DrawWidth * .5);
    const int32 Top = FMath::RoundToInt(Center.Y - DrawHeight * .5);
    HUD->DrawTexture(Texture, Left, Top, DrawWidth, DrawHeight,
        float(Art.Min.X) / Width, float(Art.Min.Y) / Height,
        float(Art.Width()) / Width, float(Art.Height()) / Height);
}
void UHomeAdventureUI::DrawAdventureInteractionMouse(AHUD* HUD)
{
    if (!HUD || !HUD->bShowHUD) return;
    const UHomeAdventureUI* UI = FindPromptStyle(HUD)->Presentation.Get();
    if (!UI || !UI->bPrompt || !UI->bNear || UI->Modal != EHomeModal::None) return;
    const APlayerController* PC = HUD->GetOwningPlayerController();
    FVector2D Center;
    if (PC && PC->ProjectWorldLocationToScreen(UI->PromptAnchor, Center, true))
        DrawInteractionMouse(HUD, Center);
}
bool UHomeAdventureUI::ShouldDrawLegacyPrompts(const APlayerController* Player)
{
    if(!Player || !Player->GetWorld()) return false;
    for(TActorIterator<AHomeStoryDirector> It(Player->GetWorld());It;++It)
        if(const auto* UI=It->Presentation.Get()) return !UI->bPrompt && UI->Modal==EHomeModal::None;
    return true;
}
void UHomeAdventureUI::TickComponent(float Dt,ELevelTick Tick,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,Tick,Fn);
    if(!Connect()) return;
    if(Modal==EHomeModal::Choice && !AreChoiceOptionsVisible())
    {
        const auto* Story=Cast<AHomeStoryDirector>(GetOwner());
        const float Interval=Story?FMath::Max(.01f,Story->SecondsPerCharacter):.08f;
        ChoiceTypeTime+=Dt;
        if(ChoiceTypeTime>=Interval)
        {
            ChoiceTypeTime=FMath::Min(Interval,ChoiceTypeTime-Interval);
            ++ChoiceCharacters;
            Screen->SetChoiceQuestion(ComputerQuestion.Left(ChoiceCharacters),Story);
            if(Story) UHomeAudioSubsystem::Play2D(this,Story->TypingSound);
        }
    }
    if(DisplayObjective!=Objective || bDisplayMapHint!=bObjectiveMapHint)
    {
        TaskAlpha=FMath::Max(0.f,TaskAlpha-Dt/.27f);
        if(TaskAlpha<=0.f)
        {
            DisplayObjective=Objective;
            bDisplayMapHint=bObjectiveMapHint;
            if(!DisplayObjective.IsEmpty()) UHomeAudioSubsystem::Play2D(this,ObjectiveSound,.64f);
        }
    }
    else if(!DisplayObjective.IsEmpty()) TaskAlpha=FMath::Min(1.f,TaskAlpha+Dt/.32f);
    ErrorSeconds=FMath::Max(0.f,ErrorSeconds-Dt);
    if(Modal==EHomeModal::None && Controller->WasInputKeyJustPressed(EKeys::Q)) OpenMap();
    Screen->Invalidate(EInvalidateWidgetReason::Paint);
}
void UHomeAdventureUI::OpenMap()
{
    if(Modal!=EHomeModal::None) return;
    if(auto* Adventure=AHomeAdventureDirector::Find(this); Adventure && !Adventure->CanOpenMap()) return;
    SetModal(EHomeModal::Map);
}
void UHomeAdventureUI::OpenChoice()
{
    if(Modal!=EHomeModal::None) return;
    SetModal(EHomeModal::Choice);
    if(Modal!=EHomeModal::Choice) return;
    ChoiceTypeTime=0.f;
    ChoiceCharacters=0;
    Screen->SetChoiceQuestion(FString(),Cast<AHomeStoryDirector>(GetOwner()));
}
bool UHomeAdventureUI::AreChoiceOptionsVisible() const
{
    return Modal==EHomeModal::Choice && ChoiceCharacters==ComputerQuestion.Len();
}
void UHomeAdventureUI::OpenKeypad()
{
    KeypadDigits.Reset();ErrorSeconds=0.f;SetModal(EHomeModal::Keypad);
}
void UHomeAdventureUI::SetModal(EHomeModal Next)
{
    if(!Connect() || Next==Modal) return;
    auto* PC=Controller.Get();
    if(Modal==EHomeModal::None)
    {
        bHadCursor=PC->bShowMouseCursor;
        PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);
        if(APawn* Pawn=PC->GetPawn())
        {
            if(FBoolProperty* Flag=InputFlag(Pawn))
            {
                bOwnedPawnFlag=!Flag->GetPropertyValue_InContainer(Pawn);
                if(bOwnedPawnFlag) Flag->SetPropertyValue_InContainer(Pawn,true);
            }
            Pawn->ConsumeMovementInputVector();
            if(ACharacter* Character=Cast<ACharacter>(Pawn)) Character->GetCharacterMovement()->StopMovementImmediately();
        }
    }
    Modal=Next;
    Screen->SetVisibility(EVisibility::Visible);
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Screen).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->FlushPressedKeys(); PC->SetInputMode(Mode);
    PC->bShowMouseCursor=Next==EHomeModal::Keypad || Next==EHomeModal::Choice;
}
void UHomeAdventureUI::CloseModal()
{
    if(Modal==EHomeModal::None) return;
    if(Modal==EHomeModal::Choice && Screen) Screen->HideChoiceQuestion();
    Modal=EHomeModal::None;
    if(Screen) Screen->SetVisibility(EVisibility::HitTestInvisible);
    if(auto* PC=Controller.Get())
    {
        if(bOwnedPawnFlag)
            if(auto* Flag=InputFlag(PC->GetPawn())) Flag->SetPropertyValue_InContainer(PC->GetPawn(),false);
        PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);
        PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=bHadCursor;PC->FlushPressedKeys();
    }
    bOwnedPawnFlag=false;
}
void UHomeAdventureUI::Choose(bool bGood)
{
    if(!AreChoiceOptionsVisible()) return;
    CloseModal();OnChoice.Broadcast(bGood);
}
void UHomeAdventureUI::EnterDigit(int32 Digit)
{
    if(Modal!=EHomeModal::Keypad || Digit<0 || Digit>9) return;
    ErrorSeconds=0.f;
    KeypadDigits.AppendChar(TEXT('0')+Digit);
    if(KeypadDigits.Len()<4) return;
    if(KeypadDigits==TEXT("1327"))
    {
        UHomeAudioSubsystem::Play2D(this,UnlockSound);
        CloseModal();OnCodeAccepted.Broadcast();
    }
    else
    {
        KeypadDigits.Reset(); ErrorSeconds=.45f;
        UHomeAudioSubsystem::Play2D(this,WrongCodeSound);
    }
}
bool UHomeAdventureUI::IsInventoryVisible() const
{
    const AHUD* HUD=Controller.IsValid()?Controller->GetHUD():nullptr;
    if(!HUD || !HUD->bShowHUD || Modal!=EHomeModal::None) return false;
    const auto* Story=Cast<AHomeStoryDirector>(GetOwner());
    return (!Story || Story->Stage==EHomeDialogueStage::Idle)
        && (!HuntDirector.IsValid() || !HuntDirector->HasVisibleHint());
}

void UHomeAdventureUI::SetCinematicCover(FLinearColor Color,float Opacity)
{
    Color.A=FMath::Clamp(Opacity,0.f,1.f);
    if(CoverTint==Color) return;
    CoverTint=Color;
    if(CinematicCover)
    {
        CinematicCover->SetColorAndOpacity(CoverTint);
        CinematicCover->SetVisibility(CoverTint.A>0.f?EVisibility::HitTestInvisible:EVisibility::Collapsed);
    }
}

void UHomeAdventureUI::ShowEnding(bool bGood)
{
    SetModal(bGood?EHomeModal::GoodEnding:EHomeModal::BadEnding);
    SetCinematicCover(FLinearColor::Black,0.f);
}
void UHomeAdventureUI::EndPlay(const EEndPlayReason::Type Reason)
{
    CloseModal();
    if(KeyRouter && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(KeyRouter);
    if(Screen && Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
    if(CinematicCover && Viewport.IsValid()) Viewport->RemoveViewportWidgetContent(CinematicCover.ToSharedRef());
    CinematicCover.Reset();
    KeyRouter.Reset();Screen.Reset();
    Super::EndPlay(Reason);
}
