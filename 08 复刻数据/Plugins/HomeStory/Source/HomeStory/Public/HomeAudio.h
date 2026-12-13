#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/WorldSubsystem.h"
#include "HomeAudio.generated.h"

class UAudioComponent;
class USoundBase;
class USoundClass;
class USoundMix;

UENUM(BlueprintType)
enum class EHomeTrack : uint8 { Silence, Menu, Opening, Emergence, Chase, Explore, GoodEnding, BadEnding };

enum class EHomeAudioEvent : uint8
{
    Menu, Opening, Bottle, Emergence, Chase, HuntGone, ParentsRoom, Capture, BadCorridor,
    BadZoom, GoodDoor, GoodIllustration, ResultsGood, ResultsBad, BadWake, BadLastPage
};

USTRUCT(BlueprintType)
struct FHomeSoundClip
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="声音", meta=(DisplayName="音频素材")) TObjectPtr<USoundBase> Sound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="声音", meta=(DisplayName="音量倍率",ClampMin="0",UIMax="2")) float Volume=1.f;
};

USTRUCT(BlueprintType)
struct FHomeEffectSetting
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, Category="声音", meta=(DisplayName="用途")) FString Label;
    UPROPERTY(EditAnywhere, AdvancedDisplay, Category="声音", meta=(DisplayName="原始素材（调用索引）")) TObjectPtr<USoundBase> Source;
    UPROPERTY(EditAnywhere, Category="声音", meta=(DisplayName="当前音效与音量")) FHomeSoundClip Clip;
};

UCLASS(BlueprintType, meta=(DisplayName="全游戏声音设置"))
class HOMESTORY_API UHomeAudioPalette : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="背景音乐", meta=(DisplayName="各场景的音乐与音量")) TMap<EHomeTrack,FHomeSoundClip> Music;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="挂画掉落")) FHomeSoundClip Painting;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="爬出地面震动")) FHomeSoundClip Rumble;
    UPROPERTY(EditAnywhere, Category="怪物音效", meta=(DisplayName="挥爪声（随机不连播）")) TArray<FHomeSoundClip> ClawSwings;
    UPROPERTY(EditAnywhere, Category="怪物音效", meta=(DisplayName="家具受击与爬起时的破坏声（共用随机池）")) TArray<FHomeSoundClip> BreakSounds;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="闪灯破碎声（随机）")) TArray<FHomeSoundClip> Bulbs;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="闪灯电流声")) FHomeSoundClip Buzz;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="闪灯音效最短间隔（秒）",ClampMin="0.3")) float FlickerMinInterval=1.25f;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="闪灯音效最长间隔（秒）",ClampMin="0.3")) float FlickerMaxInterval=2.4f;
    UPROPERTY(EditAnywhere, Category="过场音效", meta=(DisplayName="每次电流声时长（秒）",ClampMin="0.1")) float BuzzSeconds=.48f;
    UPROPERTY(EditAnywhere, Category="场景、界面与角色", meta=(TitleProperty="Label",DisplayName="各音效素材与音量")) TArray<FHomeEffectSetting> Effects;
};

UCLASS()
class HOMESTORY_API UHomeAudioSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual bool DoesSupportWorldType(const EWorldType::Type Type) const override;
    static void Signal(const UObject* Context,EHomeAudioEvent Event);
    static void SetVolumes(const UObject* Context,float Master,float Music,float Effects);
    static void PaintingDrop(const UObject* Context,FVector Position);
    static void Flicker(const UObject* Context);
    static void ClawSwing(const UObject* Context, FVector Location);
    static void BreakObjects(const UObject* Context, FVector Location);
    static void RisingDebris(const UObject* Context, FVector Location, bool bFirstCue);
    static void Play2D(const UObject* Context,USoundBase* Sound,float Volume=1.f);
    static FHomeSoundClip Effect(const UObject* Context,USoundBase* Sound);
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category="音乐") EHomeTrack CurrentTrack=EHomeTrack::Silence;
private:
    static UHomeAudioSubsystem* From(const UObject* Context);
    void Handle(EHomeAudioEvent Event);
    void ChangeTrack(EHomeTrack Track,bool Loop,float FadeOut=1.f,float FadeIn=.7f);
    void PlayIteration(float FadeIn);
    void MusicFinished(UAudioComponent* Finished);
    void PlayFlicker();
    enum class EVariationOrder { Shuffle, StartNewCycle, UseRemaining };
    void PlayHuntVariation(const TArray<FHomeSoundClip>& Clips, TArray<TWeakObjectPtr<USoundBase>>& Heard,
        FVector Location, const TCHAR* Event, EVariationOrder Order = EVariationOrder::Shuffle);
    UPROPERTY() TObjectPtr<UHomeAudioPalette> Palette;
    UPROPERTY() TObjectPtr<UAudioComponent> Playing;
    UPROPERTY() TObjectPtr<UAudioComponent> RumbleVoice;
    UPROPERTY() TObjectPtr<USoundMix> MasterMix;
    UPROPERTY() TObjectPtr<USoundClass> MusicClass;
    EHomeTrack Ambient=EHomeTrack::Silence;
    bool bLoop=false, bEncounter=false, bEnding=false;
    int32 LastBulb=INDEX_NONE;
    double NextFlicker=0.;
    TArray<TWeakObjectPtr<USoundBase>> HeardClaws, HeardBreaks;
};

UCLASS()
class HOMESTORY_API UHomeSoundLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Home|声音",meta=(WorldContext="Context"))
    static void PlayHomeStep(const UObject* Context,USoundBase* Sound,FVector Location,float VolumeMultiplier=1.f);
};
