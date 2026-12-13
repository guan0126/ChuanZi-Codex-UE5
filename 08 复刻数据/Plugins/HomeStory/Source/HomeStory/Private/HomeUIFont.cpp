#include "HomeUIFont.h"
#include "Fonts/CompositeFont.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace
{
TSharedPtr<const FCompositeFont> LoadHomeTypeface()
{
#if PLATFORM_WINDOWS
    const FString WindowsDir = FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot"));
    if (!WindowsDir.IsEmpty())
    {
        const FString FontsDir = FPaths::Combine(WindowsDir, TEXT("Fonts"));
        const FString Regular = FPaths::Combine(FontsDir, TEXT("msyh.ttc"));
        const FString Bold = FPaths::Combine(FontsDir, TEXT("msyhbd.ttc"));
        if (IFileManager::Get().FileExists(*Regular))
        {
            // Face zero in each Windows collection is Microsoft YaHei; later faces are UI variants.
            auto Typeface = MakeShared<FCompositeFont>(TEXT("Regular"), Regular, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            Typeface->DefaultTypeface.AppendFont(TEXT("Bold"), IFileManager::Get().FileExists(*Bold) ? Bold : Regular,
                EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            return Typeface;
        }
    }
#endif
    return nullptr;
}
}

FSlateFontInfo HomeUIFont(float Size, bool bBold)
{
    static const TSharedPtr<const FCompositeFont> Typeface = LoadHomeTypeface();
    const FName Face = bBold ? TEXT("Bold") : TEXT("Regular");
    return Typeface ? FSlateFontInfo(Typeface, Size, Face) : FCoreStyle::GetDefaultFontStyle(Face, Size);
}
