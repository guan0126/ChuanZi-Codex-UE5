#include "SHomeStoryOverlay.h"
#include "HomeStoryDirector.h"
#include "HomeUIFont.h"
#include "HomeCoverArt.h"
#include "Engine/Texture2D.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/ArrangedChildren.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

void SHomeStoryOverlay::Construct(const FArguments& InArgs)
{
    SetVisibility(EVisibility::HitTestInvisible);
    SetClipping(EWidgetClipping::ClipToBounds);
    ChildSlot
    [
        SAssignNew(SubtitleScroll, SScrollBox)
        .Visibility(EVisibility::HitTestInvisible)
        .ScrollBarVisibility(EVisibility::Collapsed)
        .AllowOverscroll(EAllowOverscroll::No)
        .ConsumeMouseWheel(EConsumeMouseWheel::Never)
        + SScrollBox::Slot()
        .HAlign(HAlign_Fill)
        [
            SAssignNew(Subtitle, STextBlock)
            .Visibility(EVisibility::HitTestInvisible)
            .Font(HomeUIFont(TextSize))
            .ColorAndOpacity(FLinearColor(0.97f, 0.965f, 0.94f))
            .ShadowOffset(FVector2D(1.0, 1.0))
            .ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f))
            .AutoWrapText(true)
            .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
            .Justification(ETextJustify::Left)
        ]
    ];
}

