#include "HomeMenu.h"
#include "HomeMenuScreen.h"
#include "HomeLoading.h"
#include "HomeAdventureDirector.h"
#include "HomeAdventureUI.h"
#include "HomeAudio.h"
#include "HomeHuntDirector.h"
#include "HomeStoryDirector.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

namespace
{
const TCHAR* MenuMap=TEXT("/Game/HearthHouse/Maps/L_HomeMenu");
const TCHAR* PlayMap=TEXT("/Game/HearthHouse/Maps/L_HomeEscape");
class FHomePauseKeys final : public IInputProcessor
{
public:
    explicit FHomePauseKeys(UHomeMenuSubsystem* InMenu):Menu(InMenu){}
    virtual void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override {}
    virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& Event) override
    {return Menu.IsValid() && Menu->PauseKey(Event.GetKey(),Event.IsRepeat());}
private:
    TWeakObjectPtr<UHomeMenuSubsystem> Menu;
};
}

AHomeMenuMode::AHomeMenuMode()
{
    DefaultPawnClass=nullptr;HUDClass=nullptr;SpectatorClass=nullptr;bStartPlayersAsSpectators=true;
}

bool UHomeMenuSubsystem::DoesSupportWorldType(EWorldType::Type Type) const
{
    return Type==EWorldType::Game || Type==EWorldType::PIE;
}
UHomeMenuSubsystem* UHomeMenuSubsystem::ForWorld(const UObject* Context)
{
    UWorld* World=Context?Context->GetWorld():nullptr;
    return World?World->GetSubsystem<UHomeMenuSubsystem>():nullptr;
}

void UHomeMenuSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    const FString Level=UGameplayStatics::GetCurrentLevelName(&World,true);
    bMainWorld=Level==TEXT("L_HomeMenu");
    bHomeWorld=Level==TEXT("L_HomeEscape");
    if((!bMainWorld&&!bHomeWorld)||World.GetNetMode()==NM_DedicatedServer)return;
    FString Test;
    FParse::Value(FCommandLine::Get(),TEXT("HomeAdventureTestSlot="),Test);
    const FString Suffix=FPaths::MakeValidFileName(Test);
    ProfileSlot=Test.IsEmpty()?TEXT("HomeEscape_Menu_v1"):TEXT("HomeEscape_Menu_Test_")+Suffix;
    AdventureSlot=Test.IsEmpty()?TEXT("HomeEscape_Adventure_v1"):TEXT("HomeEscape_Test_")+Suffix;
    Profile=Cast<UHomeMenuProfile>(UGameplayStatics::LoadGameFromSlot(ProfileSlot,0));
    if(!Profile)Profile=CastChecked<UHomeMenuProfile>(UGameplayStatics::CreateSaveGameObject(UHomeMenuProfile::StaticClass()));
    if(bMainWorld)
    {
        Artwork=LoadObject<UTexture2D>(nullptr,TEXT("/Game/HearthHouse/Presentation/T_Menu.T_Menu"));
        LoadingArtwork=LoadObject<UTexture2D>(nullptr,TEXT("/Game/HearthHouse/Presentation/T_Loading.T_Loading"));
    }
    if(GEngine){OriginalMaxFPS=GEngine->GetMaxFPS();OriginalGamma=GEngine->DisplayGamma;bGraphicsApplied=true;}
    ApplySettings();
}

void UHomeMenuSubsystem::FindControllers()
{
    if(!Story.IsValid())for(TActorIterator<AHomeStoryDirector> It(GetWorld());It;++It){Story=*It;break;}
    if(!Hunt.IsValid())for(TActorIterator<AHomeHuntDirector> It(GetWorld());It;++It){Hunt=*It;break;}
}

