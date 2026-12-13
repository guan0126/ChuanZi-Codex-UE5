#pragma once
#include "Framework/SlateDelegates.h"
#include "Widgets/SCompoundWidget.h"
class UTexture2D;

class SHuntDeathScreen : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHuntDeathScreen) : _ContinueEnabled(true) {}
        SLATE_ARGUMENT(bool, ContinueEnabled)
        SLATE_EVENT(FOnClicked, OnContinue)
        SLATE_EVENT(FOnClicked, OnMainMenu)
        SLATE_EVENT(FOnClicked, OnSettings)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    void Update(float Edge, float Background, bool ShowMenu, UTexture2D* Ghost=nullptr, float GhostAlpha=0.f,
        FVector2f ShakeOffset=FVector2f::ZeroVector, float ShakeRoll=0.f);
    virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Clip,FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle& Style,bool Enabled) const override;
private:
    TSharedPtr<SWidget> Menu;
    FSlateBrush GhostBrush;
    float GhostOpacity=0.f;
    FVector2f GhostOffset=FVector2f::ZeroVector;
    float GhostRoll=0.f;
    bool bMaskOriginalPortrait=false;
    float EdgeAlpha=0, BackgroundAlpha=0;
};
