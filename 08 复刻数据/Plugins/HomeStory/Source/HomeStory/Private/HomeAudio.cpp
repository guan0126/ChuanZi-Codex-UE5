#include "HomeAudio.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

DEFINE_LOG_CATEGORY_STATIC(LogHomeAudio,Log,All);

UHomeAudioSubsystem* UHomeAudioSubsystem::From(const UObject* Context)
{
    UWorld* World=Context && GEngine ? GEngine->GetWorldFromContextObject(Context,EGetWorldErrorMode::ReturnNull) : nullptr;
    return World ? World->GetSubsystem<UHomeAudioSubsystem>() : nullptr;
}

bool UHomeAudioSubsystem::DoesSupportWorldType(const EWorldType::Type Type) const
{
    return Type==EWorldType::Game || Type==EWorldType::PIE || Type==EWorldType::GamePreview;
}

void UHomeAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Palette=LoadObject<UHomeAudioPalette>(nullptr,TEXT("/Game/HearthHouse/Audio/DA_HomeAudio.DA_HomeAudio"));
    MasterMix=NewObject<USoundMix>(this);
    MusicClass=LoadObject<USoundClass>(nullptr,TEXT("/Game/HearthHouse/Audio/SC_HomeMusic.SC_HomeMusic"));
}

void UHomeAudioSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    UGameplayStatics::PushSoundMixModifier(this,MasterMix);
    if(UGameplayStatics::GetCurrentLevelName(this)==TEXT("L_HomeMenu")) Handle(EHomeAudioEvent::Menu);
}

void UHomeAudioSubsystem::Deinitialize()
{
    if(Playing)
    {
        Playing->OnAudioFinishedNative.RemoveAll(this);
        Playing->Stop();
        Playing=nullptr;
    }
    if(MasterMix) UGameplayStatics::PopSoundMixModifier(this,MasterMix);
    Super::Deinitialize();
}

void UHomeAudioSubsystem::SetVolumes(const UObject* Context,float Master,float Music,float Effects)
{
    auto* Audio=From(Context);
    if (!Audio) return;
    // Gameplay effects use the project's default sound class tree. Music has its own root.
    if (auto* EffectsClass=GetDefault<UAudioSettings>()->GetDefaultSoundClass())
        UGameplayStatics::SetSoundMixClassOverride(Context,Audio->MasterMix,EffectsClass,Master*Effects,1.f,.06f,true);
    if (Audio->MusicClass)
        UGameplayStatics::SetSoundMixClassOverride(Context,Audio->MasterMix,Audio->MusicClass,Master*Music,1.f,.06f,true);
}

FHomeSoundClip UHomeAudioSubsystem::Effect(const UObject* Context,USoundBase* Sound)
{
    if(const auto* Audio=From(Context); Audio && Audio->Palette && Sound)
        for(const auto& Row:Audio->Palette->Effects)
            if(Row.Source==Sound) return Row.Clip;
    FHomeSoundClip Original; Original.Sound=Sound;
    return Original;
}

void UHomeAudioSubsystem::Play2D(const UObject* Context,USoundBase* Sound,float Volume)
{
    const auto Clip=Effect(Context,Sound);
    if(Clip.Sound && Clip.Volume>0.f) UGameplayStatics::PlaySound2D(Context,Clip.Sound,Volume*Clip.Volume);
}

void UHomeSoundLibrary::PlayHomeStep(const UObject* Context,USoundBase* Sound,FVector Location,float VolumeMultiplier)
{
    const auto Clip=UHomeAudioSubsystem::Effect(Context,Sound);
    if(Clip.Sound && Clip.Volume>0.f) UGameplayStatics::PlaySoundAtLocation(Context,Clip.Sound,Location,VolumeMultiplier*Clip.Volume);
}

void UHomeAudioSubsystem::PaintingDrop(const UObject* Context,FVector Position)
{
    const auto* Audio=From(Context);
    if(!Audio || !Audio->Palette) return;
    const auto& Clip=Audio->Palette->Painting;
    if(Clip.Sound && Clip.Volume>0.f) UGameplayStatics::PlaySoundAtLocation(Context,Clip.Sound,Position,Clip.Volume);
}

void UHomeAudioSubsystem::Flicker(const UObject* Context)
{
    if(auto* Audio=From(Context)) Audio->PlayFlicker();
}

