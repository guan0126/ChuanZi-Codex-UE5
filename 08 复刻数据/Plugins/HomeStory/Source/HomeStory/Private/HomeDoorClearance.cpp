#include "HomeDoorClearance.h"
#include "HomeAudio.h"

#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogHomeDoor, Log, All);

namespace
{
    struct FLeafSweep
    {
        FVector2D Pivot, Closed, Open;
        double Length, Angle;

        FLeafSweep(const AActor* Passage, const AActor* Hinge, bool bDouble, double SignedAngle)
        {
            Pivot = FVector2D(Hinge->GetActorLocation());
            const FVector2D TowardCenter = FVector2D(Passage->GetActorLocation()) - Pivot;
            Closed = TowardCenter.GetSafeNormal();
            Length = FMath::Max(0., TowardCenter.Size() * (bDouble ? 1. : 2.) - 2.);
            const double Hand = FVector2D::DotProduct(Closed, FVector2D(Passage->GetActorForwardVector()));
            Angle = FMath::Clamp(Hand >= 0. ? SignedAngle : -SignedAngle, -180., 180.);
            Open = Closed.GetRotated(Angle);
        }

        // Distance from a pawn capsule axis to the sector between the current
        // leaf and its closed position. Include both radial edges and the tip.
        bool Touches(const FVector2D& Center, double Radius) const
        {
            const FVector2D Offset = Center - Pivot;
            if (Offset.SizeSquared() > FMath::Square(Length + Radius)) return false;
            const double Bearing = FMath::RadiansToDegrees(FMath::Atan2(
                FVector2D::CrossProduct(Closed, Offset), FVector2D::DotProduct(Closed, Offset)));
            if (Bearing >= FMath::Min(0., Angle) && Bearing <= FMath::Max(0., Angle)) return true;
            auto TouchesEdge = [&](const FVector2D& Edge)
            {
                const double Along = FMath::Clamp(FVector2D::DotProduct(Offset, Edge), 0., Length);
                return (Offset - Edge * Along).SizeSquared() <= FMath::Square(Radius);
            };
            return TouchesEdge(Closed) || TouchesEdge(Open);
        }
    };
}

bool UHomeDoorClearance::IsDoorSweepOccupied(AActor* Passage, AActor* Hinge, AActor* SecondHinge, double SignedAngle)
{
    if (!IsValid(Passage) || !IsValid(Hinge) || !Passage->GetWorld()) return true;
    if (Passage->ActorHasTag(TEXT("HomeFinalExitHeldOpen")) || Passage->ActorHasTag(TEXT("HomeKeypadHeldOpen"))) return true;
    const bool bDouble = IsValid(SecondHinge);
    const FLeafSweep First(Passage, Hinge, bDouble, SignedAngle);
    TOptional<FLeafSweep> Second;
    if (bDouble) Second.Emplace(Passage, SecondHinge, true, SignedAngle);
    for (TActorIterator<APawn> It(Passage->GetWorld()); It; ++It)
    {
        const APawn* Pawn = *It;
        if (Pawn->IsHidden() || !Pawn->GetActorEnableCollision()) continue;
        const FVector Center = Pawn->GetActorLocation();
        const double HalfHeight = Pawn->GetSimpleCollisionHalfHeight();
        if (Center.Z + HalfHeight < Hinge->GetActorLocation().Z ||
            Center.Z - HalfHeight > Hinge->GetActorLocation().Z + 190.) continue;
        // The leaf is 7 cm thick. The 6 cm allowance covers the brass latch.
        const double Radius = Pawn->GetSimpleCollisionRadius() + 6.;
        auto OccupiedAt = [&](const FVector2D& Position)
        {
            return First.Touches(Position, Radius) || (Second && Second->Touches(Position, Radius));
        };
        if (OccupiedAt(FVector2D(Center)) || OccupiedAt(FVector2D(Center + Pawn->GetVelocity() * .12))) return true;
    }
    return false;
}

void UHomeDoorClearance::PlayDoorMotionSound(AActor* Passage, USoundBase* Sound, float Volume)
{
    if (!IsValid(Passage) || !IsValid(Sound) || !Passage->GetWorld()) return;
    static const FName SettingsName(TEXT("HomeDoorSoundAttenuation"));
    auto* Settings = FindObjectFast<USoundAttenuation>(Passage, SettingsName);
    if (!Settings)
    {
        Settings = NewObject<USoundAttenuation>(Passage, SettingsName);
        Settings->Attenuation.bAttenuate = true;
        Settings->Attenuation.bSpatialize = true;
        Settings->Attenuation.AttenuationShapeExtents.X = 1450.;
        Settings->Attenuation.FalloffDistance = 1800.f;
    }
    const auto Clip=UHomeAudioSubsystem::Effect(Passage,Sound);
    if(Clip.Sound && Clip.Volume>0.f) UGameplayStatics::PlaySoundAtLocation(Passage,Clip.Sound,Passage->GetActorLocation(),Volume*Clip.Volume,1.f,0.f,Settings);
    UE_LOG(LogHomeDoor, Verbose, TEXT("%s %s %.2f"), *Passage->GetName(), *Sound->GetName(), Volume);
}
