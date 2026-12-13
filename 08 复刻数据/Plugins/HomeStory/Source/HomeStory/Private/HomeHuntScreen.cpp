#include "HomeHuntScreen.h"
#include "HomeUIFont.h"
#include "Engine/Texture2D.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElementTypes.h"

namespace
{
// UV boundary traced inside the face of the original portrait, excluding the backdrop and shoulders.
const FVector2f FaceContour[]={
    {.440f,.016f},{.481f,.002f},{.544f,.016f},{.622f,.050f},{.680f,.098f},
    {.723f,.157f},{.748f,.225f},{.755f,.290f},{.771f,.361f},{.766f,.447f},
    {.751f,.529f},{.733f,.610f},{.705f,.703f},{.680f,.791f},{.650f,.868f},
    {.611f,.926f},{.557f,.967f},{.494f,.990f},{.439f,.971f},{.389f,.933f},
    {.345f,.879f},{.311f,.814f},{.284f,.731f},{.253f,.664f},{.227f,.596f},
    {.209f,.527f},{.204f,.461f},{.211f,.377f},{.222f,.299f},{.242f,.226f},
    {.274f,.162f},{.323f,.098f},{.381f,.052f}
};

void PaintFace(const FGeometry& Geometry,FSlateWindowElementList& Draws,int32 Layer,const FSlateBrush& Brush,
               FVector2f Center,FVector2f ImageSize,float Roll,float Opacity)
{
    TArray<FSlateVertex> Vertices;
    TArray<SlateIndex> Indices;
    constexpr int32 Count=UE_ARRAY_COUNT(FaceContour);
    Vertices.Reserve(1+Count*2);
    Indices.Reserve(Count*9);
    float Sin=0.f,Cos=1.f;
    FMath::SinCos(&Sin,&Cos,Roll);
    auto AddVertex=[&](FVector2f UV,uint8 Alpha)
    {
        const FVector2f Delta=(UV-FVector2f(.5f,.5f))*ImageSize;
        const FVector2f Pos=Center+FVector2f(Cos*Delta.X-Sin*Delta.Y,Sin*Delta.X+Cos*Delta.Y);
        Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
            Geometry.GetAccumulatedRenderTransform(),Pos,UV,FColor(255,255,255,Alpha)));
    };
    const uint8 FaceAlpha=FMath::RoundToInt(255.f*Opacity);
    const FVector2f CenterUV(.495f,.51f);
    AddVertex(CenterUV,FaceAlpha);
    for (const FVector2f& Edge:FaceContour)
    {
        AddVertex(FMath::Lerp(CenterUV,Edge,.95f),FaceAlpha);
        AddVertex(Edge,0);
    }
    for (int32 I=0;I<Count;++I)
    {
        const SlateIndex Inner=1+2*I, Next=1+2*((I+1)%Count);
        const SlateIndex Outer=Inner+1, NextOuter=Next+1;
        Indices.Append({0,Inner,Next,Inner,Outer,NextOuter,Inner,NextOuter,Next});
    }
    FSlateDrawElement::MakeCustomVerts(Draws,Layer,Brush.GetRenderingResource(),Vertices,Indices,nullptr,0,0);
}
}

void SHuntDeathScreen::Construct(const FArguments& Args)
{
    auto MenuBox = SNew(SVerticalBox);
    MenuBox->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,36)
        [SNew(STextBlock).Text(FText::FromString(TEXT("你寄了"))).SimpleTextMode(true)
        .Font(HomeUIFont(HomeMenuTitleFontSize, true)).ColorAndOpacity(FLinearColor(.93f,.85f,.8f))];
    auto Choices = SNew(SVerticalBox);
    MenuBox->AddSlot().AutoHeight().HAlign(HAlign_Center)
        [SNew(SBox).WidthOverride(260)[Choices]];
    auto AddChoice = [&](const TCHAR* Label, const FOnClicked& Click, bool Enabled=true)
    {
        Enabled = Enabled && Click.IsBound();
        Choices->AddSlot().AutoHeight().Padding(0,4)
        [ SNew(SButton).IsEnabled(Enabled).HAlign(HAlign_Center).ContentPadding(FMargin(36,9))
          .ButtonColorAndOpacity(FLinearColor(.25f,.13f,.13f)).OnClicked(Click)
          [ SNew(STextBlock).Text(FText::FromString(Label)).Font(HomeUIFont(18))
            .ColorAndOpacity(Enabled?FLinearColor::White:FLinearColor(.68f,.62f,.6f)) ] ];
    };
    AddChoice(TEXT("继续游戏"), Args._OnContinue, Args._ContinueEnabled);
    AddChoice(TEXT("返回菜单"), Args._OnMainMenu);
    AddChoice(TEXT("设置"), Args._OnSettings);
    Menu=MenuBox;
    ChildSlot
    [
        SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
        [
            SNew(SBox).WidthOverride(1280).HeightOverride(720).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [MenuBox]
        ]
    ];
    Update(0,0,false);
}

