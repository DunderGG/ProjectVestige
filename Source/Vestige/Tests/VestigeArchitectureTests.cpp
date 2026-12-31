// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#if WITH_DEV_AUTOMATION_TESTS

#include "CQTest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// A namespace keeps the fixture's short name from hiding other declarations in unity builds.
namespace VestigeArchitectureTests
{
	using FVestigeDependencies = TMap<FString, TArray<FString>>;

	/** Direct runtime dependencies from Architecture.md section 14. Own headers and Core are implicit. */
	const FVestigeDependencies Dependencies = {
		{TEXT("Core"), {}},
		{TEXT("AbilitySystem"), {}},
		{TEXT("Interaction"), {TEXT("AbilitySystem")}},
		{TEXT("Content"), {TEXT("AbilitySystem")}},
		{TEXT("Time"), {TEXT("Content")}},
		{TEXT("Inventory"), {TEXT("AbilitySystem"), TEXT("Content")}},
		{TEXT("Farming"), {TEXT("AbilitySystem"), TEXT("Content"), TEXT("Interaction"), TEXT("Inventory"), TEXT("Time")}},
		{TEXT("Characters"), {TEXT("AbilitySystem"), TEXT("Content"), TEXT("Farming"), TEXT("Interaction"), TEXT("Time")}},
		{TEXT("Save"), {TEXT("AbilitySystem"), TEXT("Content"), TEXT("Time")}},
		{TEXT("Player"),
			{TEXT("AbilitySystem"), TEXT("Characters"), TEXT("Content"), TEXT("Farming"), TEXT("Interaction"), TEXT("Inventory"),
				TEXT("Save"), TEXT("Time")}},
		{TEXT("Audio"), {TEXT("Characters"), TEXT("Content"), TEXT("Time")}},
		{TEXT("UI"),
			{TEXT("AbilitySystem"), TEXT("Audio"), TEXT("Characters"), TEXT("Content"), TEXT("Farming"), TEXT("Interaction"),
				TEXT("Inventory"), TEXT("Player"), TEXT("Save"), TEXT("Time")}},
		{TEXT("Game"),
			{TEXT("AbilitySystem"), TEXT("Content"), TEXT("Farming"), TEXT("Inventory"), TEXT("Player"), TEXT("Time"), TEXT("UI")}},
	};

	const TCHAR* const EditorModuleName = TEXT("VestigeEditor");
	const TCHAR* const TestsFolder = TEXT("Tests");
	const TCHAR* const TemplateFolder = TEXT("Template");
	const TCHAR* const CoreFolder = TEXT("Core");

	/** A shared dependency is fine unless it is still on the current path. */
	FString CheckFolder(const FVestigeDependencies& Graph, const FString& Folder, TArray<FString>& Path, TSet<FString>& Checked)
	{
		if (Checked.Contains(Folder))
		{
			return FString();
		}
		if (Path.Contains(Folder))
		{
			return FString::Printf(TEXT("Dependency cycle: %s -> %s"), *FString::Join(Path, TEXT(" -> ")), *Folder);
		}
		Path.Add(Folder);
		for (const FString& Target : Graph.FindChecked(Folder))
		{
			if (!Graph.Contains(Target))
			{
				return FString::Printf(TEXT("%s/ declares unknown dependency %s/."), *Folder, *Target);
			}
			const FString Problem = CheckFolder(Graph, Target, Path, Checked);
			if (!Problem.IsEmpty())
			{
				return Problem;
			}
		}
		Path.Pop();
		Checked.Add(Folder);
		return FString();
	}

	FString GetDependencyProblem(const FVestigeDependencies& Graph)
	{
		if (!Graph.Contains(CoreFolder) || !Graph.FindChecked(CoreFolder).IsEmpty())
		{
			return TEXT("Core/ must exist and declare no dependencies because every folder can include it.");
		}
		TArray<FString> Path;
		TSet<FString> Checked;
		for (const auto& Entry : Graph)
		{
			const FString Problem = CheckFolder(Graph, Entry.Key, Path, Checked);
			if (!Problem.IsEmpty())
			{
				return Problem;
			}
		}
		return FString();
	}