void SHomeStoryOverlay::SetIllustration(UTexture2D* Texture, EHomeIllustration Scene)
{
    IllustrationBrush.SetResourceObject(Texture);
    if (Texture)
    {
        const FIntPoint Size = Texture->GetImportedSize();
        IllustrationBrush.ImageSize = FVector2f(FMath::Max(1,Size.X),FMath::Max(1,Size.Y));
    }
    SetNarration(Scene == EHomeIllustration::Prologue);
    FadeColor = Scene == EHomeIllustration::GoodEnding ? FLinearColor::White : FLinearColor::Black;
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SHomeStoryOverlay::SetNarration(bool bNarration)
{
    if (bShowSpeaker == !bNarration) return;
    bShowSpeaker = !bNarration;
    Invalidate(EInvalidateWidgetReason::Layout);
}

void SHomeStoryOverlay::SetDustTime(float Seconds)
{
    DustTime = Seconds;
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SHomeStoryOverlay::SetBlackout(float Opacity)
{
    const float NewOpacity = FMath::Clamp(Opacity, 0.0f, 1.0f);
    if (Blackout != NewOpacity)
    {
        Blackout = NewOpacity;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
}

void SHomeStoryOverlay::SetPageCue(int32 Page, int32 Total)
{
    PageCue = Page > 0 && Total > 1 ? FString::Printf(TEXT("%d / %d"), Page, Total) : FString();
    Invalidate(EInvalidateWidgetReason::Paint);
}

void SHomeStoryOverlay::SetControls(bool bShowNext, bool bReady, bool bShowSkip, float SkipFraction)
{
    const bool bLayoutChanged = bNextVisible != bShowNext || bSkipVisible != bShowSkip;
    if (!bLayoutChanged && bNextReady == bReady && SkipFill == SkipFraction) return;
    bNextVisible = bShowNext;
    bNextReady = bReady;
    bSkipVisible = bShowSkip;
    SkipFill = SkipFraction;
    Invalidate(bLayoutChanged ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);
}

void SHomeStoryOverlay::SetDialogue(const FText& Text, float Visibility, float PanelHeight,
                                    float BottomOpacity, float TopOpacity, float FontSize,
                                    FVector2D SubtitlePosition)
{
    const float NewVisibility = FMath::Clamp(Visibility, 0.0f, 1.0f);
    const float NewHeight = FMath::Clamp(PanelHeight, 0.01f, 1.0f);
    const float NewBottom = FMath::Clamp(BottomOpacity, 0.0f, 1.0f);
    const float NewTop = FMath::Clamp(TopOpacity, 0.0f, 1.0f);
    const FVector2D NewPosition(FMath::Clamp(SubtitlePosition.X, 0.0, 1.0),
                                FMath::Clamp(SubtitlePosition.Y, 0.0, 1.0));
    if (DialogueAlpha != NewVisibility || HeightFraction != NewHeight || TextPosition != NewPosition)
    {
        HeightFraction = NewHeight;
        TextPosition = NewPosition;
        DialogueAlpha = NewVisibility;
        SubtitleScroll->SetRenderOpacity(DialogueAlpha);
        Invalidate(EInvalidateWidgetReason::Layout);
    }
    if (BottomAlpha != NewBottom || TopAlpha != NewTop)
    {
        BottomAlpha = NewBottom;
        TopAlpha = NewTop;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
    const float NewSize = FMath::Clamp(FontSize, 1.0f, 256.0f);
    if (NewSize != TextSize)
    {
        TextSize = NewSize;
        Subtitle->SetFont(HomeUIFont(TextSize));
    }
    if (!Subtitle->GetText().EqualTo(Text))
    {
        Subtitle->SetText(Text);
        SubtitleScroll->ScrollToEnd();
    }
}

float SHomeStoryOverlay::GetPanelTop(float ScreenHeight) const
{
    return ScreenHeight * (1.0f - HeightFraction * DialogueAlpha);
}

float SHomeStoryOverlay::ControlScale(FVector2f Screen) const
{
    return FMath::Min3(Screen.X / 640.f, Screen.Y / 900.f, Screen.Y * HeightFraction / 110.f);
}

void SHomeStoryOverlay::OnArrangeChildren(const FGeometry& Geometry, FArrangedChildren& Children) const
{
    if (DialogueAlpha <= 0.0f)
    {
        return;
    }
    const FVector2f Screen = Geometry.GetLocalSize();
    const float Height = Screen.Y * HeightFraction;
    const float HeaderInset = bShowSpeaker || bNextVisible || bSkipVisible ? HeaderHeight * ControlScale(Screen) : 0.f;
    const float LocalY = FMath::Max(Height * static_cast<float>(TextPosition.Y), HeaderInset);
    const FVector2f Position(Screen.X * TextPosition.X, GetPanelTop(Screen.Y) + LocalY);
    const float Width = FMath::Max(1.0f, Screen.X * 0.96f - Position.X);
    const float AvailableHeight = FMath::Max(1.0f, Height * .96f - LocalY);
    const float Scale = FMath::Max(0.35f, Screen.Y / 1080.0f);
    Children.AddWidget(Geometry.MakeChild(ChildSlot.GetWidget(), FVector2f(Width, AvailableHeight) / Scale,
                                          FSlateLayoutTransform(Scale, Position)));
}

int32 SHomeStoryOverlay::PaintHeader(const FGeometry& Geometry, FSlateWindowElementList& Elements,
                                    int32 Layer, float Opacity) const
{
    if (!bShowSpeaker && !bNextVisible && !bSkipVisible) return Layer;
    const FVector2f Screen = Geometry.GetLocalSize();
    const float Scale = ControlScale(Screen);
    if (Scale <= 0.f) return Layer;
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    if (bShowSpeaker)
    {
        static const FString Speaker(TEXT("我："));
        const auto SpeakerFont = HomeUIFont(21.f, true);
        const FVector2f Size(Measure->Measure(Speaker, SpeakerFont));
        const FVector2f Position(Screen.X * .065f, GetPanelTop(Screen.Y) + (HeaderHeight - Size.Y) * .5f * Scale);
        const auto Shadow = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Scale, Position + FVector2f(1.f, 1.f)));
        const auto Label = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Scale, Position));
        FSlateDrawElement::MakeText(Elements, ++Layer, Shadow, Speaker, SpeakerFont, ESlateDrawEffect::None,
                                    FLinearColor(0.f, 0.f, 0.f, .85f * Opacity));
        FSlateDrawElement::MakeText(Elements, ++Layer, Label, Speaker, SpeakerFont, ESlateDrawEffect::None,
                                    FLinearColor(1.f, .83f, .56f, Opacity));
    }
    if (!bNextVisible && !bSkipVisible) return Layer;
    const auto Font = HomeUIFont(15.f);
    const auto KeyFont = HomeUIFont(14.f, true);
    const FString NextLabel(TEXT("下一句")), SkipLabel(TEXT("长按跳过")), KeyLabel(TEXT("T"));
    const FVector2f NextSize(Measure->Measure(NextLabel, Font)), SkipSize(Measure->Measure(SkipLabel, Font));
    const FVector2f KeySize(Measure->Measure(KeyLabel, KeyFont));
    constexpr float Height = 34.f, Pad = 9.f, Gap = 7.f, BetweenControls = 18.f;
    constexpr float MouseWidth = 19.f, KeySide = 25.f;
    const float NextWidth = bNextVisible ? MouseWidth + Gap + NextSize.X : 0.f;
    const float SkipWidth = bSkipVisible ? KeySide + Gap + SkipSize.X : 0.f;
    const float Width = 2.f * Pad + NextWidth + SkipWidth + (bNextVisible && bSkipVisible ? BetweenControls : 0.f);
    const FVector2f Origin(Screen.X * .96f - Width * Scale, GetPanelTop(Screen.Y) + 7.f * Scale);
    auto At = [&](FVector2f Offset, FVector2f Size)
    {
        return Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Scale, Origin + Offset * Scale));
    };
    const auto* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Effect = ESlateDrawEffect::None;
    const FLinearColor Ink(.96f,.945f,.91f,Opacity);
    FSlateDrawElement::MakeBox(Elements,++Layer,At({0,0},{Width,Height}),Brush,Effect,FLinearColor(.009f,.009f,.012f,.70f*Opacity));
    float X = Pad;
    if (bNextVisible)
    {
        const FLinearColor MouseInk(Ink.R,Ink.G,Ink.B,Opacity * (bNextReady ? 1.f : .65f));
        const auto Mouse = At({X,5.f},{MouseWidth,24});
        const TArray<FVector2f> Outline = {{5,0},{14,0},{18,4},{18,19},{14,23},{5,23},{1,19},{1,4},{5,0}};
        FSlateDrawElement::MakeLines(Elements,++Layer,Mouse,Outline,Effect,MouseInk,true,1.5f);
        FSlateDrawElement::MakeBox(Elements,Layer,At({X+4.f,8.f},{5.5f,7.f}),Brush,Effect,MouseInk);
        FSlateDrawElement::MakeText(Elements,Layer,At({X+MouseWidth+Gap,(Height-NextSize.Y)*.5f},NextSize),NextLabel,Font,Effect,MouseInk);
        X += NextWidth + BetweenControls;
    }
    if (bSkipVisible)
    {
        const float KeyY = (Height-KeySide)*.5f;
        const float FillHeight = (KeySide-2.f)*SkipFill;
        if (FillHeight > 0.f)
        {
            FSlateDrawElement::MakeBox(Elements,++Layer,At({X+1.f,KeyY+KeySide-1.f-FillHeight},{KeySide-2.f,FillHeight}),
                Brush,Effect,FLinearColor(.60f,.55f,.42f,Opacity));
        }
        const TArray<FVector2f> Frame = {{0,0},{KeySide,0},{KeySide,KeySide},{0,KeySide},{0,0}};
        FSlateDrawElement::MakeLines(Elements,++Layer,At({X,KeyY},{KeySide,KeySide}),Frame,Effect,Ink,true,1.5f);
        const FVector2f Letter(X+(KeySide-KeySize.X)*.5f,(Height-KeySize.Y)*.5f);
        FSlateDrawElement::MakeText(Elements,Layer,At(Letter+FVector2f(1,1),KeySize),KeyLabel,KeyFont,Effect,FLinearColor(0,0,0,Opacity));
        FSlateDrawElement::MakeText(Elements,++Layer,At(Letter,KeySize),KeyLabel,KeyFont,Effect,Ink);
        FSlateDrawElement::MakeText(Elements,Layer,At({X+KeySide+Gap,(Height-SkipSize.Y)*.5f},SkipSize),SkipLabel,Font,Effect,Ink);
    }
    return Layer;
}

