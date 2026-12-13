#pragma once

#include "Layout/Geometry.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/SlateBrush.h"

// The caller clips to its viewport so all story artwork uses the same centered crop.
inline void DrawHomeCoverArt(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry, const FSlateBrush& Brush)
{
    const FVector2f Screen = Geometry.GetLocalSize();
    const FVector2f Source = Brush.ImageSize;
    if (FMath::Min(Screen.X, Screen.Y) <= 0.f || FMath::Min(Source.X, Source.Y) <= 0.f)
        return;
    const FVector2f Size = Source * FMath::Max(Screen.X / Source.X, Screen.Y / Source.Y);
    const FVector2f Origin = (Screen - Size) * .5f;
    FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Origin)), &Brush);
}
