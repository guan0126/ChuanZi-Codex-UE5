#include "HomeMenuScreen.h"
#include "HomeUIFont.h"
#include "HomeCoverArt.h"
#include "HomeHuntScreen.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformProcess.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
const FSlateBrush* White(){return FCoreStyle::Get().GetBrush("WhiteBrush");}

class SHomeMenuTitle final : public STextBlock
{
public:
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool) const override
    {
        const FVector2f Size = Geometry.GetLocalSize();
        if (Size.GetMin() <= 0.f) return Layer;
        const auto& Text = GetText().ToString();
        const FSlateFontInfo& TitleFont = GetFontRef();
        const FLinearColor Tint = Style.GetColorAndOpacityTint();
        const auto Face = Geometry.ToPaintGeometry();

        // Offset the same outlines in the direction opposite the raised face's highlight.
        for (int32 Depth = 4; Depth > 0; --Depth)
        {
            const FVector2f Offset(.7f * Depth, 1.f * Depth);
            const auto Side = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Offset));
            const float Light = .028f + (4 - Depth) * .018f;
            FSlateDrawElement::MakeText(Elements, Layer++, Side, Text, TitleFont, ESlateDrawEffect::None,
                FLinearColor(Light, Light, Light, 1.f) * Tint);
        }

        // Keep the original glyph alpha around every stroke, including its counters.
        auto PaintBand = [&](float Top, float Bottom, const FLinearColor& Color)
        {
            const auto Band = Geometry.ToPaintGeometry(FVector2f(Size.X, Bottom - Top),
                FSlateLayoutTransform(FVector2f(0.f, Top)));
            Elements.PushClip(FSlateClippingZone(Band));
            FSlateDrawElement::MakeText(Elements, Layer, Face, Text, TitleFont, ESlateDrawEffect::None, Color * Tint);
            Elements.PopClip();
        };
        const float Middle = Size.Y * .52f;
        const float Base = Size.Y * .90f;
        const FLinearColor FaceColor = FLinearColor::Red;
        const FLinearColor BaseColor(FColor(77, 0, 0));
        PaintBand(0.f, Middle, FaceColor);
        constexpr int32 Steps = 32;
        for (int32 Index = 0; Index < Steps; ++Index)
        {
            const float Top = FMath::Lerp(Middle, Base, float(Index) / Steps);
            const float Bottom = FMath::Lerp(Middle, Base, float(Index + 1) / Steps);
            const float T = FMath::SmoothStep(0.f, 1.f, (Index + .5f) / Steps);
            PaintBand(Top, Bottom, FMath::Lerp(FaceColor, BaseColor, T));
        }
        PaintBand(Base, Size.Y, BaseColor);
        return Layer;
    }
};

class SMenuBackdrop final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMenuBackdrop) : _ShadeOpacity(.30f) {}
        SLATE_ARGUMENT(FSlateBrush, Art)
        SLATE_ARGUMENT(float, ShadeOpacity)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Art = Args._Art;
        ShadeOpacity = Args._ShadeOpacity;
        SetClipping(EWidgetClipping::ClipToBounds);
        SetVisibility(EVisibility::HitTestInvisible);
        SetCanTick(false);
        ForceVolatile(true);
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D::ZeroVector;}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        DrawHomeCoverArt(Out, Layer++, G, Art);
        FSlateDrawElement::MakeBox(Out, Layer++, G.ToPaintGeometry(), White(), ESlateDrawEffect::None,
            FLinearColor(0, 0, 0, ShadeOpacity));
        const double T=FSlateApplication::Get().GetCurrentTime();
        const FVector2D Size=G.GetLocalSize();
        for(int32 I=0;I<32;++I)
        {
            const float X=Size.X*FMath::Frac(.1732*I+.12)+FMath::Sin(T*.13+I)*10.;
            const float Y=Size.Y*(1.-FMath::Frac(.3111*I+T*(.006+.0007*(I%5))));
            const float Side=(I%3==0?2.f:1.f)*FMath::Clamp(float(Size.Y/800.),.7f,2.f);
            FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2f(Side,Side),FSlateLayoutTransform(FVector2f(X,Y))),White(),
                ESlateDrawEffect::None,FLinearColor(.93f,.81f,.65f,.16f+.11f*FMath::Sin(T*.85+I)));
        }
        return Layer;
    }
private:
    FSlateBrush Art;
    float ShadeOpacity = .30f;
};

