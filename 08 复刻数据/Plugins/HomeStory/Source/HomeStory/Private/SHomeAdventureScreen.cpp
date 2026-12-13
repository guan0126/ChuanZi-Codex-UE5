#include "SHomeAdventureScreen.h"
#include "HomeAudio.h"
#include "HomeUIFont.h"
#include "HomeAdventureUI.h"
#include "HomeHuntDirector.h"
#include "HomeStoryDirector.h"
#include "SHomeStoryOverlay.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace
{
const FLinearColor Ink(.89f,.88f,.80f),Muted(.53f,.54f,.51f),Amber(.99f,.65f,.26f);
const FLinearColor Paper(.037f,.045f,.044f,.96f),Inside(.078f,.086f,.081f);
struct FHomeCanvas
{
    const FGeometry& G; FSlateWindowElementList& E; mutable int32 Layer;
    float Scale() const {const FVector2f S=G.GetLocalSize();return FMath::Max(.12f,FMath::Min(S.X/1600.f,S.Y/900.f));}
    FVector2f Size() const {return G.GetLocalSize()/Scale();}
    FPaintGeometry At(FVector2f P,FVector2f S) const{return G.ToPaintGeometry(S,FSlateLayoutTransform(Scale(),P*Scale()));}
    void Box(FVector2f P,FVector2f S,FLinearColor C) const
    {
        FSlateDrawElement::MakeBox(E,++Layer,At(P,S),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,C);
    }
    void Line(TArray<FVector2f> Points,FLinearColor C,float Width=2) const
    {
        FSlateDrawElement::MakeLines(E,++Layer,At(FVector2f::ZeroVector,Size()),MoveTemp(Points),ESlateDrawEffect::None,C,true,Width);
    }
    void Frame(FVector2f P,FVector2f S,FLinearColor C,float W=1.5f) const
    {
        Line({P,P+FVector2f(S.X,0),P+S,P+FVector2f(0,S.Y),P},C,W);
    }
    FVector2f TextSize(const FString& Text,int32 Pt,bool Bold=false) const
    {
        return FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,HomeUIFont(Pt, Bold)));
    }
    void Text(FString T,FVector2f P,int32 Pt,FLinearColor C,bool Center=false,bool Bold=false) const
    {
        const FVector2f S=TextSize(T,Pt,Bold);
        if(Center) P-=S*.5f;
        FSlateDrawElement::MakeText(E,++Layer,At(P,S+FVector2f(4,4)),T,HomeUIFont(Pt, Bold),ESlateDrawEffect::None,C);
    }
    void Image(UTexture2D* Texture,FVector2f P,FVector2f Size) const
    {
        if(!Texture)return;
        FSlateBrush Brush;
        Brush.SetResourceObject(Texture);
        Brush.ImageSize=FVector2f(Texture->GetSizeX(),Texture->GetSizeY());
        FSlateDrawElement::MakeBox(E,++Layer,At(P,Size),&Brush);
    }
};
void DrawClosetExit(const FHomeCanvas& C,FVector2f Center,float Pixel,float MouseHeight,float Progress,const FString& Text)
{
    // Keep the same HUD mouse as every other interaction. Only the surround scales here.
    const float Radius=(MouseHeight*.5f+FMath::Max(4.f,MouseHeight*.08f))*Pixel;
    // Slate line widths are already in screen pixels.
    const float Stroke=FMath::Clamp(MouseHeight*.05f,1.75f,4.f);
    auto Arc=[&](float Fraction)
    {
        const int32 Count=FMath::Max(1,FMath::CeilToInt(96.f*Fraction));
        TArray<FVector2f> Points;
        Points.Reserve(Count+1);
        for(int32 i=0;i<=Count;++i)
        {
            const float Angle=2.f*UE_PI*Fraction*i/Count;
            Points.Add(Center+FVector2f(FMath::Sin(Angle),-FMath::Cos(Angle))*Radius);
        }
        return Points;
    };
    const FLinearColor Shadow(0.f,0.f,0.f,.85f);
    const auto Track=Arc(1.f);
    C.Line(Track,Shadow,Stroke+1.5f);
    C.Line(Track,FLinearColor(.77f,.74f,.64f,.50f),Stroke*.66f);
    if(Progress>0.f) C.Line(Arc(Progress),FLinearColor(1.f,.81f,.43f),Stroke);
    const int32 Pt=FMath::Max(1,FMath::RoundToInt(FMath::Clamp(.20f*MouseHeight,9.f,14.f)*Pixel));
    const FVector2f Left=Center+FVector2f(Radius+(Stroke*.5f+6.f)*Pixel,-C.TextSize(Text,Pt).Y*.5f);
    C.Text(Text,Left+FVector2f(Pixel,Pixel),Pt,Shadow);
    C.Text(Text,Left,Pt,Ink);
}
float PlayerParam(APawn* Pawn,FName Name,float Fallback)
{
    if(Pawn) if(const auto* V=FindFProperty<FNumericProperty>(Pawn->GetClass(),Name);V && V->IsFloatingPoint())
        return V->GetFloatingPointPropertyValue(V->ContainerPtrToValuePtr<void>(Pawn));
    return Fallback;
}
void DrawInventory(const FHomeCanvas& C,APawn* Pawn,const UHomeAdventureUI& UI)
{
    const FVector2f S=C.Size();
    const float Unit=FMath::Min(S.X/1920.f,S.Y/1080.f);
    const float Gap=FMath::Clamp(PlayerParam(Pawn,TEXT("InventorySlotGap"),22.f)*Unit,0.f,S.X*.05f);
    const float D=FMath::Clamp(PlayerParam(Pawn,TEXT("InventorySlotSize"),110.f)*Unit,20.f,(S.X-3.f*Gap)/4.f);
    const float Top=FMath::Clamp(S.Y-D-PlayerParam(Pawn,TEXT("InventoryBottomOffset"),44.f)*Unit,0.f,S.Y-D);
    const float Width=D*4+Gap*3;
    const float X0=FMath::Clamp((S.X-Width)*.5f+PlayerParam(Pawn,TEXT("InventoryOffsetX"),0.f)*Unit,0.f,FMath::Max(0.f,S.X-Width));
    for(int32 i=0;i<4;++i)
    {
        const FVector2f P(X0+i*(D+Gap),Top);C.Box(P,{D,D},FLinearColor(.035f,.037f,.031f,.80f));C.Frame(P,{D,D},FLinearColor(.70f,.68f,.56f,.8f));
        if(!UI.Items.IsValidIndex(i)) continue;
        const FName Item=UI.Items[i];UTexture2D* Tex=nullptr;FString Label;
        if(Item==TEXT("Lighter")){Tex=UI.LighterIcon;Label=TEXT("打火机");}
        else if(Item==TEXT("Disc")){Tex=UI.DiscIcon;Label=TEXT("数据光盘");}
        else if(Item==TEXT("Fuse")){Tex=UI.FuseIcon;Label=TEXT("保险丝");}
        else Label=Item.ToString();
        C.Image(Tex,P+FVector2f(D*.21f,D*.035f),{D*.58f,D*.58f});
        C.Text(Label,P+FVector2f(D*.5f,D*.79f),FMath::Clamp(FMath::RoundToInt(D*.17f),6,28),Ink,true);
    }
}
struct FHitRect
{
    FVector2f Pos,Size;int32 Id;FString Label;
    bool Contains(FVector2f P)const{return P.X>=Pos.X && P.Y>=Pos.Y && P.X<Pos.X+Size.X && P.Y<Pos.Y+Size.Y;}
};
TArray<FHitRect> Buttons(EHomeModal Modal,FVector2f Size)
{
    TArray<FHitRect> Out;
    if(Modal==EHomeModal::Choice)
    {
        const float Y=Size.Y-178.f,X=Size.X*.5f-358.f;
        Out.Add({{X,Y},{716,54},1,TEXT("不敢了")});
        Out.Add({{X,Y+62},{716,54},2,TEXT("感觉今年TGA不如《串子杀人魔》这个游戏")});
    }
    if(Modal==EHomeModal::Keypad)
    {
        Out.Add({{42,36},{58,56},10,TEXT("×")});
        const FVector2f Base(Size.X*.5f-155.f,Size.Y*.5f-133.f);
        const int32 Digits[]={7,8,9,4,5,6,1,2,3};
        for(int32 I=0;I<9;++I)
            Out.Add({Base+FVector2f((I%3)*108.f,(I/3)*90.f),{94,76},Digits[I],FString::FromInt(Digits[I])});
        Out.Add({Base+FVector2f(108,270),{94,76},0,TEXT("0")});
    }
    return Out;
}
struct FPlanRoom {float L,T,R,B;const TCHAR* Label;};
const FPlanRoom Rooms[]={
    {1017,720,1248,877,TEXT("卧室")},{900,665,1248,720,TEXT("")},{900,510,952,665,TEXT("")},
    {656,460,1102,510,TEXT("")},{656,510,900,665,TEXT("父母房间")},{552,286,952,460,TEXT("客厅")},
    {780,152,952,286,TEXT("厨房")},{952,338,1152,460,TEXT("杂物间")},{48,328,552,420,TEXT("")},{48,58,154,328,TEXT("")}};
