#include "HomeStoryDirector.h"
#include "HomeAudio.h"
#include "Engine/Texture2D.h"
#include "HomeAdventureUI.h"
#include "HomeAdventureDirector.h"
#include "Algo/Count.h"
#include "HomeHuntDirector.h"
#include "GameFramework/GameModeBase.h"
#include "SHomeStoryOverlay.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/BreakIterator.h"
#include "Internationalization/IBreakIterator.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SCompoundWidget.h"

namespace
{
constexpr float PanelTime = 0.32f;

void SetPawnStoryLock(APawn* Pawn, bool bLocked)
{
    if (Pawn)
    {
        if (FBoolProperty* Lock = FindFProperty<FBoolProperty>(Pawn->GetClass(), TEXT("bHomeStoryInputLocked")))
        {
            Lock->SetPropertyValue_InContainer(Pawn, bLocked);
        }
    }
}
}

class SHomeStoryInput : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHomeStoryInput) {}
        SLATE_ARGUMENT(TWeakObjectPtr<AHomeStoryDirector>, Director)
        SLATE_DEFAULT_SLOT(FArguments, Content)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        Director = Args._Director;
        ChildSlot[Args._Content.Widget];
    }
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Key) override
    {
        if (Key.GetKey() == EKeys::T && !Key.IsRepeat() && Director.IsValid())
        {
            Director->SetSkipHeld(true);
        }
        return FReply::Handled();
    }
    virtual FReply OnKeyUp(const FGeometry&, const FKeyEvent& Key) override
    {
        if (Key.GetKey() == EKeys::T && Director.IsValid())
        {
            Director->SetSkipHeld(false);
        }
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() == EKeys::LeftMouseButton && Director.IsValid() && !bLeftDown)
        {
            bLeftDown = true;
            Director->Advance();
            return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared());
        }
        return FReply::Handled().SetUserFocus(AsShared());
    }
    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event) override
    {
        if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
        {
            bLeftDown = false;
            return FReply::Handled().ReleaseMouseCapture();
        }
        return FReply::Handled();
    }
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&, const FPointerEvent&) override
    {
        return FReply::Handled();
    }
    virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override
    {
        bLeftDown = false;
        SCompoundWidget::OnMouseCaptureLost(Event);
    }
    virtual void OnFocusLost(const FFocusEvent& Event) override
    {
        SCompoundWidget::OnFocusLost(Event);
        if (Director.IsValid()) { Director->SetSkipHeld(false); }
    }
private:
    TWeakObjectPtr<AHomeStoryDirector> Director;
    bool bLeftDown = false;
};

AHomeStoryDirector::AHomeStoryDirector()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    Lines.Add(FText::FromString(TEXT("xxxx")));
    for (const TCHAR* Page : {TEXT("在网络上流传着一个都市传说"),TEXT("当有人在网上疯狂乱串，在不同群体之间相互引战"),TEXT("串子杀人魔就会找上他"),TEXT("除非他能幡然醒悟"),TEXT("否则会被串子杀人魔带入无尽的梦魇中")})
        PrologueLines.Add(FText::FromString(Page));
    for (const TCHAR* Page : {TEXT("我究竟睡了有多久"),TEXT("这一切都结束了吗"),TEXT("仿佛之前的一切都是一场永无止境的噩梦"),TEXT("我以后还是文明上网吧")})
        GoodEndingLines.Add(FText::FromString(Page));
    Presentation=CreateDefaultSubobject<UHomeAdventureUI>(TEXT("AdventureUI"));
    static ConstructorHelpers::FObjectFinderOptional<USoundBase> Glass(TEXT("/Game/HearthHouse/Audio/Adventure/S_Glass"));
    OpeningGlassSound=Glass.Get();
}

void AHomeStoryDirector::BeginPlay()
{
    Super::BeginPlay();
    if (const auto* Adventure=AHomeAdventureDirector::Find(this); Adventure && Adventure->WantsResume()) return;
    const AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
    if (GameMode && UGameplayStatics::HasOption(GameMode->OptionsString, TEXT("HomeHuntRetry"))
        && GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>()->bAvailable) { return; }
    if (bPlayOnBeginPlay && GetNetMode() != NM_DedicatedServer)
    {
        bPendingOpening = true;
        SetActorTickEnabled(true);
        TryStart(true);
    }
}

void AHomeStoryDirector::PlayDialogue()
{
    PlayPages(Lines);
}

