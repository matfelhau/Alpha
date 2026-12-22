using UnrealBuildTool;

public class Hordespill : ModuleRules
{
	public Hordespill(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Filene bygges hver for seg. Slaatt sammen kolliderer like navn i ulike filer, og bare naar arbeidskopien er ren.
		bUseUnity = false;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "ProceduralMeshComponent", "Slate", "SlateCore", "Json", "JsonUtilities", "ImageCore", "MeshDescription", "StaticMeshDescription" });
	}
}
