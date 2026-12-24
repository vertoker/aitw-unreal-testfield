using UnrealBuildTool;

public class ColorCube : ModuleRules
{
	public ColorCube(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivatePCHHeaderFile = "Private/ColorCubePCH.h";

		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.Add("UnrealEd");
		}
	}
}