bool AHomeStoryDirector::PlayPages(const TArray<FText>& Pages,bool bAutomatic,bool bAllowSinglePageSkip)
{
    if (Stage!=EHomeDialogueStage::Idle || Pages.IsEmpty()) return false;
    SetActivePages(Pages);
    bPermitSkip |= bAllowSinglePageSkip && PageCount == 1;
    bAutomaticPages=bAutomatic;
    return TryStart(false);
}

void AHomeStoryDirector::SetActivePages(const TArray<FText>& Pages)
{
    ActiveLines = Pages;
    LineIndex = INDEX_NONE;
    PageNumber = 0;
    PageCount = Algo::CountIf(Pages, [](const FText& Line) { return !Line.ToString().TrimStartAndEnd().IsEmpty(); });
    bPermitSkip = PageCount >= 2;
    bSkipHeld = false;
    HeldTime = 0.f;
}

bool AHomeStoryDirector::PlayGoodIllustration()
{
    return Stage == EHomeDialogueStage::Idle && TryStart(false,EHomeIllustration::GoodEnding);
}

bool AHomeStoryDirector::TryStart(bool bOpening, EHomeIllustration Book)
{
    auto* PC = UGameplayStatics::GetPlayerController(this, 0);
    ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
    if (!Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) { return false; }
    for (TActorIterator<AHomeStoryDirector> It(GetWorld()); It; ++It)
    {
        if (*It != this && It->Stage != EHomeDialogueStage::Idle)
        {
            bPendingOpening = false;
            SetActorTickEnabled(false);
            return false;
        }
    }
    bPendingOpening = false;
    Illustration = bOpening ? EHomeIllustration::Prologue : Book;
    bWasOpeningScene=false;
    bGlassPlayed=false;
    if (Illustration != EHomeIllustration::None) bAutomaticPages = false;
    if(Presentation) Presentation->CloseModal();
    SetActorTickEnabled(true);
    Controller = PC;
    Viewport = Local->ViewportClient;
    RevealedCharacters = 0;
    StageTime = 0.f;
    bSkipHeld = false;
    HeldTime = 0.f;
    Stage = bOpening ? EHomeDialogueStage::OpeningFade : EHomeDialogueStage::PanelEntering;
    VisibleText = FText::GetEmpty();
    SAssignNew(Overlay, SHomeStoryOverlay);
    SAssignNew(InputLayer, SHomeStoryInput).Director(this)[Overlay.ToSharedRef()];
    DrawPanel(0.f);
    Overlay->SetBlackout(bOpening ? 1.f : 0.f);
    Viewport->AddViewportWidgetContent(InputLayer.ToSharedRef(), 10000);
    PC->FlushPressedKeys();
    PC->SetIgnoreMoveInput(true);
    PC->SetIgnoreLookInput(true);
    LockPawn(PC->GetPawn());
    if (AHUD* HUD = PC->GetHUD(); HUD && HUD->bShowHUD)
    {
        HiddenHUD = HUD;
        HUD->bShowHUD = false;
    }
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(InputLayer).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);
    if (Illustration != EHomeIllustration::None)
    {
        const bool bGood = Illustration == EHomeIllustration::GoodEnding;
        SetActivePages(bGood ? GoodEndingLines : PrologueLines);
        IllustrationTexture = LoadObject<UTexture2D>(nullptr,bGood ? TEXT("/Game/HearthHouse/Presentation/T_GoodEnding.T_GoodEnding") : TEXT("/Game/HearthHouse/Presentation/T_Prologue.T_Prologue"));
        Overlay->SetIllustration(IllustrationTexture,Illustration);
        Overlay->SetBlackout(1.f);
        Stage = EHomeDialogueStage::IllustrationReveal;
        IllustrationTime = 0.f;
        UHomeAudioSubsystem::Signal(this,bGood ? EHomeAudioEvent::GoodIllustration : EHomeAudioEvent::Opening);
    }
    else if (!LoadNextLine()) { Finish(); }
    return true;
}

void AHomeStoryDirector::LockPawn(APawn* Pawn)
{
    if (LockedPawn.Get() == Pawn) { return; }
    SetPawnStoryLock(LockedPawn.Get(), false);
    LockedPawn = Pawn;
    SetPawnStoryLock(Pawn, true);
    if (Pawn)
    {
        Pawn->ConsumeMovementInputVector();
        if (auto* Movement = Pawn->GetMovementComponent()) { Movement->StopMovementImmediately(); }
    }
}