int32 SHomeStoryOverlay::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling,
                                FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style,
                                bool bParentEnabled) const
{
    const FVector2f Screen = Geometry.GetLocalSize();
    if (IllustrationBrush.GetResourceObject() && Screen.X > 0.f && Screen.Y > 0.f)
    {
        const auto* White = FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(Elements,Layer++,Geometry.ToPaintGeometry(),White,ESlateDrawEffect::None,FadeColor);
        DrawHomeCoverArt(Elements, Layer++, Geometry, IllustrationBrush);
        for (int32 Index = 0; Index < 26; ++Index)
        {
            const float Seed = static_cast<float>(Index + 1);
            const float X = FMath::Frac(.618034f*Seed + .03f + .013f*FMath::Sin(DustTime*.23f+Seed));
            const float Y = 1.f - FMath::Frac(.414214f*Seed + DustTime*(.006f+.004f*FMath::Frac(.37f*Seed)));
            const FVector2f Pos(Screen.X*X,Screen.Y*Y);
            const float Radius = FMath::Max(1.f,Screen.Y/640.f)*(1.f+.45f*FMath::Frac(Seed*.7f));
            const FLinearColor Dust(.92f,.82f,.64f,.18f+.13f*FMath::Sin(Seed+DustTime*.7f));
            FSlateDrawElement::MakeBox(Elements,Layer,Geometry.ToPaintGeometry(FVector2f(Radius),FSlateLayoutTransform(Pos)),White,ESlateDrawEffect::None,Dust);
        }
        ++Layer;
    }
    if (DialogueAlpha > 0.0f)
    {
        const FVector2f PanelSize(Screen.X, Screen.Y * HeightFraction);
        const FSlateLayoutTransform Transform(FVector2f(0.0f, GetPanelTop(Screen.Y)));
        const float Opacity = DialogueAlpha * Style.GetColorAndOpacityTint().A;
        TArray<FSlateGradientStop> Stops;
        Stops.Emplace(FVector2f::ZeroVector, FLinearColor(0, 0, 0, TopAlpha * Opacity));
        Stops.Emplace(PanelSize, FLinearColor(0, 0, 0, BottomAlpha * Opacity));
        // Slate names the direction of the stop lines: horizontal stops blend from top to bottom.
        FSlateDrawElement::MakeGradient(Elements, Layer, Geometry.ToPaintGeometry(PanelSize, Transform),
                                        MoveTemp(Stops), Orient_Horizontal);
        Layer = SCompoundWidget::OnPaint(Args, Geometry, Culling, Elements, Layer, Style, bParentEnabled);
        Layer = PaintHeader(Geometry, Elements, Layer, Opacity);
        if (!PageCue.IsEmpty())
        {
            const float Scale = FMath::Clamp(Screen.Y / 1080.f, 0.55f, 1.5f);
            const float Width = 13.f * PageCue.Len();
            const FVector2f Origin(Screen.X * 0.96f - Width * Scale, Screen.Y - 48.f * Scale);
            const auto Cue = Geometry.ToPaintGeometry(FVector2f(Width, 32.f), FSlateLayoutTransform(Scale, Origin));
            const auto Tint = FLinearColor(0.91f, 0.90f, 0.86f, Opacity);
            ++Layer;
            FSlateDrawElement::MakeText(Elements, Layer, Cue, PageCue, HomeUIFont(16),
                ESlateDrawEffect::None, Tint);
        }
    }
    if (Blackout > 0.0f)
    {
        ++Layer;
        FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(), FCoreStyle::Get().GetBrush("WhiteBrush"),
                                   ESlateDrawEffect::None, FLinearColor(FadeColor.R, FadeColor.G, FadeColor.B, Blackout));
    }
    return Layer;
}
