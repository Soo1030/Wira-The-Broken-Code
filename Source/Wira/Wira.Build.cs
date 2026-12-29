using UnrealBuildTool;

public class Wira : ModuleRules
{
    public Wira(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // Resolve includes such as "Characters/WiraCharacter.h" from Source/Wira.
        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "AIModule",
            "NavigationSystem",
            "UMG",
            "Slate",
            "SlateCore",
            "HeadMountedDisplay",
            "XRBase", "ControlRig", "RigVM"
        });
    }
}
