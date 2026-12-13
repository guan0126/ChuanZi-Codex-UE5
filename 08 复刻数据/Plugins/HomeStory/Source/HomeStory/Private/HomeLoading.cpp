#include "HomeLoading.h"
#include "HomeCoverArt.h"
#include "HomeMenu.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

class SHomeLoadingScreen final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SHomeLoadingScreen) {}
        SLATE_ARGUMENT(UTexture2D*, Image)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args)
    {
        SetClipping(EWidgetClipping::ClipToBounds);
        if(UTexture2D* Image=Args._Image)
        {
            const FIntPoint Size=Image->GetImportedSize();
            Brush.SetResourceObject(Image);
            Brush.ImageSize=FVector2f(FMath::Max(1,Size.X),FMath::Max(1,Size.Y));
        }
    }
    float Percent=0.f;
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Draws, int32 Layer, const FWidgetStyle&, bool) const override
    {
        const FVector2f Size=Geometry.GetLocalSize();
        const auto* Solid=FCoreStyle::Get().GetBrush("WhiteBrush");
        FSlateDrawElement::MakeBox(Draws,Layer,Geometry.ToPaintGeometry(),Solid,ESlateDrawEffect::None,FLinearColor::Black);
        if(Brush.GetResourceObject()) DrawHomeCoverArt(Draws,++Layer,Geometry,Brush);
        const FVector2f Origin(Size.X*.055f,Size.Y*.887f);
        const FVector2f Bar(Size.X*.906f,FMath::Max(2.f,Size.Y*.025f));
        const FSlateLayoutTransform Position(Origin);
        FSlateDrawElement::MakeBox(Draws,++Layer,Geometry.ToPaintGeometry(Bar,Position),Solid,ESlateDrawEffect::None,FLinearColor(.05f,.05f,.05f,.88f));
        FSlateDrawElement::MakeBox(Draws,++Layer,Geometry.ToPaintGeometry(FVector2f(Bar.X*Percent,Bar.Y),Position),Solid,ESlateDrawEffect::None,FLinearColor::White);
        return Layer;
    }
private:
    FSlateBrush Brush;
};

bool UHomeLoading::Begin(FName Map, const FString& Options, UTexture2D* Image)
{
    if(IsActive())return true;
    UGameInstance* Instance=GetGameInstance();
    Viewport=Instance->GetGameViewportClient();
    if(!Viewport.IsValid() || !GEngine)return false;
    TargetMap=Map;
    TravelOptions=Options;
    bOpened=false;
    Artwork=Image;
    SAssignNew(Screen,SHomeLoadingScreen).Image(Image);
    Viewport->AddViewportWidgetContent(Screen.ToSharedRef(),30000);
    if(auto* PC=Instance->GetFirstLocalPlayerController())
    {
        FInputModeUIOnly Mode;
        Mode.SetWidgetToFocus(Screen);
        PC->SetInputMode(Mode);
    }

    // Stream the destination's actual runtime dependencies. The map itself must be
    // instantiated by OpenLevel so PIE gets the right world, game mode and options.
    using namespace UE::AssetRegistry;
    IAssetRegistry& Registry=UAssetManager::Get().GetAssetRegistry();
    TArray<FName> Packages;
    Registry.GetDependencies(Map,Packages,EDependencyCategory::Package,EDependencyQuery::Hard | EDependencyQuery::Game);
    TArray<FSoftObjectPath> Paths;
    for(FName Package:Packages)
    {
        TArray<FAssetData> Assets;
        Registry.GetAssetsByPackageName(Package,Assets,true);
        for(const FAssetData& Asset:Assets)
        {
            if(!Asset.HasAnyPackageFlags(PKG_ContainsMap | PKG_EditorOnly) && Asset.IsTopLevelAsset())
                Paths.Add(Asset.GetSoftObjectPath());
        }
    }
    if(!Paths.IsEmpty())Resources=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
    FailureHandle=GEngine->OnTravelFailure().AddWeakLambda(this,[this](UWorld* FailedWorld,ETravelFailure::Type,const FString&)
    {
        if(!FailedWorld || FailedWorld->GetGameInstance()!=GetGameInstance())return;
        Close();
        if(auto* Menus=UHomeMenuSubsystem::ForWorld(FailedWorld))Menus->RestoreAfterFailedTravel();
    });
    TickHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&UHomeLoading::TickTravel));
    return true;
}

bool UHomeLoading::TickTravel(float DeltaSeconds)
{
    UWorld* World=GetGameInstance()->GetWorld();
    if(!World || !Viewport.IsValid() || !Screen.IsValid()){Close();return false;}
    const bool bPreloaded=!Resources || Resources->HasLoadCompleted();
    const bool bReady=bOpened && World->HasBegunPlay() &&
        UGameplayStatics::GetCurrentLevelName(World,true)==FPackageName::GetShortName(TargetMap);
    if(bReady && Screen->Percent>=1.f){Close();return false;}

    // The last tenth represents world creation, BeginPlay and handing off the viewport.
    // Smooth completed work only, so a warmed cache still produces a readable transition.
    const float Target=bReady?1.f:(bPreloaded?.90f:.04f + .86f*Resources->GetLoadProgress());
    Screen->Percent=FMath::Min(Target,Screen->Percent + 1.25f*FMath::Min(DeltaSeconds,.1f));
    Screen->Invalidate(EInvalidateWidgetReason::Paint);
    if(!bOpened && bPreloaded && Screen->Percent>=.90f)
    {
        bOpened=true;
        if(auto* PC=World->GetFirstPlayerController())PC->SetInputMode(FInputModeGameOnly());
        UGameplayStatics::OpenLevel(World,TargetMap,true,TravelOptions);
    }
    return true;
}

void UHomeLoading::Close()
{
    if(TickHandle.IsValid())FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
    TickHandle.Reset();
    if(GEngine && FailureHandle.IsValid())GEngine->OnTravelFailure().Remove(FailureHandle);
    FailureHandle.Reset();
    if(Screen && Viewport.IsValid())Viewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
    Screen.Reset();
    Resources.Reset();
    Artwork=nullptr;
    Viewport.Reset();
}

void UHomeLoading::Deinitialize()
{
    Close();
    Super::Deinitialize();
}