struct FOpening {bool Horizontal;float Fixed,Start,End;};
const FOpening Openings[]={{true,720,1192,1229},{true,460,709,792},{false,900,599,636},{true,460,1033,1071},
    {true,286,824,908},{false,552,338,412},{true,58,79,122},{true,665,900,952},{true,510,900,952},{true,328,48,154}};
FVector2f AdjustPlan(float X,float Y)
{
    return {X+.3f*FMath::Clamp(X-900.f,0.f,52.f),Y+.3f*(FMath::Clamp(Y-460.f,0.f,50.f)+FMath::Clamp(Y-665.f,0.f,55.f))};
}
FVector2f WorldPlan(FVector P)
{
    constexpr float C=-.90630779f,S=.42261826f;
    return {float(900.+(P.X*C+P.Y*S)/3.6),float(460.+(-P.X*S+P.Y*C)/3.6)};
}
void DrawMap(const FHomeCanvas& C,APawn* Pawn,const TArray<FVector>& Targets,const TArray<TWeakObjectPtr<AActor>>& Closets)
{
    const FVector2f Size=C.Size();
    C.Box(FVector2f::ZeroVector,Size,Paper);
    C.Text(TEXT("住宅平面图"),{64,40},28,Ink,false,true);
    C.Text(TEXT("Q / ESC  关闭"),{Size.X-200,47},16,Muted);
    C.Line({{64,103},{Size.X-64,103}},Muted,1);
    const float MapLeft=FMath::Min(260.f,Size.X*.24f);
    const float K=FMath::Min((Size.X-MapLeft-80)/1216.f,(Size.Y-174)/851.f);
    const FVector2f Origin(MapLeft+(Size.X-MapLeft-80-K*1216.f)*.5f-48.f*K,126.f-58.f*K);
    auto Project=[&](float X,float Y){return Origin+AdjustPlan(X,Y)*K;};
    for(const auto& R:Rooms)
    {
        const FVector2f P=Project(R.L,R.T),End=Project(R.R,R.B);
        C.Box(P,End-P,Inside);
    }
    for(const auto& R:Rooms) C.Frame(Project(R.L,R.T),Project(R.R,R.B)-Project(R.L,R.T),Muted,2);
    for(const auto& O:Openings)
    {
        auto Mark=[&](float a){return O.Horizontal?Project(a,O.Fixed):Project(O.Fixed,a);};
        C.Line({Mark(O.Start),Mark(O.End)},Inside,4.5f);
    }
    for(const auto& R:Rooms) if(*R.Label)
        C.Text(R.Label,(Project(R.L,R.T)+Project(R.R,R.B))*.5f,18,Ink,true);
    auto Cabinet=[&](FVector2f P)
    {
        C.Box(P-FVector2f(9,10),{18,20},Inside);C.Frame(P-FVector2f(9,10),{18,20},Ink);
        C.Line({P+FVector2f(0,-9),P+FVector2f(0,9)},Ink,1);
    };
    auto Target=[&](FVector2f P)
    {
        C.Line({P+FVector2f(0,-12),P+FVector2f(10,0),P+FVector2f(0,12),P+FVector2f(-10,0),P+FVector2f(0,-12)},Amber,3);
    };
    auto Position=[&](FVector2f P)
    {
        C.Box(P-FVector2f(4,4),{8,8},FLinearColor(.47f,.88f,.87f));
        C.Frame(P-FVector2f(8,8),{16,16},FLinearColor(.47f,.88f,.87f));
    };
    for(auto Closet:Closets) if(Closet.IsValid()) Cabinet(Origin+WorldPlan(Closet->GetActorLocation())*K);
    for(const FVector& P:Targets) Target(Origin+WorldPlan(P)*K);
    if(Pawn) Position(Origin+WorldPlan(Pawn->GetActorLocation())*K);
    const float X=68.f,Y=Size.Y*.44f;
    const FLinearColor PlayerInk(.47f,.88f,.87f);
    C.Box({X-6,Y-6},{12,12},PlayerInk);C.Frame({X-13,Y-13},{26,26},PlayerInk,2);
    C.Text(TEXT("当前位置"),{X+26,Y-16},22,Ink);
    C.Frame({X-13,Y+36},{26,30},Ink,2);C.Line({{X,Y+37},{X,Y+65}},Ink,2);
    C.Text(TEXT("可躲藏"),{X+26,Y+34},22,Ink);
    C.Line({{X,Y+86},{X+14,Y+102},{X,Y+118},{X-14,Y+102},{X,Y+86}},Amber,3);
    C.Text(TEXT("任务地点"),{X+26,Y+85},22,Ink);
}
}

