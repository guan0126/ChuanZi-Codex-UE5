#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class STextBlock;
class UTexture2D;
enum class EHomeIllustration : uint8;

class SHomeStoryOverlay final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHomeStoryOverlay) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);
    void SetBlackout(float Opacity);
    void SetNarration(bool bNarration);
    void SetIllustration(UTexture2D* Texture, EHomeIllustration Scene);
    void SetDustTime(float Seconds);
    void SetPageCue(int32 Page, int32 Total);
    void SetControls(bool bShowNext, bool bNextReady, bool bShowSkip, float SkipFraction);
    void SetDialogue(const FText& Text, float Visibility, float PanelHeight, float BottomOpacity,
                     float TopOpacity, float FontSize, FVector2D SubtitlePosition);

    virtual void OnArrangeChildren(const FGeometry& Geometry, FArrangedChildren& Children) const override;
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling,
                          FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style,
                          bool bParentEnabled) const override;

private:
    static constexpr float HeaderHeight = 47.f;
    float GetPanelTop(float ScreenHeight) const;
    float ControlScale(FVector2f Screen) const;
    int32 PaintHeader(const FGeometry& Geometry,FSlateWindowElementList& Elements,int32 Layer,float Opacity) const;

    TSharedPtr<STextBlock> Subtitle;
    TSharedPtr<SScrollBox> SubtitleScroll;
    FString PageCue;
    bool bShowSpeaker = true;
    bool bNextVisible = false;
    bool bNextReady = false;
    bool bSkipVisible = false;
    float SkipFill = 0.f;
    FSlateBrush IllustrationBrush;
    FLinearColor FadeColor = FLinearColor::Black;
    float DustTime = 0.f;
    float Blackout = 1.0f;
    float DialogueAlpha = 0.0f;
    float HeightFraction = 0.27f;
    float BottomAlpha = 0.90f;
    float TopAlpha = 0.0f;
    float TextSize = 32.0f;
    FVector2D TextPosition = FVector2D(0.12, 0.43);
};