	/** Why a file in Folder may not include one of our headers from IncludedFolder, or an empty string if it may. */
	FString GetIncludeProblem(const FVestigeDependencies& Graph, const FString& Folder, const FString& IncludedFolder)
	{
		if (IncludedFolder == TestsFolder)
		{
			return TEXT("Only tests may include test files.");
		}
		if ((Folder != TemplateFolder && !Graph.Contains(Folder)) || (IncludedFolder != TemplateFolder && !Graph.Contains(IncludedFolder)))
		{
			return FString::Printf(TEXT("Unknown folder in %s/ -> %s/."), *Folder, *IncludedFolder);
		}
		if (Folder == TemplateFolder || Folder == IncludedFolder || IncludedFolder == CoreFolder)
		{
			return FString();
		}
		if (IncludedFolder == TemplateFolder)
		{
			if (Folder == TEXT("Player") || Folder == TEXT("Audio") || Folder == TEXT("UI") || Folder == TEXT("Game"))
			{
				return FString();
			}
			return TEXT("Only Player/, Audio/, UI/ and Game/ may include the template code.");
		}
		if (!Graph.FindChecked(Folder).Contains(IncludedFolder))
		{
			return FString::Printf(TEXT("%s/ has no direct dependency on %s/."), *Folder, *IncludedFolder);
		}
		return FString();
	}
	/** The path inside the quotes of an #include "..." line, or an empty string for any other line. */
	FString GetQuotedInclude(const FString& Line)
	{
		const FString Trimmed = Line.TrimStartAndEnd();
		if (!Trimmed.StartsWith(TEXT("#include \"")))
		{
			return FString();
		}
		const int32 Start = Trimmed.Find(TEXT("\"")) + 1;
		const int32 End = Trimmed.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start);
		return End > Start ? Trimmed.Mid(Start, End - Start) : FString();
	}

	/** The module's source folder, which only exists where the game is built from source. */
	FString GetSourceDir()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::GameSourceDir(), TEXT("Vestige")));
	}

	/** Whether File is a C++ header or source file. */
	bool IsCodeFile(const FString& File)
	{
		const FString Extension = FPaths::GetExtension(File);
		return Extension == TEXT("h") || Extension == TEXT("cpp");
	}

	/** File's path from SourceDir ("Farming/FarmGrid.cpp"). */
	FString GetRelativePath(const FString& File, const FString& SourceDir)
	{
		FString RelativePath = File;
		FPaths::MakePathRelativeTo(RelativePath, *(SourceDir + TEXT("/")));
		return RelativePath;
	}

	/**
	 * The engine's log macros, which our code calls only through VESTIGE_LOG (Systems.md, section 21). The template code
	 * keeps its own lines, and the macro itself is built on UE_LOGFMT.
	 */
	const TCHAR* const DirectLogMacros[] = {TEXT("UE_LOG("), TEXT("UE_CLOG("), TEXT("UE_LOGFMT("), TEXT("UE_CLOGFMT(")};
	const TCHAR* const LogMacroFile = TEXT("Core/VestigeLog.h");

	TEST_CLASS(Architecture, "Vestige")
	{
		TEST_METHOD(LogsUseTheSenderMacro)
		{
			const FString SourceDir = GetSourceDir();
			if (!FPaths::DirectoryExists(SourceDir))
			{
				AddInfo(FString::Printf(TEXT("Skipped: there is no source folder at %s."), *SourceDir));
				return;
			}

			TArray<FString> Files;
			IFileManager::Get().FindFilesRecursive(Files, *SourceDir, TEXT("*.*"), true, false);
			int32 FilesChecked = 0;
			for (const FString& File : Files)
			{
				const FString RelativePath = GetRelativePath(File, SourceDir);
				if (!IsCodeFile(File) || RelativePath == LogMacroFile || RelativePath.StartsWith(FString(TemplateFolder) + TEXT("/"))
					|| RelativePath.StartsWith(FString(TestsFolder) + TEXT("/")))
				{
					continue;
				}

				++FilesChecked;
				TArray<FString> Lines;
				FFileHelper::LoadFileToStringArray(Lines, *File);
				for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
				{
					for (const TCHAR* Macro : DirectLogMacros)
					{
						if (Lines[LineIndex].Contains(Macro, ESearchCase::CaseSensitive))
						{
							AddError(FString::Printf(TEXT("%s(%d) calls %s directly. Log through VESTIGE_LOG with the system's category "
														  "(Systems.md section 21)."),
								*RelativePath, LineIndex + 1, Macro));
						}
					}
				}
			}

			ASSERT_THAT(IsTrue(FilesChecked > 0));
		}

		TEST_METHOD(SharedDependenciesGrantOnlyDirectAccess)
		{
			const FVestigeDependencies Graph = {{CoreFolder, {}}, {TEXT("Shared"), {}}, {TEXT("Left"), {TEXT("Shared")}},
				{TEXT("Right"), {TEXT("Shared")}}, {TEXT("Root"), {TEXT("Left"), TEXT("Right")}}};
			ASSERT_THAT(IsTrue(GetDependencyProblem(Graph).IsEmpty()));
			ASSERT_THAT(IsTrue(GetIncludeProblem(Graph, TEXT("Left"), TEXT("Shared")).IsEmpty()));
			ASSERT_THAT(IsTrue(GetIncludeProblem(Graph, TEXT("Right"), TEXT("Shared")).IsEmpty()));
			ASSERT_THAT(IsFalse(GetIncludeProblem(Graph, TEXT("Right"), TEXT("Left")).IsEmpty()));
			ASSERT_THAT(IsFalse(GetIncludeProblem(Graph, TEXT("Root"), TEXT("Shared")).IsEmpty()));
			ASSERT_THAT(IsTrue(GetIncludeProblem(Graph, TEXT("Left"), TEXT("Left")).IsEmpty()));
			ASSERT_THAT(IsTrue(GetIncludeProblem(Graph, TEXT("Left"), CoreFolder).IsEmpty()));
		}

		TEST_METHOD(UnusedDeclarationsCannotFormCycles)
		{
			const FVestigeDependencies Cycle = {
				{CoreFolder, {}}, {TEXT("A"), {TEXT("B")}}, {TEXT("B"), {TEXT("C")}}, {TEXT("C"), {TEXT("A")}}};
			ASSERT_THAT(IsFalse(GetDependencyProblem(Cycle).IsEmpty()));
			const FVestigeDependencies ImplicitCycle = {{CoreFolder, {TEXT("A")}}, {TEXT("A"), {}}};
			ASSERT_THAT(IsFalse(GetDependencyProblem(ImplicitCycle).IsEmpty()));
		}

		TEST_METHOD(UnknownFoldersAreRejected)
		{
			const FVestigeDependencies Graph = {{CoreFolder, {}}, {TEXT("A"), {TEXT("Missing")}}};
			ASSERT_THAT(IsFalse(GetDependencyProblem(Graph).IsEmpty()));
			ASSERT_THAT(IsFalse(GetIncludeProblem(Graph, TEXT("Missing"), CoreFolder).IsEmpty()));
			ASSERT_THAT(IsFalse(GetIncludeProblem(Graph, TEXT("A"), TEXT("Missing")).IsEmpty()));
		}

		TEST_METHOD(TemplateAccessIsExplicit)
		{
			ASSERT_THAT(IsTrue(GetIncludeProblem(Dependencies, TEXT("Player"), TemplateFolder).IsEmpty()));
			ASSERT_THAT(IsFalse(GetIncludeProblem(Dependencies, TEXT("Farming"), TemplateFolder).IsEmpty()));
			ASSERT_THAT(IsTrue(GetIncludeProblem(Dependencies, TemplateFolder, CoreFolder).IsEmpty()));
			ASSERT_THAT(IsFalse(GetIncludeProblem(Dependencies, TemplateFolder, TestsFolder).IsEmpty()));
		}

		TEST_METHOD(IncludeDirection)
		{
			const FString ProblemWithDeclarations = GetDependencyProblem(Dependencies);
			if (!ProblemWithDeclarations.IsEmpty())
			{
				AddError(ProblemWithDeclarations);
				return;
			}
			const FString SourceDir = GetSourceDir();
			if (!FPaths::DirectoryExists(SourceDir))
			{
				AddInfo(FString::Printf(TEXT("Skipped: there is no source folder at %s."), *SourceDir));
				return;
			}

			TArray<FString> Files;
			IFileManager::Get().FindFilesRecursive(Files, *SourceDir, TEXT("*.*"), true, false);
			TSet<FString> OurHeaderNames;
			for (const FString& File : Files)
			{
				if (FPaths::GetExtension(File) == TEXT("h"))
				{
					OurHeaderNames.Add(FPaths::GetCleanFilename(File));
				}
			}

			int32 FilesChecked = 0;
			for (const FString& File : Files)
			{
				if (!IsCodeFile(File))
				{
					continue;
				}

				const FString RelativePath = GetRelativePath(File, SourceDir);
				FString Folder;
				FString Rest;
				if (!RelativePath.Split(TEXT("/"), &Folder, &Rest) || Folder == TestsFolder)
				{
					continue;
				}

				if (Folder != TemplateFolder && !Dependencies.Contains(Folder))
				{
					AddError(FString::Printf(TEXT("%s is in %s/, which isn't declared. Add the folder to Dependencies in this test and "
												  "to Architecture.md section 14."),
						*RelativePath, *Folder));
					continue;
				}

				++FilesChecked;
				TArray<FString> Lines;
				FFileHelper::LoadFileToStringArray(Lines, *File);
				for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
				{
					const FString Include = GetQuotedInclude(Lines[LineIndex]);
					FString IncludedFolder;
					FString IncludedFile;
					if (Include.IsEmpty() || Include.EndsWith(TEXT(".generated.h")))
					{
						continue;
					}
					if (!Include.Split(TEXT("/"), &IncludedFolder, &IncludedFile))
					{
						// A bare name is fine for engine headers ("CoreMinimal.h"), not for ours.
						if (OurHeaderNames.Contains(Include))
						{
							AddError(FString::Printf(TEXT("%s(%d) includes \"%s\" without its folder. Include our headers by their "
														  "path from the module root."),
								*RelativePath, LineIndex + 1, *Include));
						}
						continue;
					}

					// Engine headers have folders too ("Engine/World.h"); only paths that exist in our source are ours.
					const bool bOurs = FPaths::FileExists(FPaths::Combine(SourceDir, Include));
					const FString Problem = bOurs ? GetIncludeProblem(Dependencies, Folder, IncludedFolder) : FString();
					if (!Problem.IsEmpty())
					{
						AddError(FString::Printf(
							TEXT("%s(%d) includes %s. %s (Architecture.md section 14)"), *RelativePath, LineIndex + 1, *Include, *Problem));
					}
				}
			}

			ASSERT_THAT(IsTrue(FilesChecked > 0));
		}

		TEST_METHOD(TheEditorModuleIsEditorOnly)
		{
			const FString SourceDir = GetSourceDir();
			if (!FPaths::DirectoryExists(SourceDir))
			{
				AddInfo(FString::Printf(TEXT("Skipped: there is no source folder at %s."), *SourceDir));
				return;
			}
			const FString EditorSourceDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::GameSourceDir(), EditorModuleName));
			const FString GameTargetFile = FPaths::Combine(FPaths::GameSourceDir(), TEXT("Vestige.Target.cs"));
			ASSERT_THAT(IsTrue(FPaths::DirectoryExists(EditorSourceDir), TEXT("the editor module's source folder is missing")));

			// The project lists the module as an Editor module, which no game target loads.
			FString Project;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(Project, *FPaths::GetProjectFilePath())));
			Project.ReplaceInline(TEXT(" "), TEXT(""));
			const FString ModuleEntry = FString::Printf(TEXT("\"Name\":\"%s\""), EditorModuleName);
			const int32 EntryStart = Project.Find(ModuleEntry);
			ASSERT_THAT(IsTrue(EntryStart != INDEX_NONE, TEXT("Vestige.uproject doesn't list the editor module")));
			const int32 EntryEnd = Project.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, EntryStart);
			ASSERT_THAT(IsTrue(EntryEnd != INDEX_NONE));
			ASSERT_THAT(IsTrue(Project.Mid(EntryStart, EntryEnd - EntryStart).Contains(TEXT("\"Type\":\"Editor\"")),
				TEXT("Vestige.uproject doesn't give the editor module the type Editor")));

			// The game target doesn't name it.
			FString GameTarget;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(GameTarget, *GameTargetFile)));
			ASSERT_THAT(IsFalse(GameTarget.Contains(EditorModuleName), TEXT("Vestige.Target.cs names the editor module")));

			// Nothing in the game module includes one of its headers.
			TArray<FString> Files;
			IFileManager::Get().FindFilesRecursive(Files, *SourceDir, TEXT("*.*"), true, false);
			int32 FilesChecked = 0;
			for (const FString& File : Files)
			{
				if (!IsCodeFile(File))
				{
					continue;
				}
				++FilesChecked;
				TArray<FString> Lines;
				FFileHelper::LoadFileToStringArray(Lines, *File);
				for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
				{
					const FString Include = GetQuotedInclude(Lines[LineIndex]);
					if (!Include.IsEmpty() && FPaths::FileExists(FPaths::Combine(EditorSourceDir, Include)))
					{
						AddError(FString::Printf(TEXT("%s(%d) includes %s, a header of the editor module, which the game doesn't load."),
							*GetRelativePath(File, SourceDir), LineIndex + 1, *Include));
					}
				}
			}
			ASSERT_THAT(IsTrue(FilesChecked > 0));
		}

		/** The farmer's hair needs the plugin. Other plugins may switch it on today, so the project names it itself. */
		TEST_METHOD(TheHairPluginIsNamed)
		{
			FString Project;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(Project, *FPaths::GetProjectFilePath())));
			Project.ReplaceInline(TEXT(" "), TEXT(""));
			const int32 EntryStart = Project.Find(TEXT("\"Name\":\"HairStrands\""));
			ASSERT_THAT(IsTrue(EntryStart != INDEX_NONE, TEXT("Vestige.uproject doesn't list HairStrands")));
			const int32 EntryEnd = Project.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, EntryStart);
			ASSERT_THAT(IsTrue(EntryEnd != INDEX_NONE));
			ASSERT_THAT(IsTrue(Project.Mid(EntryStart, EntryEnd - EntryStart).Contains(TEXT("\"Enabled\":true")),
				TEXT("Vestige.uproject doesn't enable HairStrands")));
		}
	};
}

#endif