void SHuntDeathScreen::Update(float Edge,float Background,bool ShowMenu,UTexture2D* Ghost,float GhostAlpha,
                             FVector2f ShakeOffset,float ShakeRoll)
{
    EdgeAlpha=FMath::Clamp(Edge,0.f,1.f);
    BackgroundAlpha=FMath::Clamp(Background,0.f,1.f);
    if (GhostBrush.GetResourceObject()!=Ghost)
    {
        GhostBrush.SetResourceObject(Ghost);
        bMaskOriginalPortrait=Ghost && Ghost->GetPathName()==TEXT("/Game/HearthHouse/Presentation/T_GrabGhost.T_GrabGhost");
    }
    GhostOffset=ShakeOffset;
    GhostRoll=ShakeRoll;
    GhostOpacity=Ghost?FMath::Clamp(GhostAlpha,0.f,1.f):0.f;
    if(Ghost)
    {
        const FIntPoint Source=Ghost->GetImportedSize();
        GhostBrush.ImageSize=FVector2f(FMath::Max(1,Source.X),FMath::Max(1,Source.Y));
    }
    Menu->SetVisibility(ShowMenu?EVisibility::Visible:EVisibility::Collapsed);
    SetVisibility(ShowMenu?EVisibility::Visible:EVisibility::HitTestInvisible);
    Invalidate(EInvalidateWidgetReason::Paint);
}

int32 SHuntDeathScreen::OnPaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Clip,FSlateWindowElementList& Draws,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    const FVector2f Size=Geo.GetLocalSize();
    if(GhostOpacity>0.f && GhostBrush.ImageSize.Y>0.f)
    {
        const float Height=Size.Y*.97f;
        const FVector2f Image(Height*GhostBrush.ImageSize.X/GhostBrush.ImageSize.Y,Height);
        const FVector2f Center=Size*.5f+Size*GhostOffset;
        if (bMaskOriginalPortrait)
            PaintFace(Geo,Draws,Layer++,GhostBrush,Center,Image,GhostRoll,GhostOpacity);
        else
            FSlateDrawElement::MakeRotatedBox(Draws,Layer++,Geo.ToPaintGeometry(Image,FSlateLayoutTransform(Center-Image*.5f)),
                &GhostBrush,ESlateDrawEffect::None,GhostRoll,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,
                FLinearColor(1.f,1.f,1.f,GhostOpacity));
    }
    for (auto Orientation : {Orient_Vertical,Orient_Horizontal})
    {
        TArray<FSlateGradientStop> Stops;
        for(float T:{0.f,.20f,.80f,1.f})
        {
            const float A=(T==0.f || T==1.f)?EdgeAlpha:0.f;
            Stops.Emplace(Size*T,FLinearColor(.42f,.002f,.004f,A));
        }
        FSlateDrawElement::MakeGradient(Draws,Layer++,Geo.ToPaintGeometry(),MoveTemp(Stops),Orientation);
    }
    FSlateDrawElement::MakeBox(Draws,Layer++,Geo.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),
        ESlateDrawEffect::None,FLinearColor(.16f,.009f,.015f,BackgroundAlpha));
    return SCompoundWidget::OnPaint(Args,Geo,Clip,Draws,Layer,Style,Enabled);
}