const struct FHomeCredit {const TCHAR* Label; const TCHAR* Source;} CreditsList[]={
    {TEXT("角色　James PS1 · EasySystemsUE"),TEXT("https://www.fab.com/listings/5ec3edcd-cdca-4d11-b2d1-70d081fb5d14")},
    {TEXT("卧室电脑　PS1 Computer"),TEXT("https://www.fab.com/listings/51ae5004-fae6-4f47-8021-109eef82d3dc")},
    {TEXT("住宅　PSX Apartment Kit Free · heyheythere · CC BY 4.0"),TEXT("https://heyheythere.itch.io/psx-apartment-kit-free")},
    {TEXT("厨房　PSX Horror Farm Kit Free · heyheythere · CC BY 4.0"),TEXT("https://heyheythere.itch.io/psx-horror-farm-kit-free")},
    {TEXT("房间陈设　PSX Motel Kit Free · heyheythere · CC BY 4.0"),TEXT("https://heyheythere.itch.io/psx-motel-kit-free")},
    {TEXT("家具　Old Living Room · Lucapy studio"),TEXT("https://www.fab.com/listings/f7962d3d-e4f6-47c5-863e-1d69e0d70a10")},
    {TEXT("密码门　FREE Horror Keypad Code Lock"),TEXT("https://www.fab.com/listings/1613e76f-f5c4-4fc7-80db-a1e04333c3e1")},
    {TEXT("怪物声音　Monster Roars & Growls — Audio Pack"),TEXT("https://www.fab.com/listings/04a0bd20-05ad-474e-9424-f8582a5842ef")},
    {TEXT("木地板脚步　footstep-wood.wav · swuing（改编）· CC BY 3.0"),TEXT("https://freesound.org/people/swuing/sounds/38876/")},
    {TEXT("玻璃与挂画　75 CC0 Breaking / Falling / Hit SFX · rubberduck · CC0"),TEXT("https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx")},
    {TEXT("玻璃瓶　Breaking Bottle · spookymodem · CC BY 3.0"),TEXT("https://opengameart.org/content/breaking-bottle")},
    {TEXT("地震　rumble fx · cinameng · CC0"),TEXT("https://opengameart.org/content/rumble-fx")},
    {TEXT("电流　Electric Buzz · themightyglider · CC0"),TEXT("https://opengameart.org/content/electric-buzz")},
    {TEXT("开场音乐　Dark Theme · JaggedStone · CC0"),TEXT("https://opengameart.org/content/dark-theme")},
    {TEXT("音乐　What Lurks · ToroHuar"),TEXT("https://torohuar.itch.io/what-lurks-free-sample")},
    {TEXT("菜单与好结局　Main Menu / Safe Room · Vinyl Ribbon Sound · CC BY 4.0"),TEXT("https://vinyl-ribbon-sound.itch.io/psx-survival-horror-music-free-mini-pack-vol1")},
    {TEXT("坏结局　The Music Box（Horror Manor）· CSAF / Core Systems Asset Factory"),TEXT("https://csaf.itch.io/horror-manor")}
};
}

void SHomeMenu::Construct(const FArguments& Args)
{
    Menu=Args._Owner;
    if(Menu.IsValid() && Menu->Artwork)
    {
        Backdrop.SetResourceObject(Menu->Artwork);
        const FIntPoint Size=Menu->Artwork->GetImportedSize();
        Backdrop.ImageSize=FVector2f(FMath::Max(1,Size.X),FMath::Max(1,Size.Y));
        Backdrop.DrawAs=ESlateBrushDrawType::Image;
    }
    Refresh();
}

TSharedRef<SWidget> SHomeMenu::Label(const FString& Text,int32 Size,bool bStrong) const
{
    return SNew(STextBlock).Text(FText::FromString(Text))
        .Font(HomeUIFont(Size, bStrong)).ColorAndOpacity(Ink);
}

TSharedRef<SWidget> SHomeMenu::Action(const FString& Caption,TFunction<void()> Callback)
{
    const FLinearColor Color=Ink;
    auto Button=SNew(SButton)
        .ButtonStyle(FCoreStyle::Get(), "NoBorder")
        .HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(18,6))
        .OnClicked_Lambda([Callback](){Callback();return FReply::Handled();});
    const TWeakPtr<SButton> Weak=Button;
    Button->SetContent(SNew(STextBlock).Text(FText::FromString(Caption)).Font(HomeUIFont(23))
        .ColorAndOpacity_Lambda([Weak,Color](){
            auto B=Weak.Pin();
            FLinearColor C=Color;C.A=B&&(B->IsHovered()||B->HasKeyboardFocus())?1.f:.82f;
            return FSlateColor(C);
        }));
    return Button;
}

