#include "HomeHallPainting.h"
#include "HomeAdventureDirector.h"
#include "HomeAudio.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AHomeHallPainting::AHomeHallPainting()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("WallMount")));
    Hinge=CreateDefaultSubobject<USceneComponent>(TEXT("FallingFrame"));
    Hinge->SetupAttachment(RootComponent);
    Frame=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Painting"));
    Frame->SetupAttachment(Hinge);
    Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Frame->SetGenerateOverlapEvents(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Art(TEXT("/Game/Fab/PSX_Motel_Kit_Free_-_Motel_Room_Sampler/painting_motel/StaticMeshes/painting_motel.painting_motel"));
    if(Art.Succeeded())Frame->SetStaticMesh(Art.Object);
}
void AHomeHallPainting::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if(!Frame->GetStaticMesh())return;
    const FBoxSphereBounds Bounds=Frame->GetStaticMesh()->GetBounds();
    const FVector Extent=Bounds.BoxExtent;
    int32 DepthAxis=0;
    if(Extent.Y<Extent[DepthAxis])DepthAxis=1;
    if(Extent.Z<Extent[DepthAxis])DepthAxis=2;
    const int32 VerticalAxis=DepthAxis==2?1:2;
    const int32 WidthAxis=3-DepthAxis-VerticalAxis;
    FVector Front=FVector::ZeroVector,Up=FVector::ZeroVector;
    Front[DepthAxis]=1.;Up[VerticalAxis]=1.;
    const FQuat Face=FRotationMatrix::MakeFromXZ(Front,Up).ToQuat().Inverse();
    const float Scale=PaintingWidth/FMath::Max(1.,2.*Extent[WidthAxis]);
    Frame->SetRelativeTransform(FTransform(Face,-Face.RotateVector(Bounds.Origin*Scale),FVector(Scale)));
}
void AHomeHallPainting::BeginPlay()
{
    Super::BeginPlay();
    Adventure=AHomeAdventureDirector::Find(this);
    const FVector From=GetActorLocation()+GetActorForwardVector()*44.f;
    FHitResult Floor;
    FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(HomePaintingFloor),false,this);
    const bool bHit=GetWorld()->LineTraceSingleByChannel(Floor,From,From-FVector(0,0,450),ECC_WorldStatic,TraceParams);
    const double RestHeight=Frame->GetStaticMesh()?Frame->GetStaticMesh()->GetBounds().BoxExtent.GetMin()*Frame->GetComponentScale().GetAbsMin():2.5;
    DropHeight=FMath::Max(0.,GetActorLocation().Z-(bHit?Floor.ImpactPoint.Z:0.)-RestHeight-.15);
}
void AHomeHallPainting::SetFallPosition(float T)
{
    const float Rotate=FMath::SmoothStep(0.f,1.f,T);
    Hinge->SetRelativeLocationAndRotation(FVector(44.f*T,0.f,-DropHeight*T*T),FRotator(90.f*Rotate,-6.f*Rotate,0.f));
}
void AHomeHallPainting::Tick(float Delta)
{
    Super::Tick(Delta);
    if(!Adventure.IsValid())Adventure=AHomeAdventureDirector::Find(this);
    if(!bFalling)
    {
        if(Adventure.IsValid() && Adventure->HallPaintingFell()){SetFallPosition(1.f);SetActorTickEnabled(false);return;}
        const APawn* Pawn=UGameplayStatics::GetPlayerPawn(this,0);
        if(!Pawn)return;
        const FVector Here=GetActorTransform().InverseTransformPositionNoScale(Pawn->GetActorLocation());
        if(Here.X<0. || Here.X>TriggerDepth || FMath::Abs(Here.Y)>TriggerHalfWidth || FMath::Abs(Here.Z)>210.)return;
        bFalling=true;
        if(Adventure.IsValid())Adventure->RecordHallPaintingFall();
    }
    FallSeconds+=Delta;
    const float Duration=FMath::Max(.28f,FMath::Sqrt(2.f*DropHeight/980.f));
    const float T=FMath::Min(1.f,FallSeconds/Duration);
    SetFallPosition(T);
    if(T>=1.f)
    {
        UHomeAudioSubsystem::PaintingDrop(this,Hinge->GetComponentLocation());
        SetActorTickEnabled(false);
    }
}
