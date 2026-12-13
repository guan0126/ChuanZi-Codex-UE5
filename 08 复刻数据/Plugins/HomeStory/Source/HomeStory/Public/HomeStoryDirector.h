#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HomeStoryDirector.generated.h"

class USoundBase;
class UGameViewportClient;
class SHomeStoryOverlay;
class SHomeStoryInput;
class AHUD;
class UHomeAdventureUI;
class UTexture2D;

UENUM(BlueprintType)
enum class EHomeIllustration : uint8 { None, Prologue, GoodEnding };

UENUM(BlueprintType)
enum class EHomeDialogueStage : uint8
{
    Idle, OpeningFade, PanelEntering, Typing, AwaitingClick, PanelLeaving, IllustrationReveal, IllustrationCover
};

UCLASS(Blueprintable, meta=(DisplayName="场景剧情对话"))
class HOMESTORY_API AHomeStoryDirector : public AActor
{
    GENERATED_BODY()
public:
    AHomeStoryDirector();
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|内容", meta=(DisplayName="剧情对话文本", MultiLine="true", ToolTip="按数组顺序播放，每个元素是一段字幕。"))
    TArray<FText> Lines;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|插画", meta=(DisplayName="序章插画对白",MultiLine="true"))
    TArray<FText> PrologueLines;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|插画", meta=(DisplayName="好结局插画对白",MultiLine="true"))
    TArray<FText> GoodEndingLines;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|插画", meta=(DisplayName="插画渐变时长",ClampMin="0.05",Units="s"))
    float IllustrationFadeSeconds = 1.45f;
    UPROPERTY(Transient, BlueprintReadOnly, Category="剧情") EHomeIllustration Illustration = EHomeIllustration::None;
    bool PlayGoodIllustration();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|开场", meta=(DisplayName="进入关卡时自动播放"))
    bool bPlayOnBeginPlay = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|开场", meta=(DisplayName="黑幕淡出时长（秒）", ClampMin="0", UIMax="6"))
    float OpeningFadeSeconds = 1.8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|对话框", meta=(DisplayName="对话框高度（屏高比例）", ClampMin="0.05", ClampMax="1"))
    float PanelHeight = 0.27f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|对话框", meta=(DisplayName="底部不透明度", ClampMin="0", ClampMax="1", ToolTip="0 完全透明，1 完全不透明。"))
    float BottomOpacity = 0.90f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|对话框", meta=(DisplayName="顶部不透明度", ClampMin="0", ClampMax="1", ToolTip="0 完全透明，1 完全不透明。"))
    float TopOpacity = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="界面|交互提示", meta=(DisplayName="交互鼠标图标大小（像素）", ClampMin="1", UIMax="192", ToolTip="场景交互与衣柜「离开」共用的鼠标图标可见高度（含轮廓），单位为屏幕像素。宽度按原图比例缩放。"))
    float InteractionMouseIconSize = 50.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|字幕", meta=(DisplayName="字幕字号", ClampMin="1", UIMax="96"))
    float FontSize = 30.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|字幕", meta=(DisplayName="字幕位置（框内比例）", ClampMin="0", ClampMax="1", ToolTip="从对话框左上角计算，X 向右，Y 向下。"))
    FVector2D SubtitlePosition = FVector2D(0.12, 0.43);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|字幕", meta=(DisplayName="每字间隔（秒）", ClampMin="0.01", UIMax="0.3"))
    float SecondsPerCharacter = 0.08f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|字幕", meta=(DisplayName="逐字音效"))
    TObjectPtr<USoundBase> TypingSound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|字幕", meta=(DisplayName="跳过所需长按时长（秒）", ClampMin="0.1", UIMax="3"))
    float SkipHoldSeconds = 0.8f;

    UFUNCTION(BlueprintCallable, Category="剧情", meta=(DisplayName="播放场景对话"))
    void PlayDialogue();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="界面") TObjectPtr<UHomeAdventureUI> Presentation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="剧情|开场") TObjectPtr<USoundBase> OpeningGlassSound;
    UFUNCTION(BlueprintCallable, Category="剧情") bool PlayPages(const TArray<FText>& Pages, bool bAutomatic=false, bool bAllowSinglePageSkip=false);
    void AbortPages();
    DECLARE_MULTICAST_DELEGATE_OneParam(FPageStarted,int32);
    DECLARE_MULTICAST_DELEGATE(FSceneEnded);
    FPageStarted OnScenePage;
    FSceneEnded OnSceneFinished;
    bool bWasOpeningScene = false;
    UPROPERTY(Transient, BlueprintReadOnly, Category="剧情")
    EHomeDialogueStage Stage = EHomeDialogueStage::Idle;
    UPROPERTY(Transient, BlueprintReadOnly, Category="剧情")
    int32 LineIndex = INDEX_NONE;
    UPROPERTY(Transient, BlueprintReadOnly, Category="剧情")
    int32 RevealedCharacters = 0;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    friend class SHomeStoryInput;
    bool TryStart(bool bOpening, EHomeIllustration Book = EHomeIllustration::None);
    void SetActivePages(const TArray<FText>& Pages);
    UPROPERTY(Transient) TObjectPtr<UTexture2D> IllustrationTexture;
    float IllustrationTime = 0.f;
    void LockPawn(APawn* Pawn);
    bool LoadNextLine();
    void Advance();
    void SetSkipHeld(bool bDown);
    bool IsReadingPages() const;
    void UpdateControls();
    void BeginExit();
    void Finish(bool bNotifyCompleted=true);
    void DrawPanel(float Progress);
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<APawn> LockedPawn;
    TWeakObjectPtr<AHUD> HiddenHUD;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SHomeStoryInput> InputLayer;
    TSharedPtr<SHomeStoryOverlay> Overlay;
    TArray<int32> CharacterEnds;
    FString CurrentLine;
    FText VisibleText;
    int32 PageNumber = 0;
    int32 PageCount = 0;
    float StageTime = 0.f;
    float HeldTime = 0.f;
    float PanelProgress = 0.f;
    float ExitStart = 1.f;
    bool bSkipHeld = false;
    bool bPendingOpening = false;
    bool bAutomaticPages = false;
    bool bPermitSkip = false;
    bool bSpecialGlassLine = false;
    bool bGlassPlayed = false;
    UPROPERTY(Transient) TArray<FText> ActiveLines;
};
