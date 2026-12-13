#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UHomeAdventureUI;
class AHomeStoryDirector;
class SHomeStoryOverlay;
class SHomeAdventureScreen final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHomeAdventureScreen) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UHomeAdventureUI>, Presentation)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    void SetChoiceQuestion(const FString& Text,const AHomeStoryDirector* Story);
    void HideChoiceQuestion();
    virtual bool SupportsKeyboardFocus() const override {return true;}
    virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(640,360);}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,
                          int32,const FWidgetStyle&,bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
    TWeakObjectPtr<UHomeAdventureUI> UI;
    TSharedPtr<SHomeStoryOverlay> QuestionPanel;
    int32 Pressed=INDEX_NONE,Hover=INDEX_NONE;
    int32 HitButton(const FGeometry&,const FPointerEvent&) const;
};
