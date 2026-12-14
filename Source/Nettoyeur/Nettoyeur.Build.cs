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

		// T011 (D038) : le champ de vision des policiers est un maillage construit en C++
		// (UProceduralMeshComponent), fourni par le plugin ProceduralMeshComponent du moteur
		// (actif par defaut, declare aussi dans Nettoyeur.uproject).
		PrivateDependencyModuleNames.Add("ProceduralMeshComponent");

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