void UHomeMenuSubsystem::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Profile || bTravel || !FSlateApplication::IsInitialized() || !GetWorld()->GetFirstPlayerController())return;
    if(!Viewport.IsValid())Viewport=GetWorld()->GetGameViewport();
    if(!Viewport.IsValid())return;
    if(!bEntrySet)
    {
        bEntrySet=true;
        Keys=MakeShared<FHomePauseKeys>(this);
        FSlateApplication::Get().RegisterInputPreProcessor(Keys,0);
        if(bMainWorld){Show(EHomeMenuPage::Main);UHomeAudioSubsystem::Signal(this,EHomeAudioEvent::Menu);}
    }
    if(!bHomeWorld || Current!=EHomeMenuPage::None)return;
    FindControllers();
    if(!Story.IsValid()||!Story->Presentation)return;
    const EHomeModal Modal=Story->Presentation->Modal;
    if(Modal==EHomeModal::GoodEnding||Modal==EHomeModal::BadEnding)
        Show(Modal==EHomeModal::GoodEnding?EHomeMenuPage::Good:EHomeMenuPage::Bad);
}

bool UHomeMenuSubsystem::PauseKey(const FKey& Key,bool bRepeat)
{
    const bool bPIE=GetWorld()->WorldType==EWorldType::PIE;
    if((Key!=EKeys::Escape && !(bPIE&&Key==EKeys::P)) || !Viewport.IsValid() || bTravel)return false;
    if(bPIE)
    {
        const TSharedPtr<SViewport> GameView=Viewport->GetGameViewportWidget();
        // In embedded PIE the editor and level share a window. Only consume P/Esc if the game actually owns focus.
        if(!GameView || !GameView->HasAnyUserFocusOrFocusedDescendants())
        {
            auto Focus=FSlateApplication::Get().GetUserFocusedWidget(0);
            if(!Focus || !Viewport->GetWindow().IsValid() || FSlateApplication::Get().FindWidgetWindow(Focus.ToSharedRef())!=Viewport->GetWindow())
                return false;
            if(!Widget.IsValid() || !Widget->HasAnyUserFocusOrFocusedDescendants())
                if(!GameView || FSlateApplication::Get().GetActiveTopLevelWindow()!=Viewport->GetWindow() ||
                   (!Story.IsValid() || (Story->Stage==EHomeDialogueStage::Idle && (!Story->Presentation||Story->Presentation->Modal==EHomeModal::None))))
                    return false;
        }
    }
    if(bRepeat)return true;
    if(const auto* Loading=GetWorld()->GetGameInstance()->GetSubsystem<UHomeLoading>(); Loading && Loading->IsActive())return true;
    if(Current!=EHomeMenuPage::None){Back();return true;}
    if(!bHomeWorld)return false;
    FindControllers();
    UHomeAdventureUI* UI=Story.IsValid()?Story->Presentation.Get():nullptr;
    if(UI && UI->Modal!=EHomeModal::None)
    {
        if(UI->Modal==EHomeModal::Map || UI->Modal==EHomeModal::Keypad)UI->CloseModal();
        return true;
    }
    if(Hunt.IsValid() && Hunt->Phase==EHomeHuntPhase::Dead)return false;
    Show(EHomeMenuPage::Pause);return true;
}