void UHomeAudioSubsystem::PlayHuntVariation(const TArray<FHomeSoundClip>& Clips,
    TArray<TWeakObjectPtr<USoundBase>>& Heard, FVector Location, const TCHAR* Event, EVariationOrder Order)
{
    TArray<const FHomeSoundClip*, TInlineAllocator<4>> Enabled, Available;
    for (const FHomeSoundClip& Clip : Clips)
    {
        if (!Clip.Sound || Clip.Volume <= 0.f) continue;
        if (Enabled.ContainsByPredicate([&Clip](const FHomeSoundClip* Other) { return Other->Sound == Clip.Sound; })) continue;
        Enabled.Add(&Clip);
        if (!Heard.Contains(Clip.Sound.Get())) Available.Add(&Clip);
    }
    if (Enabled.IsEmpty() || (Available.IsEmpty() && Order == EVariationOrder::UseRemaining)) return;
    if (Available.IsEmpty() || Order == EVariationOrder::StartNewCycle)
    {
        const USoundBase* Last = Heard.IsEmpty() ? nullptr : Heard.Last().Get();
        Heard.Reset();
        Available.Reset();
        for (const FHomeSoundClip* Clip : Enabled)
            if (Enabled.Num() == 1 || Clip->Sound != Last) Available.Add(Clip);
    }
    const FHomeSoundClip& Pick = *Available[FMath::RandHelper(Available.Num())];
    Heard.Add(Pick.Sound.Get());
    UGameplayStatics::PlaySoundAtLocation(this, Pick.Sound, Location, Pick.Volume);
    UE_LOG(LogHomeAudio, Verbose, TEXT("Hunt sound %s: %s"), Event, *Pick.Sound->GetName());
}

void UHomeAudioSubsystem::ClawSwing(const UObject* Context, FVector Location)
{
    if (auto* Audio = From(Context); Audio && Audio->Palette)
        Audio->PlayHuntVariation(Audio->Palette->ClawSwings, Audio->HeardClaws, Location, TEXT("Claw"));
}

void UHomeAudioSubsystem::BreakObjects(const UObject* Context, FVector Location)
{
    if (auto* Audio = From(Context); Audio && Audio->Palette)
        Audio->PlayHuntVariation(Audio->Palette->BreakSounds, Audio->HeardBreaks, Location, TEXT("Furniture"));
}

void UHomeAudioSubsystem::RisingDebris(const UObject* Context, FVector Location, bool bFirstCue)
{
    if (auto* Audio = From(Context); Audio && Audio->Palette)
        Audio->PlayHuntVariation(Audio->Palette->BreakSounds, Audio->HeardBreaks, Location, TEXT("Rise"),
            bFirstCue ? EVariationOrder::StartNewCycle : EVariationOrder::UseRemaining);
}

void UHomeAudioSubsystem::PlayFlicker()
{
    if(!Palette || GetWorld()->GetTimeSeconds()<NextFlicker) return;
    const float Minimum=FMath::Max(.3f,Palette->FlickerMinInterval);
    NextFlicker=GetWorld()->GetTimeSeconds()+FMath::FRandRange(Minimum,FMath::Max(Minimum,Palette->FlickerMaxInterval));
    const int32 Count=Palette->Bulbs.Num();
    if(Count)
    {
        LastBulb=Count==1 ? 0 : (LastBulb==INDEX_NONE ? FMath::RandRange(0,Count-1) : (LastBulb+FMath::RandRange(1,Count-1))%Count);
        const auto& Clip=Palette->Bulbs[LastBulb];
        if(Clip.Sound && Clip.Volume>0.f) UGameplayStatics::PlaySound2D(this,Clip.Sound,Clip.Volume);
    }
    if(Palette->Buzz.Sound && Palette->Buzz.Volume>0.f)
        if(auto* Component=UGameplayStatics::SpawnSound2D(this,Palette->Buzz.Sound,Palette->Buzz.Volume))
            Component->FadeOut(FMath::Max(.1f,Palette->BuzzSeconds),0.f);
}

void UHomeAudioSubsystem::Signal(const UObject* Context,EHomeAudioEvent Event)
{
    if(auto* Audio=From(Context)) Audio->Handle(Event);
}

