// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "AITW_Test.h"
#include "GameFramework/CheatManagerDefines.h"
#include "Modules/ModuleManager.h"

#if UE_BUILD_DEVELOPMENT && UE_WITH_CHEAT_MANAGER
#include "QA/AITWQACheats.h"

class FAITWTestModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		QACheats.Register<UAITWQACheats>();
	}

	virtual void ShutdownModule() override
	{
		QACheats.Unregister();
	}

private:
	FCheatManagerExtensionRegistration QACheats;
};

IMPLEMENT_PRIMARY_GAME_MODULE(FAITWTestModule, AITW_Test, "AITW_Test");
#else
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, AITW_Test, "AITW_Test");
#endif
