using UnrealBuildTool;

public class AITW_TestEditor : ModuleRules
{
	public AITW_TestEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "EditorSubsystem", "UnrealEd", "AITW_Test" });
	}
}