bool AHomeStoryDirector::LoadNextLine()
{
    while (ActiveLines.IsValidIndex(++LineIndex))
    {
        CurrentLine = ActiveLines[LineIndex].ToString();
        if (!CurrentLine.TrimStartAndEnd().IsEmpty()) { break; }
    }
    if (!ActiveLines.IsValidIndex(LineIndex)) { return false; }
    ++PageNumber;
    Overlay->SetPageCue(0, 0);
    CharacterEnds.Reset();
    auto Boundaries = FBreakIterator::CreateCharacterBoundaryIterator();
    Boundaries->SetStringRef(CurrentLine);
    Boundaries->ResetToBeginning();
    for (int32 End = Boundaries->MoveToNext(); End != INDEX_NONE; End = Boundaries->MoveToNext())
    {
        CharacterEnds.Add(End);
    }
    bSpecialGlassLine=bWasOpeningScene && CurrentLine.TrimStartAndEnd()==TEXT("！——！——");
    if(bSpecialGlassLine)
    {
        const int32 First=CurrentLine.Find(TEXT("！——"))+3;
        CharacterEnds={First,CurrentLine.Len()};
        if(!bGlassPlayed) UHomeAudioSubsystem::Play2D(this,OpeningGlassSound);
        bGlassPlayed=true;
    }
    RevealedCharacters = 0;
    VisibleText = FText::GetEmpty();
    StageTime = 0.f;
    DrawPanel(PanelProgress);
    if (Illustration == EHomeIllustration::None) OnScenePage.Broadcast(LineIndex);
    return true;
}

void AHomeStoryDirector::Advance()
{
    if (Stage != EHomeDialogueStage::AwaitingClick || (bAutomaticPages && PageCount < 2)) { return; }
    if (!LoadNextLine()) { BeginExit(); return; }
    Stage = EHomeDialogueStage::Typing;
}

void AHomeStoryDirector::SetSkipHeld(bool bDown)
{
    if ((bDown && (!bPermitSkip || !IsReadingPages())) || bSkipHeld == bDown) return;
    HeldTime = 0.f;
    bSkipHeld = bDown;
    UpdateControls();
}

bool AHomeStoryDirector::IsReadingPages() const
{
    return Stage == EHomeDialogueStage::PanelEntering || Stage == EHomeDialogueStage::Typing ||
           Stage == EHomeDialogueStage::AwaitingClick;
}

void AHomeStoryDirector::UpdateControls()
{
    if (Overlay && IsReadingPages())
    {
        Overlay->SetControls(!bAutomaticPages || PageCount >= 2, Stage == EHomeDialogueStage::AwaitingClick,
            bPermitSkip, FMath::Clamp(HeldTime / FMath::Max(.1f, SkipHoldSeconds), 0.f, 1.f));
    }
}

void AHomeStoryDirector::DrawPanel(float Progress)
{
    PanelProgress = FMath::Clamp(Progress, 0.f, 1.f);
    Overlay->SetDialogue(VisibleText, PanelProgress, PanelHeight, BottomOpacity, TopOpacity, FontSize, SubtitlePosition);
}

void AHomeStoryDirector::BeginExit()
{
    Overlay->SetPageCue(0, 0);
    Stage = EHomeDialogueStage::PanelLeaving;
    ExitStart = PanelProgress;
    StageTime = 0.f;
    SetSkipHeld(false);
}

void AHomeStoryDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bPendingOpening) { TryStart(true); return; }
    if (Stage == EHomeDialogueStage::Idle) { return; }
    if (!Controller.IsValid() || !Viewport.IsValid()) { Finish(); return; }
    LockPawn(Controller->GetPawn());
    StageTime += DeltaSeconds;
    if (Illustration != EHomeIllustration::None)
    {
        IllustrationTime += DeltaSeconds;
        Overlay->SetDustTime(IllustrationTime);
    }
    if (bSkipHeld && IsReadingPages())
    {
        HeldTime += DeltaSeconds;
        if (HeldTime >= FMath::Max(0.1f, SkipHoldSeconds))
        {
            UpdateControls();
            BeginExit();
        }
    }
    switch (Stage)
    {
    case EHomeDialogueStage::IllustrationReveal:
    {
        const float Fade = FMath::SmoothStep(0.f,FMath::Max(.05f,IllustrationFadeSeconds),StageTime);
        Overlay->SetBlackout(1.f-Fade);
        if (Fade >= 1.f)
        {
            FInputModeUIOnly Mode;
            Mode.SetWidgetToFocus(InputLayer).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            Controller->SetInputMode(Mode);
            if (LoadNextLine()) Stage = EHomeDialogueStage::PanelEntering;
            else { Stage = EHomeDialogueStage::IllustrationCover; StageTime=0.f; }
        }
        break;
    }
    case EHomeDialogueStage::IllustrationCover:
    {
        const float Fade = FMath::SmoothStep(0.f,FMath::Max(.05f,IllustrationFadeSeconds),StageTime);
        Overlay->SetBlackout(Fade);
        if (Fade >= 1.f)
        {
            if (Illustration == EHomeIllustration::GoodEnding) { Finish(false); return; }
            Illustration = EHomeIllustration::None;
            IllustrationTexture = nullptr;
            Overlay->SetIllustration(nullptr,Illustration);
            bWasOpeningScene = true;
            SetActivePages(Lines);
            Stage = EHomeDialogueStage::OpeningFade;
            StageTime = 0.f;
        }
        break;
    }
    case EHomeDialogueStage::OpeningFade:
    {
        const float T = FMath::Clamp(StageTime / FMath::Max(OpeningFadeSeconds, KINDA_SMALL_NUMBER), 0.f, 1.f);
        Overlay->SetBlackout(1.f - FMath::SmoothStep(0.f, 1.f, T));
        if (T >= 1.f)
        {
            if (!LoadNextLine()) { Finish(); return; }
            Stage = EHomeDialogueStage::PanelEntering;
            // PIE can transfer keyboard focus to its viewport while creating the play window.
            FInputModeUIOnly Mode;
            Mode.SetWidgetToFocus(InputLayer).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            Controller->SetInputMode(Mode);
        }
        break;
    }
    case EHomeDialogueStage::PanelEntering:
        DrawPanel(FMath::SmoothStep(0.f, PanelTime, StageTime));
        if (StageTime >= PanelTime) { Stage = EHomeDialogueStage::Typing; StageTime = 0.f; }
        break;
    case EHomeDialogueStage::Typing:
    {
        const float Interval = bSpecialGlassLine ? FMath::Max(.23f, SecondsPerCharacter) : FMath::Max(0.01f, SecondsPerCharacter);
        if (StageTime >= Interval && RevealedCharacters < CharacterEnds.Num())
        {
            StageTime = FMath::Min(Interval, StageTime - Interval);
            VisibleText = FText::FromString(CurrentLine.Left(CharacterEnds[RevealedCharacters++]));
            if (!bSpecialGlassLine) { UHomeAudioSubsystem::Play2D(this, TypingSound); }
            DrawPanel(1.f);
        }
        if (RevealedCharacters == CharacterEnds.Num())
        {
            Stage = EHomeDialogueStage::AwaitingClick;
            StageTime=0.f;
            if (!bAutomaticPages) Overlay->SetPageCue(PageNumber, PageCount);
        }
        break;
    }
    case EHomeDialogueStage::AwaitingClick:
        if (bAutomaticPages && StageTime>=FMath::Clamp(.85f+.075f*CharacterEnds.Num(),1.15f,2.6f))
        {
            if (LoadNextLine()) Stage=EHomeDialogueStage::Typing;
            else BeginExit();
        }
        break;
    case EHomeDialogueStage::PanelLeaving:
        DrawPanel(ExitStart * (1.f - FMath::SmoothStep(0.f, PanelTime, StageTime)));
        if (StageTime >= PanelTime)
        {
            if (Illustration == EHomeIllustration::None) Finish();
            else { Stage = EHomeDialogueStage::IllustrationCover; StageTime = 0.f; }
        }
        break;
    default: break;
    }
    UpdateControls();
}

void AHomeStoryDirector::AbortPages()
{
    if (Stage!=EHomeDialogueStage::Idle) Finish(false);
}

void AHomeStoryDirector::Finish(bool bNotifyCompleted)
{
    if (InputLayer && Viewport.IsValid()) { Viewport->RemoveViewportWidgetContent(InputLayer.ToSharedRef()); }
    if (HiddenHUD.IsValid()) { HiddenHUD->bShowHUD = true; }
    SetPawnStoryLock(LockedPawn.Get(), false);
    if (Controller.IsValid())
    {
        Controller->SetIgnoreMoveInput(false);
        Controller->SetIgnoreLookInput(false);
        Controller->SetInputMode(FInputModeGameOnly());
        Controller->FlushPressedKeys();
    }
    LockedPawn.Reset();
    HiddenHUD.Reset();
    Illustration = EHomeIllustration::None;
    IllustrationTexture = nullptr;
    InputLayer.Reset();
    Overlay.Reset();
    Controller.Reset();
    Viewport.Reset();
    bPendingOpening = false;
    Stage = EHomeDialogueStage::Idle;
    SetActorTickEnabled(false);
    if (bNotifyCompleted && !IsActorBeingDestroyed() && GetWorld() && !GetWorld()->bIsTearingDown) OnSceneFinished.Broadcast();
}

void AHomeStoryDirector::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Stage != EHomeDialogueStage::Idle) { Finish(); }
    Super::EndPlay(Reason);
}