void SHomeAdventureScreen::Construct(const FArguments& Args)
{
    UI=Args._Presentation;
    SetCanTick(false);
    SetClipping(EWidgetClipping::ClipToBounds);
    ChildSlot[SAssignNew(QuestionPanel,SHomeStoryOverlay)];
    QuestionPanel->SetNarration(true);
    QuestionPanel->SetBlackout(0.f);
    HideChoiceQuestion();
}
void SHomeAdventureScreen::SetChoiceQuestion(const FString& Text,const AHomeStoryDirector* Story)
{
    if(Text.IsEmpty()) { Pressed=INDEX_NONE; Hover=INDEX_NONE; }
    const float Pt=Story?Story->FontSize:30.f;
    // The question is narration, so only reserve space for it and the answers.
    const float MinHeight=(200.f+1.5f*Pt)/900.f;
    const float Height=FMath::Max(Story?Story->PanelHeight:.27f,MinHeight);
    QuestionPanel->SetVisibility(EVisibility::HitTestInvisible);
    QuestionPanel->SetDialogue(FText::FromString(Text),1.f,Height,Story?Story->BottomOpacity:.9f,
        Story?Story->TopOpacity:0.f,Pt,FVector2D(.065,.08));
}
void SHomeAdventureScreen::HideChoiceQuestion()
{
    QuestionPanel->SetVisibility(EVisibility::Collapsed);
}
int32 SHomeAdventureScreen::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    if(!UI.IsValid() || !UI->Controller.IsValid()) return Layer;
    auto* PC=UI->Controller.Get();
    APawn* Pawn=PC->GetPawn();
    const FHomeCanvas C{G,E,Layer};
    const FVector2f S=C.Size();
    if(UI->Modal==EHomeModal::GoodEnding || UI->Modal==EHomeModal::BadEnding)
    {
        const bool Good=UI->Modal==EHomeModal::GoodEnding;
        C.Box(FVector2f::ZeroVector,S,Good?FLinearColor(.93f,.91f,.82f):FLinearColor(.012f,.009f,.011f));
        C.Text(Good?TEXT("好结局"):TEXT("坏结局"),S*.5f,64,Good?FLinearColor(.095f,.11f,.10f):FLinearColor(.76f,.31f,.26f),true,true);
        return C.Layer;
    }
    if(UI->Modal==EHomeModal::Map){DrawMap(C,Pawn,UI->Targets,UI->Closets);return C.Layer;}
    if(UI->Modal==EHomeModal::Keypad || UI->Modal==EHomeModal::Choice)
    {
        const bool Keypad=UI->Modal==EHomeModal::Keypad;
        if(Keypad)
        {
            C.Box(FVector2f::ZeroVector,S,FLinearColor(.10f,.11f,.105f,.86f));
            const FVector2f P(S.X*.5f-221.f,S.Y*.5f-250.f);
            C.Box(P,{442,96},Paper);C.Frame(P,{442,96},UI->ErrorSeconds>0?FLinearColor(.85f,.29f,.2f):Muted);
            for(int32 i=0;i<4;++i)
            {
                const FString Digit=UI->KeypadDigits.IsValidIndex(i)?UI->KeypadDigits.Mid(i,1):TEXT("–");
                C.Text(Digit,P+FVector2f(107+i*76,46),34,Ink,true);
            }
        }
        else
        {
            C.Layer=SCompoundWidget::OnPaint(Args,G,Clip,E,C.Layer,Style,Enabled);
            if(!UI->AreChoiceOptionsVisible()) return C.Layer;
        }
        for(const auto& B:Buttons(UI->Modal,S))
        {
            bool Hot=B.Id==Hover;
            C.Box(B.Pos,B.Size,Hot?FLinearColor(.20f,.21f,.18f):Inside);
            C.Frame(B.Pos,B.Size,Hot?Amber:Muted);
            C.Text(B.Label,B.Pos+B.Size*.5f,Keypad?32:21,Ink,true);
        }
        return C.Layer;
    }
    if(!PC->GetHUD() || !PC->GetHUD()->bShowHUD) return Layer;
    if(!UI->DisplayObjective.IsEmpty() && UI->TaskAlpha>0.f)
    {
        const float A=FMath::SmoothStep(0.f,1.f,UI->TaskAlpha);
        const FVector2f P(38.f-(1.f-A)*95.f,38);
        static const FString MapHint(TEXT("按Q打开地图查看"));
        const float HintWidth = UI->bDisplayMapHint ? C.TextSize(MapHint,15).X : 0.f;
        const float W = FMath::Max(C.TextSize(UI->DisplayObjective,20).X,HintWidth)+48.f;
        const float H = UI->bDisplayMapHint ? 82.f : 54.f;
        C.Box(P,{W,H},FLinearColor(.032f,.036f,.031f,.82f*A));
        C.Box(P,{4,H},FLinearColor(.95f,.72f,.35f,A));
        C.Text(UI->DisplayObjective,P+FVector2f(21,10),20,FLinearColor(.96f,.94f,.84f,A));
        if(UI->bDisplayMapHint)
            C.Text(MapHint,P+FVector2f(21,46),15,FLinearColor(.66f,.65f,.57f,A));
    }
    if(UI->IsInventoryVisible()) DrawInventory(C,Pawn,*UI.Get());
    if(UI->bPrompt && (!UI->bNear || !UI->PromptSuffix.IsEmpty()))
    {
        FVector2D Screen;int32 W=0,H=0;PC->GetViewportSize(W,H);
        if(W && H && PC->ProjectWorldLocationToScreen(UI->PromptAnchor,Screen,true))
        {
            // Project returns viewport pixels, just like the Canvas HUD used for the wardrobe entry.
            // Slate's local geometry also includes the game viewport's DPI transform.
            const FVector2f UnitsPerPixel(S.X/W,S.Y/H);
            const FVector2f Pos = FVector2f(Screen) * UnitsPerPixel;
            const float MousePixels = FMath::RoundToInt(UHomeAdventureUI::GetInteractionMouseSize(UI->GetOwner()));
            const FVector2f RingSize(24.f/C.Scale());
            if(!UI->bNear) C.Image(UI->RingIcon,Pos-RingSize*.5f,RingSize);
            if(!UI->PromptSuffix.IsEmpty())
            {
                const float Progress=UI->HuntDirector.IsValid()?UI->HuntDirector->ClosetExitProgress():0.f;
                DrawClosetExit(C,Pos,UnitsPerPixel.Y,MousePixels,Progress,UI->PromptSuffix);
            }
        }
    }
    return C.Layer;
}
int32 SHomeAdventureScreen::HitButton(const FGeometry& G,const FPointerEvent& Event) const
{
    if(!UI.IsValid())return INDEX_NONE;
    if(UI->Modal==EHomeModal::Choice && !UI->AreChoiceOptionsVisible()) return INDEX_NONE;
    const FVector2f S=G.GetLocalSize();const float Scale=FMath::Max(.12f,FMath::Min(S.X/1600.f,S.Y/900.f));
    FVector2f P=FVector2f(G.AbsoluteToLocal(Event.GetScreenSpacePosition()))/Scale;
    for(const auto& B:Buttons(UI->Modal,S/Scale)) if(B.Contains(P)) return B.Id;
    return INDEX_NONE;
}
FReply SHomeAdventureScreen::OnMouseMove(const FGeometry& G,const FPointerEvent& E){Hover=HitButton(G,E);Invalidate(EInvalidateWidgetReason::Paint);return FReply::Handled();}
FReply SHomeAdventureScreen::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    if(E.GetEffectingButton()==EKeys::LeftMouseButton)
    {
        Pressed=HitButton(G,E);
        if(UI.IsValid() && UI->Modal==EHomeModal::Keypad && Pressed>=0 && Pressed<=9)
            UHomeAudioSubsystem::Play2D(UI.Get(),UI->KeyPressSound);
        return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared());
    }
    return FReply::Handled();
}
FReply SHomeAdventureScreen::OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E)
{
    if(UI.IsValid() && UI->Modal==EHomeModal::Keypad)
        return OnMouseButtonDown(G,E);
    return FReply::Handled();
}
FReply SHomeAdventureScreen::OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    if(!UI.IsValid() || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
    int32 Id=HitButton(G,E);
    if(Id==Pressed && Id!=INDEX_NONE)
    {
        if(UI->Modal==EHomeModal::Choice) UI->Choose(Id==1);
        else if(UI->Modal==EHomeModal::Keypad) {if(Id==10) UI->CloseModal(); else UI->EnterDigit(Id);}
    }
    Pressed=INDEX_NONE;
    return FReply::Handled().ReleaseMouseCapture();
}
FReply SHomeAdventureScreen::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    if(UI.IsValid() && !E.IsRepeat())
    {
        if(UI->AreChoiceOptionsVisible())
        {
            if(E.GetKey()==EKeys::Up || E.GetKey()==EKeys::Down) Hover=Hover==1?2:1;
            else if(E.GetKey()==EKeys::Enter && (Hover==1 || Hover==2)) UI->Choose(Hover==1);
        }
    }
    return FReply::Handled();
}
