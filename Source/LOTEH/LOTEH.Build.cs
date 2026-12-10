// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class LOTEH : ModuleRules
{
    public LOTEH(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // Every sub folder of the module is an include path, so #include "X.h" keeps working
        // wherever X.h lives. New or renamed folders need no further change here
        PublicIncludePaths.Add(ModuleDirectory);
        foreach (string Dir in Directory.GetDirectories(ModuleDirectory, "*", SearchOption.AllDirectories))
        {
            PublicIncludePaths.Add(Dir);
        }

        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "DeveloperSettings", "UMG", "Slate", "SlateCore" });

        PrivateDependencyModuleNames.AddRange(new string[] { });
    }
}