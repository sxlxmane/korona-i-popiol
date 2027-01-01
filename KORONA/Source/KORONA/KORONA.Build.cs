using UnrealBuildTool;

// Widok, sterowanie i sieć. Czyta stan z KoronaSim.
public class KORONA : ModuleRules
{
	public KORONA(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;      // pliki mają własne nazwy kolorów w anonimowych przestrzeniach
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "KoronaSim" });
		if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "Slate", "SlateCore", "RenderCore", "AnimationCore", "Landscape", "Foliage", "RHI", "MeshDescription", "StaticMeshDescription", "HTTP", "Sockets", "Networking", "MoviePlayer", "ApplicationCore", "NetCore", "AssetRegistry" });
	}
}