TSharedRef<SWidget> SHomeMenu::Navigation()
{
    auto* M=Menu.Get();
    const auto Page=M->Current;
    const bool IsMain=Page==EHomeMenuPage::Main;
    const bool IsEnding=Page==EHomeMenuPage::Good||Page==EHomeMenuPage::Bad;
    FString Title=IsMain?TEXT("串子杀人魔"):Page==EHomeMenuPage::Pause?TEXT("暂停"):
        Page==EHomeMenuPage::Good?TEXT("好结局：梦中醒悟"):TEXT("坏结局：轮回梦魇");
    auto Options=SNew(SVerticalBox);
    auto Add=[&](const TCHAR* Text,TFunction<void()> Run){Options->AddSlot().AutoHeight().Padding(0,2)[Action(Text,Run)];};
    if(IsMain)
    {
        if(M->Profile->bStarted)Add(TEXT("继续游戏"),[M](){M->ContinueGame();});
        Add(TEXT("新游戏"),[M](){M->StartNewGame();});
    }
    else
    {
        if(IsEnding)Add(TEXT("重新开始"),[M](){M->StartNewGame();});
        else Add(TEXT("回到游戏"),[M](){M->Back();});
        Add(TEXT("返回菜单"),[M](){M->ReturnToMenu();});
    }
    Add(TEXT("设置"),[M](){M->Show(EHomeMenuPage::Settings);});
    if(IsMain)
    {
        Add(TEXT("制作信息"),[M](){M->Show(EHomeMenuPage::Credits);});
        Add(TEXT("退出游戏"),[M](){M->Quit();});
    }
    auto Canvas=SNew(SConstraintCanvas);
    const float CenterX=IsMain?.32f:.5f;
    TSharedRef<SWidget> Heading = IsMain
        ? StaticCastSharedRef<SWidget>(SNew(SHomeMenuTitle).Text(FText::FromString(Title)).Font(HomeUIFont(HomeMenuTitleFontSize, true)).SimpleTextMode(true))
        : Label(Title,48,true);
    Canvas->AddSlot().Anchors(FAnchors(CenterX,IsMain?.235f:.32f)).AutoSize(true).Alignment(FVector2D(.5,.5))
        [Heading];
    Canvas->AddSlot().Anchors(FAnchors(CenterX,IsMain?.40f:.49f)).AutoSize(true).Alignment(FVector2D(.5,0))
        [SNew(SBox).WidthOverride(360)[Options]];
    return Canvas;
}

TSharedRef<SWidget> SHomeMenu::Settings()
{
    auto* M=Menu.Get();
    auto Rows=SNew(SVerticalBox);
    auto AddRow=[&](const TCHAR* Name,TSharedRef<SWidget> Field)
    {
        Rows->AddSlot().AutoHeight().Padding(0,5)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(160)[Label(Name,19)]]
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Field]];
    };
    auto Slider=[M](float UHomeMenuProfile::*Field, void (UHomeMenuSubsystem::*SetValue)(float), float Min=0.f, float Max=1.f)
    {
        auto ReadValue=[M,Field](){return M->Profile.Get()->*Field;};
        return SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SSlider)
                .MinValue(Min).MaxValue(Max)
                .Value_Lambda(ReadValue)
                .OnValueChanged_Lambda([M,SetValue](float Value){(M->*SetValue)(Value);})
                .OnMouseCaptureEnd_Lambda([M](){M->SaveProfile();})
                .OnControllerCaptureEnd_Lambda([M](){M->SaveProfile();})]
            +SHorizontalBox::Slot().AutoWidth().Padding(15,0,0,0)[SNew(SBox).WidthOverride(76)
                [SNew(STextBlock).Font(HomeUIFont(16)).ColorAndOpacity(FLinearColor::White)
                    .Text_Lambda([ReadValue](){return FText::FromString(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(ReadValue()*100.f)));})]];
    };
    AddRow(TEXT("总音量"),Slider(&UHomeMenuProfile::Master,&UHomeMenuSubsystem::SetMaster));
    AddRow(TEXT("背景音乐"),Slider(&UHomeMenuProfile::MusicVolume,&UHomeMenuSubsystem::SetMusicVolume));
    AddRow(TEXT("游戏音效"),Slider(&UHomeMenuProfile::EffectsVolume,&UHomeMenuSubsystem::SetEffectsVolume));
    AddRow(TEXT("画面亮度"),Slider(&UHomeMenuProfile::Brightness,&UHomeMenuSubsystem::SetBrightness,.65f,1.45f));
    auto Rates=SNew(SHorizontalBox);
    for(int32 FPS:{30,60,120})
        Rates->AddSlot().FillWidth(1).Padding(2,0)[SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").HAlign(HAlign_Center)
            .OnClicked_Lambda([M,FPS](){M->SetFrameLimit(FPS);return FReply::Handled();})
            [SNew(STextBlock).Font(HomeUIFont(18, true)).Text(FText::AsNumber(FPS))
               .ColorAndOpacity_Lambda([M,FPS](){return FSlateColor(M->Profile->FrameLimit==FPS?FLinearColor(1.f,.80f,.48f):FLinearColor(.56f,.56f,.56f));})]];
    AddRow(TEXT("帧数上限"),Rates);
    Rows->AddSlot().AutoHeight().Padding(0,16,0,8)[Label(TEXT("输入操作"),24,true)];
    AddRow(TEXT("移动 / 加速"),Label(TEXT("W A S D   /   Shift"),17));
    AddRow(TEXT("交互 / 对话"),Label(TEXT("鼠标左键　　长按 T 跳过可跳过的剧情"),17));
    AddRow(TEXT("地图 / 打火机"),Label(TEXT("Q   /   E"),17));
    AddRow(TEXT("暂停 / 返回"),Label(M->GetWorld()->WorldType==EWorldType::PIE?TEXT("P"):TEXT("Esc"),17));
    return SNew(SScrollBox)+SScrollBox::Slot()[Rows];
}

