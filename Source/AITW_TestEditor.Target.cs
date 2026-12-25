// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;
using System.Collections.Generic;

public class AITW_TestEditorTarget : TargetRules
{
	public AITW_TestEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("AITW_Test");
		ExtraModuleNames.Add("AITW_TestEditor");
		ExtraModuleNames.Add("ColorCube");

		// UBT's MSVC toolchain emits the IFC for the lamp's named module.
		if (Platform == UnrealTargetPlatform.Win64)
		{
			bEnableCppModules = true;
			ExtraModuleNames.Add("SosLamp");
		}
	}
}