void UHomeMenuSubsystem::Show(EHomeMenuPage Page)
{
    if(!Profile || bTravel || Page==EHomeMenuPage::None || !FSlateApplication::IsInitialized())return;
    APlayerController* PC=GetWorld()->GetFirstPlayerController();
    if(!Viewport.IsValid())Viewport=GetWorld()->GetGameViewport();
    if(!PC || !Viewport.IsValid())return;
    if(Page==EHomeMenuPage::Death) FindControllers();
    if(Page==EHomeMenuPage::Settings||Page==EHomeMenuPage::Credits)ParentPage=Current;
    if(Page==EHomeMenuPage::Pause && Current==EHomeMenuPage::None)
    {
        bSavedCursor=PC->bShowMouseCursor;
        PreviousFocus=FSlateApplication::Get().GetUserFocusedWidget(0);
        bHadUIFocus=(Story.IsValid() && Story->Stage!=EHomeDialogueStage::Idle) ||
            (PreviousFocus.IsValid() && Viewport->GetGameViewportWidget().IsValid() && !Viewport->GetGameViewportWidget()->HasKeyboardFocus());
        bPauseOwned=!UGameplayStatics::IsGamePaused(this)&&UGameplayStatics::SetGamePaused(this,true);
    }
    const bool bNewResult=(Page==EHomeMenuPage::Good||Page==EHomeMenuPage::Bad) &&
        (Current!=EHomeMenuPage::Settings && Current!=Page);
    Current=Page;
    if(!Widget){SAssignNew(Widget,SHomeMenu).Owner(this);Viewport->AddViewportWidgetContent(Widget.ToSharedRef(),20000);}
    else Widget->Refresh();
    PC->FlushPressedKeys();
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(Widget).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
    if(bNewResult)UHomeAudioSubsystem::Signal(this,Page==EHomeMenuPage::Good?EHomeAudioEvent::ResultsGood:EHomeAudioEvent::ResultsBad);
}

