#pragma once

#include "CoreMinimal.h"
#include "HomeMenu.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

class SHomeMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SHomeMenu) {}
        SLATE_ARGUMENT(UHomeMenuSubsystem*,Owner)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args);
    void Refresh();
    virtual bool SupportsKeyboardFocus() const override {return true;}
private:
    TSharedRef<SWidget> Navigation();
    TSharedRef<SWidget> Settings();
    TSharedRef<SWidget> Credits();
    TSharedRef<SWidget> Action(const FString& Caption,TFunction<void()> Callback);
    TSharedRef<SWidget> Label(const FString& Text,int32 Size,bool bStrong=false) const;
    TWeakObjectPtr<UHomeMenuSubsystem> Menu;
    TSharedPtr<SWidget> FadeContent;
    FSlateBrush Backdrop;
    FLinearColor Ink=FLinearColor::White;
    double AppearedAt=0.;
};
