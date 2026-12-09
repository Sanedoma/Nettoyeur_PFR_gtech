// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Nettoyeur : ModuleRules
{
	public Nettoyeur(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG" });

		// T006 : la barre de la ceinture (UWidgetCeinture) construit ses cases en C++ et regle
		// leur police (FSlateFontInfo, alignements) : types des modules Slate et SlateCore.
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