void UHomeMenuSubsystem::ResumePlay()
{
    if(Viewport.IsValid()&&Widget)Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
    Widget.Reset();Current=EHomeMenuPage::None;
    if(bPauseOwned)UGameplayStatics::SetGamePaused(this,false);
    bPauseOwned=false;
    if(auto* PC=GetWorld()->GetFirstPlayerController())
    {
        if(bHadUIFocus&&PreviousFocus.IsValid())
        {
            FInputModeUIOnly Mode;Mode.SetWidgetToFocus(PreviousFocus.Pin()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            PC->SetInputMode(Mode);
        }
        else PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor=bSavedCursor;PC->FlushPressedKeys();
    }
    PreviousFocus.Reset();
}

void UHomeMenuSubsystem::Back()
{
    if(Current==EHomeMenuPage::Settings||Current==EHomeMenuPage::Credits)
    {
        if(Current==EHomeMenuPage::Settings)SaveProfile();
        Show(ParentPage);return;
    }
    if(Current==EHomeMenuPage::Pause)ResumePlay();
}

void UHomeMenuSubsystem::Travel(const TCHAR* Map,const TCHAR* Options)
{
    if(bTravel)return;
    bTravel=true;
    if(bPauseOwned){UGameplayStatics::SetGamePaused(this,false);bPauseOwned=false;}
    if(auto* PC=GetWorld()->GetFirstPlayerController()){PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;PC->FlushPressedKeys();}
    if(bMainWorld && FCString::Strcmp(Map,PlayMap)==0)
    {
        auto* Loading=GetWorld()->GetGameInstance()->GetSubsystem<UHomeLoading>();
        if(Loading && Loading->Begin(FName(Map),Options,LoadingArtwork))return;
    }
    UGameplayStatics::OpenLevel(this,FName(Map),true,Options);
}

void UHomeMenuSubsystem::RestoreAfterFailedTravel()
{
    if(!bMainWorld)return;
    bTravel=false;
    Show(EHomeMenuPage::Main);
}

void UHomeMenuSubsystem::ReturnToMenu()
{
    Travel(MenuMap,TEXT(""));
}

void UHomeMenuSubsystem::StartNewGame()
{
    if(bTravel||!Profile)return;
    if(UGameplayStatics::DoesSaveGameExist(AdventureSlot,0)&&!UGameplayStatics::DeleteGameInSlot(AdventureSlot,0))
    {UE_LOG(LogTemp,Error,TEXT("HomeEscape could not reset adventure checkpoint"));return;}
    if(auto* CP=GetWorld()->GetGameInstance()->GetSubsystem<UHomeHuntCheckpoint>())CP->bAvailable=false;
    Profile->bStarted=true;SaveProfile();Travel(PlayMap,TEXT("HomeNewGame"));
}

bool UHomeMenuSubsystem::HasDeathCheckpoint() const
{
    return Hunt.IsValid() && Hunt->CanContinueAfterDeath();
}

void UHomeMenuSubsystem::ContinueGame()
{
    if(!Profile||bTravel)return;
    if(Current==EHomeMenuPage::Death)
    {
        if(HasDeathCheckpoint()) Travel(PlayMap,TEXT("HomeHuntRetry"));
        return;
    }
    if(!Profile->bStarted)return;
    auto* Checkpoint=Cast<UHomeAdventureSave>(UGameplayStatics::LoadGameFromSlot(AdventureSlot,0));
    if(Checkpoint&&Checkpoint->Version==1&&Checkpoint->bCompleted)
    {
        Show(Checkpoint->bGood?EHomeMenuPage::Good:EHomeMenuPage::Bad);return;
    }
    Travel(PlayMap,Checkpoint&&Checkpoint->Version==1?TEXT("HomeContinue"):TEXT("HomeNewGame"));
}

void UHomeMenuSubsystem::Quit()
{
    SaveProfile();
    UKismetSystemLibrary::QuitGame(this,GetWorld()->GetFirstPlayerController(),EQuitPreference::Quit,false);
}

void UHomeMenuSubsystem::ApplySettings()
{
    if(!Profile || !GEngine)return;
    ApplyAudioSettings();
    GEngine->DisplayGamma=FMath::Clamp(OriginalGamma*Profile->Brightness,1.2f,3.6f);
    GEngine->SetMaxFPS(Profile->FrameLimit);
}
void UHomeMenuSubsystem::ApplyAudioSettings()
{
    UHomeAudioSubsystem::SetVolumes(this, Profile->Master, Profile->MusicVolume, Profile->EffectsVolume);
}
void UHomeMenuSubsystem::SetMaster(float Value)
{Profile->Master=FMath::Clamp(Value,0.f,1.f);ApplyAudioSettings();}
void UHomeMenuSubsystem::SetMusicVolume(float Value)
{Profile->MusicVolume=FMath::Clamp(Value,0.f,1.f);ApplyAudioSettings();}
void UHomeMenuSubsystem::SetEffectsVolume(float Value)
{Profile->EffectsVolume=FMath::Clamp(Value,0.f,1.f);ApplyAudioSettings();}
void UHomeMenuSubsystem::SetBrightness(float Value)
{Profile->Brightness=FMath::Clamp(Value,.65f,1.45f);if(GEngine)GEngine->DisplayGamma=FMath::Clamp(OriginalGamma*Profile->Brightness,1.2f,3.6f);}
void UHomeMenuSubsystem::SetFrameLimit(int32 Value)
{if(Value==30||Value==60||Value==120){Profile->FrameLimit=Value;if(GEngine)GEngine->SetMaxFPS(Value);SaveProfile();}}
void UHomeMenuSubsystem::RestoreDefaultSettings()
{
    if(!Profile)return;
    const UHomeMenuProfile* Defaults=GetDefault<UHomeMenuProfile>();
    Profile->Master=Defaults->Master;
    Profile->MusicVolume=Defaults->MusicVolume;
    Profile->EffectsVolume=Defaults->EffectsVolume;
    Profile->Brightness=Defaults->Brightness;
    Profile->FrameLimit=Defaults->FrameLimit;
    ApplySettings();
    SaveProfile();
}
void UHomeMenuSubsystem::SaveProfile()
{if(Profile&&!UGameplayStatics::SaveGameToSlot(Profile,ProfileSlot,0))UE_LOG(LogTemp,Warning,TEXT("HomeEscape menu settings could not be saved"));}
void UHomeMenuSubsystem::Deinitialize()
{
    if(Keys&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(Keys);
    if(Widget&&Viewport.IsValid())Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
    Keys.Reset();Widget.Reset();PreviousFocus.Reset();
    if(bGraphicsApplied && GEngine){GEngine->DisplayGamma=OriginalGamma;GEngine->SetMaxFPS(OriginalMaxFPS);}
    Super::Deinitialize();
}