TSharedRef<SWidget> SHomeMenu::Credits()
{
    auto List=SNew(SScrollBox);
    for(auto Entry:CreditsList)
    {
        List->AddSlot().Padding(0,3)[SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").ContentPadding(FMargin(4,6))
            .OnClicked_Lambda([Entry](){FPlatformProcess::LaunchURL(Entry.Source,nullptr,nullptr);return FReply::Handled();})
            [SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Label(Entry.Label,16,true)]
                +SVerticalBox::Slot().AutoHeight().Padding(0,3)[SNew(STextBlock).Text(FText::FromString(Entry.Source))
                    .Font(HomeUIFont(12)).ColorAndOpacity(FLinearColor(.61f,.66f,.64f)).AutoWrapText(true)]]];
    }
    return List;
}

void SHomeMenu::Refresh()
{
    if(!Menu.IsValid())return;
    auto* M=Menu.Get();
    const auto Page=M->Current;
    if (Page == EHomeMenuPage::Death)
    {
        TSharedRef<SHuntDeathScreen> Choices = SNew(SHuntDeathScreen)
            .ContinueEnabled(M->HasDeathCheckpoint())
            .OnContinue(FOnClicked::CreateWeakLambda(M,[M](){ M->ContinueGame(); return FReply::Handled(); }))
            .OnMainMenu(FOnClicked::CreateWeakLambda(M,[M](){ M->ReturnToMenu(); return FReply::Handled(); }))
            .OnSettings(FOnClicked::CreateWeakLambda(M,[M](){ M->Show(EHomeMenuPage::Settings); return FReply::Handled(); }));
        Choices->Update(0.f,0.f,true);
        ChildSlot[Choices];
        return;
    }
    const bool bGood=Page==EHomeMenuPage::Good;
    const bool bEnding=bGood||Page==EHomeMenuPage::Bad;
    const bool bPanel=Page==EHomeMenuPage::Credits||Page==EHomeMenuPage::Settings;
    const bool bMain=M->IsMenuLevel()&&!bEnding;
    Ink=bEnding?(bGood?FLinearColor::Black:FLinearColor::White):FLinearColor(.96f,.95f,.93f);
    auto Layers=SNew(SOverlay);
    Layers->AddSlot()[SNew(SImage).Image(White()).ColorAndOpacity(bEnding?(bGood?FLinearColor::White:FLinearColor::Black):
        FLinearColor(.014f,.017f,.018f,bMain?1.f:.87f))];
    if(bMain && M->Artwork)
    {
        Layers->AddSlot()[SNew(SMenuBackdrop).Art(Backdrop).ShadeOpacity(bPanel?.85f:.30f)];
    }
    TSharedRef<SWidget> Content=SNullWidget::NullWidget;
    if(bPanel)
    {
        const bool bSettings=Page==EHomeMenuPage::Settings;
        auto Header=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
            [Label(bSettings?TEXT("设置"):TEXT("制作信息"),38,true)];
        if(bSettings)
            Header->AddSlot().AutoWidth().VAlign(VAlign_Center)
                [Action(TEXT("恢复默认"),[M](){M->RestoreDefaultSettings();})];
        auto MainBox=SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,18)[Header]
            +SVerticalBox::Slot().FillHeight(1)[bSettings?Settings():Credits()]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Action(TEXT("返回"),[M](){M->Back();})];
        Content=SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(800).HeightOverride(606)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(.027f,.033f,.034f,.98f))
                .Padding(FMargin(50,29))[MainBox]]];
    }
    else Content=Navigation();
    AppearedAt=FSlateApplication::Get().GetCurrentTime();
    if(bEnding)
    {
        const double Start=AppearedAt;
        auto EndingContent=Content;
        Content=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).Padding(0)
            .ColorAndOpacity_Lambda([Start](){return FLinearColor(1,1,1,FMath::Clamp(float((FSlateApplication::Get().GetCurrentTime()-Start)/.7),0.f,1.f));})[EndingContent];
    }
    Layers->AddSlot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SBox).WidthOverride(1280).HeightOverride(720)[Content]]];
    ChildSlot[Layers];
}
