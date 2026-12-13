using UnrealBuildTool;

public class HomeStory : ModuleRules
{
    public HomeStory(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] { "ApplicationCore", "AssetRegistry", "InputCore", "Slate", "SlateCore" });
    }
}