void UHomeAudioSubsystem::Handle(EHomeAudioEvent Event)
{
    if(IsValid(RumbleVoice) && (Event==EHomeAudioEvent::Chase || Event==EHomeAudioEvent::Capture || Event==EHomeAudioEvent::HuntGone))
    {
        RumbleVoice->FadeOut(.45f,0.f);
        RumbleVoice=nullptr;
    }
    switch(Event)
    {
    case EHomeAudioEvent::Menu:
        ChangeTrack(EHomeTrack::Menu,true); break;
    case EHomeAudioEvent::Opening:
        Ambient=EHomeTrack::Opening;
        if(!bEncounter && !bEnding) ChangeTrack(Ambient,true,1.f,2.f);
        break;
    case EHomeAudioEvent::Bottle:
    case EHomeAudioEvent::ParentsRoom:
        Ambient=Event==EHomeAudioEvent::Bottle ? EHomeTrack::Silence : EHomeTrack::Explore;
        if(!bEncounter && !bEnding) ChangeTrack(Ambient,true,1.55f);
        break;
    case EHomeAudioEvent::Emergence:
        if(bEnding || (bEncounter && CurrentTrack==EHomeTrack::Emergence)) break;
        bEncounter=true;
        ChangeTrack(EHomeTrack::Emergence,false,.28f,.06f);
        if(Palette && Palette->Rumble.Sound && Palette->Rumble.Volume>0.f)
            RumbleVoice=UGameplayStatics::SpawnSound2D(this,Palette->Rumble.Sound,Palette->Rumble.Volume);
        break;
    case EHomeAudioEvent::Chase:
        if(!bEnding){ bEncounter=true; ChangeTrack(EHomeTrack::Chase,true,.4f,.28f); }
        break;
    case EHomeAudioEvent::HuntGone:
        bEncounter=false;
        if(!bEnding) ChangeTrack(Ambient,true,2.f,1.5f);
        break;
    case EHomeAudioEvent::Capture:
    case EHomeAudioEvent::BadCorridor:
    case EHomeAudioEvent::GoodDoor:
        bEnding=true;
        ChangeTrack(EHomeTrack::Silence,false,Event==EHomeAudioEvent::Capture ? .12f : 1.5f);
        break;
    case EHomeAudioEvent::BadZoom:
        bEnding=true; ChangeTrack(EHomeTrack::BadEnding,false,.9f,.4f); break;
    case EHomeAudioEvent::BadWake:
        bEnding=true; ChangeTrack(EHomeTrack::Opening,true,1.f,1.f); break;
    case EHomeAudioEvent::BadLastPage:
        ChangeTrack(EHomeTrack::Silence,false,1.5f); break;
    case EHomeAudioEvent::GoodIllustration:
        bEnding=true; ChangeTrack(EHomeTrack::GoodEnding,true,.9f,1.2f); break;
    case EHomeAudioEvent::ResultsGood:
    case EHomeAudioEvent::ResultsBad:
        if(CurrentTrack==EHomeTrack::Menu)
        {
            ChangeTrack(EHomeTrack::Silence,false,.65f);
            break;
        }
        bLoop=false;
        UE_LOG(LogHomeAudio,Log,TEXT("Finish current ending music iteration: %s"),*UEnum::GetValueAsString(CurrentTrack));
        break;
    }
}

void UHomeAudioSubsystem::ChangeTrack(EHomeTrack Track,bool Loop,float FadeOut,float FadeIn)
{
    bLoop=Loop && Track!=EHomeTrack::Silence;
    if(CurrentTrack==Track) return;
    if(Playing)
    {
        Playing->OnAudioFinishedNative.RemoveAll(this);
        Playing->FadeOut(FadeOut,0.f);
        Playing=nullptr;
    }
    CurrentTrack=Track;
    UE_LOG(LogHomeAudio,Log,TEXT("Selected %s, repeat=%d"),*UEnum::GetValueAsString(Track),int32(bLoop));
    if(Track!=EHomeTrack::Silence) PlayIteration(FadeIn);
}

void UHomeAudioSubsystem::PlayIteration(float FadeIn)
{
    const FHomeSoundClip* Clip=Palette ? Palette->Music.Find(CurrentTrack) : nullptr;
    if(!Clip || !Clip->Sound || Clip->Volume<=0.f) return;
    Playing=UGameplayStatics::CreateSound2D(this,Clip->Sound,Clip->Volume);
    if(!Playing) return;
    Playing->SoundClassOverride=MusicClass;
    Playing->OnAudioFinishedNative.AddUObject(this,&UHomeAudioSubsystem::MusicFinished);
    if(FadeIn>0.f) Playing->FadeIn(FadeIn);
    else Playing->Play();
}

void UHomeAudioSubsystem::MusicFinished(UAudioComponent* Finished)
{
    if(Playing!=Finished) return;
    Playing=nullptr;
    if(bLoop && !GetWorld()->bIsTearingDown) PlayIteration(0.f);
}
