// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

#include "Effects/VestigeBurstEffectsLibrary.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/SecureHash.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "Dom/JsonObject.h"
#include "Misc/PackageName.h"
#include "NiagaraEffectType.h"
#include "NiagaraEmitter.h"
#include "NiagaraScript.h"
#include "NiagaraTypes.h"
#include "NiagaraExternalSystemEditorUtilities.h"
#include "NiagaraPlatformSet.h"
#include "NiagaraSystem.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "VestigeEditorLog.h"

namespace
{
	/** The engine's template emitter every burst starts from (not inheritable, so the copy keeps no link to it). */
	constexpr const TCHAR* TemplateEmitterPath = TEXT("/Niagara/DefaultAssets/Templates/Emitters/DirectionalBurst");

	const FName SpecHashKey(TEXT("VestigeBurstSpec"));

	/** Raised when the library's own mapping from a spec to the stack changes, so the saved assets are rebuilt. */
	constexpr int32 BuildVersion = 3;

	/** AddVelocity's bool input (named so in the stack) that makes the speed follow a distribution along the cone axis. */
	constexpr const TCHAR* UseVelocityDistributionInput = TEXT("Module.UseVelDistribution");

	/** Logs what an edit context collected. Returns true when it collected errors. */
	bool LogErrors(const FNiagaraExternalEditContext& Context, const TCHAR* What)
	{
		for (const FText& Error : Context.Errors)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("%s: %s"), What, *Error.ToString());
		}
		return Context.HasErrors();
	}

	template <typename ObjectType> ObjectType* FindOrLoad(const FString& AssetPath)
	{
		const FString ObjectPath = AssetPath + TEXT(".") + FPackageName::GetShortName(AssetPath);
		return LoadObject<ObjectType>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	bool IsAssetPathValid(const FString& AssetPath)
	{
		if (FPackageName::IsValidLongPackageName(AssetPath, true))
		{
			return true;
		}
		UE_LOG(LogVestigeEditor, Error, TEXT("'%s' isn't a valid asset path (expected /Game/Folder/Name)."), *AssetPath);
		return false;
	}

	FString DescribeValue(const FNiagaraExt_StackInputValue& Value)
	{
		if (!Value.IsValid())
		{
			return TEXT("(none)");
		}
		if (const FNiagaraExt_StackInputData_Enum* EnumValue = Value.GetPtr<FNiagaraExt_StackInputData_Enum>())
		{
			return FString::Printf(TEXT("Enum %s = %s"), *EnumValue->EnumName.ToString(), *EnumValue->DisplayName.ToString());
		}
		if (const FNiagaraExt_StackInputData_HlslExpression* Expression = Value.GetPtr<FNiagaraExt_StackInputData_HlslExpression>())
		{
			return FString::Printf(TEXT("Hlsl %s"), *Expression->HlslExpression);
		}
		if (const FNiagaraExt_StackInputData_Linked* Linked = Value.GetPtr<FNiagaraExt_StackInputData_Linked>())
		{
			return FString::Printf(TEXT("Linked %s"), *Linked->LinkedVariable.Name.ToString());
		}
		if (const FNiagaraExt_StackInputData_DynamicInput* Dynamic = Value.GetPtr<FNiagaraExt_StackInputData_DynamicInput>())
		{
			return FString::Printf(TEXT("Dynamic %s"), *GetNameSafe(Dynamic->DynamicInputAsset));
		}
		FString Text;
		Value.GetScriptStruct()->ExportText(Text, Value.GetMemory(), nullptr, nullptr, PPF_None, nullptr);
		return FString::Printf(TEXT("%s %s"), *Value.GetScriptStruct()->GetName(), *Text);
	}

	/** The display names of an enum input's options, which are all the stack accepts for it (the enumerators are called NewEnumeratorN). */
	TArray<TSharedPtr<FJsonValue>> DescribeEnumOptions(const FNiagaraTypeDefinition& Type)
	{
		TArray<TSharedPtr<FJsonValue>> Options;
		if (const UEnum* Enum = Type.GetEnum())
		{
			for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
			{
				Options.Add(MakeShared<FJsonValueString>(FString::Printf(
					TEXT("%s = %s"), *Enum->GetNameStringByIndex(Index), *Enum->GetDisplayNameTextByIndex(Index).ToString())));
			}
		}
		return Options;
	}

	TSharedRef<FJsonObject> DescribeChain(const FNiagaraExt_DynamicInputChain& Chain)
	{
		TArray<TSharedPtr<FJsonValue>> Inputs;
		for (const FNiagaraExt_DynamicInputChainRef& Input : Chain.Inputs)
		{
			Inputs.Add(MakeShared<FJsonValueObject>(DescribeChain(Input.Get())));
		}
		TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetStringField(TEXT("name"), Chain.Name.ToString());
		Json->SetStringField(TEXT("type"), Chain.Type.GetName());
		Json->SetBoolField(TEXT("visible"), Chain.bIsVisible);
		Json->SetBoolField(TEXT("editable"), Chain.bIsEditable);
		Json->SetBoolField(TEXT("static_switch"), Chain.bIsStaticSwitch);
		Json->SetStringField(TEXT("value"), DescribeValue(Chain.Value));
		Json->SetArrayField(TEXT("options"), DescribeEnumOptions(Chain.Type));
		Json->SetArrayField(TEXT("inputs"), Inputs);
		return Json;
	}

	TSharedRef<FJsonObject> DescribeScript(
		UNiagaraSystem* System, FName EmitterName, FName ScriptName, FNiagaraExternalEditContext& Context)
	{
		const FNiagaraExt_StackItemReference Reference(System, EmitterName, ScriptName);
		FNiagaraExt_ScriptStackTopology Topology;
		TArray<FNiagaraExt_ModuleInputValues> Values;
		UNiagaraExternalEditUtilities::GetScriptStackTopology(Reference, Topology, Context);
		UNiagaraExternalEditUtilities::GetScriptStackInputValues(Reference, Values, Context);

		TArray<TSharedPtr<FJsonValue>> Modules;
		for (int32 ModuleIndex = 0; ModuleIndex < Topology.Modules.Num(); ++ModuleIndex)
		{
			const FNiagaraExt_ModuleTopology& Module = Topology.Modules[ModuleIndex];
			const FNiagaraExt_ModuleInputValues* ModuleValues = Values.IsValidIndex(ModuleIndex) ? &Values[ModuleIndex] : nullptr;
			TArray<TSharedPtr<FJsonValue>> Inputs;
			for (int32 InputIndex = 0; InputIndex < Module.Inputs.Num(); ++InputIndex)
			{
				const FNiagaraExt_StackInputTopology& Input = Module.Inputs[InputIndex];
				TSharedRef<FJsonObject> InputJson = MakeShared<FJsonObject>();
				InputJson->SetStringField(TEXT("name"), Input.Name.ToString());
				InputJson->SetStringField(TEXT("type"), Input.Type.GetName());
				InputJson->SetBoolField(TEXT("visible"), Input.bIsVisible);
				InputJson->SetBoolField(TEXT("editable"), Input.bIsEditable);
				InputJson->SetBoolField(TEXT("static_switch"), Input.bIsStaticSwitch);
				InputJson->SetArrayField(TEXT("options"), DescribeEnumOptions(Input.Type));
				if (ModuleValues && ModuleValues->Inputs.IsValidIndex(InputIndex))
				{
					const FNiagaraExt_StackInputValue& Value = ModuleValues->Inputs[InputIndex].Value;
					InputJson->SetStringField(TEXT("value"), DescribeValue(Value));
					if (Value.GetPtr<FNiagaraExt_StackInputData_DynamicInput>() != nullptr)
					{
						FNiagaraExt_StackItemReference InputReference(Reference);
						InputReference.ModuleName = Module.ModuleName;
						InputReference.InputNameStack = {Input.Name};
						FNiagaraExt_DynamicInputChainRef Chain;
						UNiagaraExternalEditUtilities::GetDynamicInputChain(InputReference, Chain, Context);
						InputJson->SetObjectField(TEXT("chain"), DescribeChain(Chain.Get()));
					}
				}
				Inputs.Add(MakeShared<FJsonValueObject>(InputJson));
			}
			TSharedRef<FJsonObject> ModuleJson = MakeShared<FJsonObject>();
			ModuleJson->SetStringField(TEXT("name"), Module.ModuleName.ToString());
			ModuleJson->SetStringField(TEXT("script"), GetNameSafe(Module.ModuleScript));
			ModuleJson->SetBoolField(TEXT("enabled"), Module.Enabled);
			ModuleJson->SetArrayField(TEXT("inputs"), Inputs);
			Modules.Add(MakeShared<FJsonValueObject>(ModuleJson));
		}
		TSharedRef<FJsonObject> ScriptJson = MakeShared<FJsonObject>();
		ScriptJson->SetStringField(TEXT("script"), ScriptName.ToString());
		ScriptJson->SetArrayField(TEXT("modules"), Modules);
		return ScriptJson;
	}

	TSharedRef<FJsonObject> DescribeEmitter(UNiagaraSystem* System, const FName EmitterName, FNiagaraExternalEditContext& Context)
	{
		static const FName ScriptNames[] = {
			TEXT("EmitterSpawnScript"), TEXT("EmitterUpdateScript"), TEXT("ParticleSpawnScript"), TEXT("ParticleUpdateScript")};
		TArray<TSharedPtr<FJsonValue>> Scripts;
		for (const FName ScriptName : ScriptNames)
		{
			Scripts.Add(MakeShared<FJsonValueObject>(DescribeScript(System, EmitterName, ScriptName, Context)));
		}

		const FNiagaraExt_StackItemReference EmitterReference(System, EmitterName);
		FNiagaraExt_EmitterTopology Topology;
		UNiagaraExternalEditUtilities::GetEmitterTopology(EmitterReference, Topology, Context);
		FNiagaraExt_EmitterData EmitterData;
		UNiagaraExternalEditUtilities::GetEmitterData(EmitterReference, EmitterData, Context);

		TArray<TSharedPtr<FJsonValue>> Renderers;
		for (const FNiagaraExt_RendererRef& Renderer : Topology.Renderers)
		{
			FNiagaraExt_StackItemReference RendererReference(System, EmitterName);
			RendererReference.RendererIndex = Renderer.RendererIndex;
			FNiagaraExt_RendererData RendererData;
			UNiagaraExternalEditUtilities::GetRendererData(RendererReference, RendererData, Context);
			TSharedRef<FJsonObject> RendererJson = MakeShared<FJsonObject>();
			RendererJson->SetStringField(TEXT("class"), GetNameSafe(Renderer.RendererClass.Get()));
			RendererJson->SetStringField(TEXT("properties"), RendererData.PropertyValues);
			Renderers.Add(MakeShared<FJsonValueObject>(RendererJson));
		}

		TSharedRef<FJsonObject> EmitterJson = MakeShared<FJsonObject>();
		EmitterJson->SetStringField(TEXT("name"), EmitterName.ToString());
		EmitterJson->SetBoolField(TEXT("enabled"), Topology.bEnabled);
		EmitterJson->SetStringField(
			TEXT("sim_target"), Topology.SimTarget == ENiagaraSimTarget::CPUSim ? TEXT("CPUSim") : TEXT("GPUComputeSim"));
		EmitterJson->SetStringField(TEXT("emitter_data"), EmitterData.PropertyValues);
		EmitterJson->SetArrayField(TEXT("scripts"), Scripts);
		EmitterJson->SetArrayField(TEXT("renderers"), Renderers);
		return EmitterJson;
	}
}

bool UVestigeBurstEffectsLibrary::DescribeNiagaraSystem(UNiagaraSystem* System, FString& OutJson)
{
	OutJson.Reset();
	if (System == nullptr)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("DescribeNiagaraSystem was given no system."));
		return false;
	}

	FNiagaraExternalEditContext Context(System);
	TArray<TSharedPtr<FJsonValue>> Emitters;
	for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
	{
		Emitters.Add(MakeShared<FJsonValueObject>(DescribeEmitter(System, Handle.GetName(), Context)));
	}
	TArray<TSharedPtr<FJsonValue>> SystemScripts;
	SystemScripts.Add(MakeShared<FJsonValueObject>(DescribeScript(System, NAME_None, TEXT("SystemSpawnScript"), Context)));
	SystemScripts.Add(MakeShared<FJsonValueObject>(DescribeScript(System, NAME_None, TEXT("SystemUpdateScript"), Context)));

	FNiagaraExt_SystemData SystemData;
	UNiagaraExternalEditUtilities::GetSystemData(System, SystemData, Context);

	// Every emitter object stored under the system, which is more than the live ones when a removed emitter was left behind.
	TArray<TSharedPtr<FJsonValue>> EmitterObjects;
	ForEachObjectWithOuter(System,
		[&EmitterObjects](UObject* Object)
		{
			if (Object->IsA<UNiagaraEmitter>())
			{
				EmitterObjects.Add(MakeShared<FJsonValueString>(Object->GetName()));
			}
		});

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetArrayField(TEXT("emitter_objects"), EmitterObjects);
	Root->SetStringField(TEXT("system"), System->GetPathName());
	Root->SetStringField(TEXT("effect_type"), GetNameSafe(System->GetEffectType()));
	Root->SetStringField(TEXT("system_data"), SystemData.PropertyValues);
	Root->SetArrayField(TEXT("system_scripts"), SystemScripts);
	Root->SetArrayField(TEXT("emitters"), Emitters);

	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutJson);
	FJsonSerializer::Serialize(Root, Writer);
	return !LogErrors(Context, TEXT("DescribeNiagaraSystem"));
}

namespace
{
	const FName SystemUpdateScript(TEXT("SystemUpdateScript"));
	const FName EmitterUpdateScript(TEXT("EmitterUpdateScript"));
	const FName ParticleSpawnScript(TEXT("ParticleSpawnScript"));
	const FName ParticleUpdateScript(TEXT("ParticleUpdateScript"));

	/** The modules of the template and the new one, by the function names the stack knows them by (from DescribeNiagaraSystem). */
	const FName SystemStateModule(TEXT("SystemState"));
	const FName EmitterStateModule(TEXT("EmitterState"));
	const FName SpawnBurstModule(TEXT("SpawnBurst_Instantaneous"));
	const FName InitializeParticleModule(TEXT("InitializeParticle"));
	const FName AddVelocityModule(TEXT("AddVelocity"));
	const FName GravityModule(TEXT("GravityForce"));
	const FName DragModule(TEXT("Drag"));
	const FName ScaleColourModule(TEXT("ScaleColor"));
	const FName SpeedStretchModule(TEXT("ScaleSpriteSizeBySpeed"));
	const FName ScaleSizeModule(TEXT("ScaleSpriteSize"));
	constexpr const TCHAR* ScaleSizeModulePath = TEXT("/Niagara/Modules/Update/Size/ScaleSpriteSize");

	/** What the particles shrink to and darken to by the end of their life, as a fraction of their start. */
	constexpr float SizeAtEndOfLife = 0.3f;
	constexpr float BrightnessAtEndOfLife = 0.6f;
	/** The system and each emitter play for this long, longer than any particle's life (s). */
	constexpr float LoopDuration = 1.0f;
	/** The effects quality level the Low spawn count scale applies to (0 is Low). */
	constexpr int32 LowQualityLevel = 0;
	/** The cone is around straight up. */
	const FVector3f ConeAxis(0.0f, 0.0f, 1.0f);

	/** Sets the inputs of one system's stack, stopping at the first error the edit context collects. */
	class FStackInputs
	{
	public:
		FStackInputs(UNiagaraSystem* InSystem, FNiagaraExternalEditContext& InContext) : System(InSystem), Context(InContext) {}

		void SetFloat(const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs, const float Value)
		{
			FNiagaraExt_StackInputValue Data;
			Data.InitializeAs<FNiagaraFloat>().Value = Value;
			Set(Emitter, Script, Module, Inputs, Data);
		}

		void SetInt(const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs, const int32 Value)
		{
			FNiagaraExt_StackInputValue Data;
			Data.InitializeAs<FNiagaraInt32>().Value = Value;
			Set(Emitter, Script, Module, Inputs, Data);
		}

		void SetBool(const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs, const bool bValue)
		{
			FNiagaraExt_StackInputValue Data;
			Data.InitializeAs<FNiagaraBool>().SetValue(bValue);
			Set(Emitter, Script, Module, Inputs, Data);
		}

		void SetColour(const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs, const FLinearColor& Value)
		{
			FNiagaraExt_StackInputValue Data;
			Data.InitializeAs<FLinearColor>(Value);
			Set(Emitter, Script, Module, Inputs, Data);
		}

		void SetVector3(const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs, const FVector3f& Value)
		{
			FNiagaraExt_StackInputValue Data;
			Data.InitializeAs(TVariantStructure<FVector3f>::Get(), reinterpret_cast<const uint8*>(&Value));
			Set(Emitter, Script, Module, Inputs, Data);
		}

		void SetExpression(
			const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs, const FString& Expression)
		{
			FNiagaraExt_StackInputValue Data;
			Data.InitializeAs<FNiagaraExt_StackInputData_HlslExpression>().HlslExpression = Expression;
			Set(Emitter, Script, Module, Inputs, Data);
		}

		/**
		 * Sets an enum input to the option whose display name is DisplayName. The stack names its enumerators
		 * NewEnumeratorN, which says nothing, so the option is found by the name the editor shows: an engine update that renames
		 * or removes it fails here instead of silently changing the look.
		 */
		void SetEnum(const FName Emitter, const FName Script, const FName Module, const FName Input, const TCHAR* DisplayName)
		{
			if (Context.HasErrors())
			{
				return;
			}
			const FNiagaraExt_StackItemReference Reference = MakeReference(Emitter, Script, Module, {Input});
			FNiagaraExt_StackInputTopology Topology;
			UNiagaraExternalEditUtilities::GetStackInputTopology(Reference, Topology, Context);
			UEnum* Enum = Topology.Type.GetEnum();
			if (Context.HasErrors() || Enum == nullptr)
			{
				Context.Error(FText::FromString(FString::Printf(TEXT("%s isn't an enum input."), *Input.ToString())));
				return;
			}
			for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
			{
				if (Enum->GetDisplayNameTextByIndex(Index).ToString() == DisplayName)
				{
					FNiagaraExt_StackInputValue Data;
					FNiagaraExt_StackInputData_Enum& EnumData = Data.InitializeAs<FNiagaraExt_StackInputData_Enum>();
					EnumData.Enum = Enum;
					EnumData.EnumName = Enum->GetNameByIndex(Index);
					Set(Emitter, Script, Module, {Input}, Data);
					return;
				}
			}
			Context.Error(FText::FromString(
				FString::Printf(TEXT("%s has no option '%s'. Did the engine rename it?"), *Input.ToString(), DisplayName)));
		}

		FNiagaraExt_StackItemReference MakeReference(
			const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs) const
		{
			FNiagaraExt_StackItemReference Reference(System, Emitter, Script, Module);
			Reference.InputNameStack = Inputs;
			return Reference;
		}

	private:
		void Set(const FName Emitter, const FName Script, const FName Module, const TArray<FName>& Inputs,
			const FNiagaraExt_StackInputValue& Data)
		{
			if (Context.HasErrors())
			{
				return;
			}
			UNiagaraExternalEditUtilities::SetStackInputData(MakeReference(Emitter, Script, Module, Inputs), Data, Context);
		}

		UNiagaraSystem* System;
		FNiagaraExternalEditContext& Context;
	};

	FString HashSpec(const FVestigeBurstSystemSpec& Spec)
	{
		FString Text;
		FVestigeBurstSystemSpec::StaticStruct()->ExportText(Text, &Spec, nullptr, nullptr, PPF_None, nullptr);
		return FMD5::HashAnsiString(*FString::Printf(TEXT("%d %s"), BuildVersion, *Text));
	}

	bool IsSpecValid(const FVestigeBurstSystemSpec& Spec)
	{
		if (Spec.EffectType == nullptr || Spec.Emitters.IsEmpty())
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("A burst system needs an effect type and at least one emitter."));
			return false;
		}
		TSet<FName> Names;
		for (const FVestigeBurstEmitterSpec& Row : Spec.Emitters)
		{
			if (Row.EmitterName.IsNone() || Names.Contains(Row.EmitterName) || Row.Material == nullptr || Row.Count < 1
				|| Row.LifetimeMin <= 0.0f || Row.LifetimeMax < Row.LifetimeMin || Row.SpeedMax < Row.SpeedMin || Row.SizeMax < Row.SizeMin)
			{
				UE_LOG(LogVestigeEditor, Error,
					TEXT("Burst emitter '%s' is missing, repeated, has no material or has values out of order."),
					*Row.EmitterName.ToString());
				return false;
			}
			Names.Add(Row.EmitterName);
		}
		return true;
	}

	/** Adds one emitter per row from the template, swaps the speed stretch for a plain size scale, and sets the switches the values depend on. */
	void BuildStructure(UNiagaraSystem* System, const FVestigeBurstSystemSpec& Spec, UNiagaraEmitter* Template, UNiagaraScript* ScaleSize,
		FNiagaraExternalEditContext& Context)
	{
		TArray<FName> OldEmitters;
		for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
		{
			OldEmitters.Add(Handle.GetName());
		}
		for (const FName OldEmitter : OldEmitters)
		{
			UNiagaraExternalEditUtilities::RemoveEmitter(FNiagaraExt_StackItemReference(System, OldEmitter), Context);
		}

		FStackInputs Inputs(System, Context);
		Inputs.SetEnum(NAME_None, SystemUpdateScript, SystemStateModule, TEXT("Loop Behavior"), TEXT("Once"));
		for (const FVestigeBurstEmitterSpec& Row : Spec.Emitters)
		{
			if (Context.HasErrors())
			{
				return;
			}
			FNiagaraExt_EmitterTopology Topology;
			UNiagaraExternalEditUtilities::AddEmitter(Template, Row.EmitterName, Topology, Context);

			FNiagaraExt_ModuleTopology NewModule;
			FNiagaraExt_StackItemReference AfterStretch(System, Row.EmitterName, ParticleUpdateScript, SpeedStretchModule);
			UNiagaraExternalEditUtilities::AddModule(AfterStretch, ScaleSize, NewModule, Context);
			UNiagaraExternalEditUtilities::RemoveModule(AfterStretch, Context);

			Inputs.SetEnum(Row.EmitterName, EmitterUpdateScript, EmitterStateModule, TEXT("Life Cycle Mode"), TEXT("Self"));
			Inputs.SetEnum(Row.EmitterName, EmitterUpdateScript, EmitterStateModule, TEXT("Loop Behavior"), TEXT("Once"));
			Inputs.SetEnum(Row.EmitterName, ParticleSpawnScript, InitializeParticleModule, TEXT("Lifetime Mode"), TEXT("Random"));
			Inputs.SetEnum(Row.EmitterName, ParticleSpawnScript, InitializeParticleModule, TEXT("Color Mode"), TEXT("Direct Set"));
			Inputs.SetEnum(
				Row.EmitterName, ParticleSpawnScript, InitializeParticleModule, TEXT("Sprite Size Mode"), TEXT("Random Uniform"));
			Inputs.SetEnum(Row.EmitterName, ParticleSpawnScript, AddVelocityModule, TEXT("Velocity Mode"), TEXT("In Cone"));
			Inputs.SetEnum(Row.EmitterName, ParticleUpdateScript, ScaleSizeModule, TEXT("Scale Sprite Size Mode"), TEXT("Uniform"));
		}
	}

	/** Sets every row's values. Needs the switches of BuildStructure set and the stack refreshed, so it runs in a fresh edit context. */
	void SetValues(UNiagaraSystem* System, const FVestigeBurstSystemSpec& Spec, FNiagaraExternalEditContext& Context)
	{
		FStackInputs Inputs(System, Context);
		Inputs.SetFloat(NAME_None, SystemUpdateScript, SystemStateModule, {TEXT("Loop Duration")}, LoopDuration);
		for (const FVestigeBurstEmitterSpec& Row : Spec.Emitters)
		{
			const FName Emitter = Row.EmitterName;
			Inputs.SetFloat(Emitter, EmitterUpdateScript, EmitterStateModule, {TEXT("Loop Duration")}, LoopDuration);
			Inputs.SetInt(Emitter, EmitterUpdateScript, SpawnBurstModule, {TEXT("Spawn Count")}, Row.Count);

			Inputs.SetFloat(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("Lifetime Min")}, Row.LifetimeMin);
			Inputs.SetFloat(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("Lifetime Max")}, Row.LifetimeMax);
			Inputs.SetColour(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("Color")}, Row.Colour);
			Inputs.SetFloat(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("Uniform Sprite Size Min")}, Row.SizeMin);
			Inputs.SetFloat(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("Uniform Sprite Size Max")}, Row.SizeMax);
			Inputs.SetBool(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("UsePositionOffset")}, Row.StartHeight != 0.0f);
			if (Row.StartHeight != 0.0f)
			{
				Inputs.SetVector3(Emitter, ParticleSpawnScript, InitializeParticleModule, {TEXT("Position Offset")},
					FVector3f(0.0f, 0.0f, Row.StartHeight));
			}

			// Off, the module hands each particle a speed from the table's min/max; on (its default) it scales the speed by a
			// distribution along the cone axis, which left the bursts far slower than the table says.
			Inputs.SetBool(Emitter, ParticleSpawnScript, AddVelocityModule, {UseVelocityDistributionInput}, false);
			Inputs.SetVector3(Emitter, ParticleSpawnScript, AddVelocityModule, {TEXT("Cone Axis")}, ConeAxis);
			Inputs.SetFloat(Emitter, ParticleSpawnScript, AddVelocityModule, {TEXT("Cone Angle")}, Row.ConeDegrees);
			Inputs.SetFloat(Emitter, ParticleSpawnScript, AddVelocityModule, {TEXT("Velocity Speed"), TEXT("Minimum")}, Row.SpeedMin);
			Inputs.SetFloat(Emitter, ParticleSpawnScript, AddVelocityModule, {TEXT("Velocity Speed"), TEXT("Maximum")}, Row.SpeedMax);

			Inputs.SetVector3(Emitter, ParticleUpdateScript, GravityModule, {TEXT("Gravity")}, FVector3f(0.0f, 0.0f, Row.Gravity));
			Inputs.SetFloat(Emitter, ParticleUpdateScript, DragModule, {TEXT("Drag"), TEXT("Minimum")}, Row.Drag);
			Inputs.SetFloat(Emitter, ParticleUpdateScript, DragModule, {TEXT("Drag"), TEXT("Maximum")}, Row.Drag);

			Inputs.SetExpression(Emitter, ParticleUpdateScript, ScaleColourModule, {TEXT("Scale RGB")},
				FString::Printf(TEXT("lerp(float3(1.0, 1.0, 1.0), float3(%g, %g, %g), Particles.NormalizedAge)"), BrightnessAtEndOfLife,
					BrightnessAtEndOfLife, BrightnessAtEndOfLife));
			Inputs.SetExpression(Emitter, ParticleUpdateScript, ScaleSizeModule, {TEXT("Uniform Scale Factor")},
				FString::Printf(TEXT("lerp(1.0, %g, Particles.NormalizedAge)"), SizeAtEndOfLife));
		}
	}
}

namespace
{
	/** Sets each emitter's sprite material through the renderer's own property setter, which handles the change notifications. */
	void SetMaterials(UNiagaraSystem* System, const FVestigeBurstSystemSpec& Spec, FNiagaraExternalEditContext& Context)
	{
		for (const FVestigeBurstEmitterSpec& Row : Spec.Emitters)
		{
			FNiagaraExt_StackItemReference Reference(System, Row.EmitterName);
			Reference.RendererIndex = 0;
			FNiagaraExt_RendererData Data;
			Data.PropertyValues =
				FString::Printf(TEXT("{\"Material\": \"%s'%s'\"}"), *Row.Material->GetClass()->GetPathName(), *Row.Material->GetPathName());
			UNiagaraExternalEditUtilities::SetRendererData(Reference, Data, Context);
		}
	}

	/** Checks what the template gives and the build relies on: one sprite renderer, simulated on the CPU. */
	bool CheckEmitters(UNiagaraSystem* System, const FVestigeBurstSystemSpec& Spec)
	{
		for (const FVestigeBurstEmitterSpec& Row : Spec.Emitters)
		{
			const FNiagaraEmitterHandle* Handle = System->GetEmitterHandles().FindByPredicate(
				[&Row](const FNiagaraEmitterHandle& Candidate)
				{
					return Candidate.GetName() == Row.EmitterName;
				});
			const FVersionedNiagaraEmitterData* Data = Handle ? Handle->GetEmitterData() : nullptr;
			if (Data == nullptr || Data->SimTarget != ENiagaraSimTarget::CPUSim || Data->GetRenderers().Num() != 1)
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("Burst emitter '%s' isn't one CPU-simulated sprite emitter."),
					*Row.EmitterName.ToString());
				return false;
			}
		}
		return true;
	}

	/**
	 * Checks that the compiled system scripts bind the system's and every enabled emitter's ExecutionState. A system script that
	 * doesn't leaves that emitter Disabled at run time: it never spawns and nothing reports it.
	 */
	bool AreEmittersBound(const UNiagaraSystem* System)
	{
		bool bBound = System->GetSystemExecutionStateAccessor().IsValid();
		if (!bBound)
		{
			UE_LOG(LogVestigeEditor, Error, TEXT("%s: the compiled system scripts don't bind the system's ExecutionState."),
				*System->GetName());
		}
		const TArray<FNiagaraEmitterHandle>& Handles = System->GetEmitterHandles();
		const TConstArrayView<FNiagaraDataSetAccessor<ENiagaraExecutionState>> Accessors = System->GetEmitterExecutionStateAccessors();
		for (int32 Index = 0; Index < Handles.Num(); ++Index)
		{
			if (Handles[Index].GetIsEnabled() && !(Accessors.IsValidIndex(Index) && Accessors[Index].IsValid()))
			{
				UE_LOG(LogVestigeEditor, Error, TEXT("%s: the compiled system scripts don't bind the ExecutionState of emitter '%s'."),
					*System->GetName(), *Handles[Index].GetName().ToString());
				bBound = false;
			}
		}
		return bBound;
	}

	/**
	 * Compiles the system and returns whether it is free of compile errors. The stack issues (GetStackIssues) aren't read: it builds a
	 * view model with widgets, which a headless commandlet has no Slate application for, and it crashes there.
	 */
	bool CompilesClean(UNiagaraSystem* System, FNiagaraExternalEditContext& Context)
	{
		// Forced: an unforced request can keep compiled data that no longer matches the emitters just added. The saved system then
		// lacks the first emitter's ExecutionState in its system scripts, and at run time that emitter is disabled and never spawns.
		System->RequestCompile(true);
		System->WaitForCompilationComplete(false, false);

		FNiagaraExt_SystemCompileState CompileState;
		UNiagaraExternalEditUtilities::GetSystemCompileState(System, CompileState, Context);
		for (const FNiagaraExt_ScriptCompileInfo& Script : CompileState.Scripts)
		{
			for (const FNiagaraExt_CompileEvent& Event : Script.CompileEvents)
			{
				if (Event.Severity == ENiagaraExt_CompileEventSeverity::Error)
				{
					UE_LOG(LogVestigeEditor, Error, TEXT("%s: compile error in %s %s: %s"), *System->GetName(),
						*Script.EmitterName.ToString(), *Script.ScriptName.ToString(), *Event.Message);
				}
			}
		}
		return !CompileState.bHasErrors && !LogErrors(Context, TEXT("MakeBurstSystem compile")) && AreEmittersBound(System);
	}

	void SetBounds(UNiagaraSystem* System, const FVestigeBurstSystemSpec& Spec)
	{
		System->Modify();
		System->SetEffectType(Spec.EffectType);
		System->bFixedBounds = true;
		System->SetFixedBounds(FBox(FVector(-Spec.BoundsExtent.X, -Spec.BoundsExtent.Y, 0.0), Spec.BoundsExtent));
	}
}

bool UVestigeBurstEffectsLibrary::MakeBurstEffectType(const FString& AssetPath, const FVestigeBurstEffectTypeSpec& Spec, bool& bOutChanged)
{
	bOutChanged = false;
	if (!IsAssetPathValid(AssetPath))
	{
		return false;
	}

	UNiagaraEffectType* EffectType = FindOrLoad<UNiagaraEffectType>(AssetPath);
	const bool bMade = EffectType == nullptr;
	if (bMade)
	{
		UPackage* Package = CreatePackage(*AssetPath);
		EffectType =
			NewObject<UNiagaraEffectType>(Package, *FPackageName::GetShortName(AssetPath), RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(EffectType);
	}

	FNiagaraSystemScalabilitySettingsArray SystemSettings;
	FNiagaraSystemScalabilitySettings& System = SystemSettings.Settings.AddDefaulted_GetRef();
	System.bCullByDistance = true;
	System.MaxDistance = Spec.CullDistance;
	System.bCullMaxInstanceCount = true;
	System.MaxInstances = Spec.MaxInstances;
	System.bCullPerSystemMaxInstanceCount = false;

	FNiagaraEmitterScalabilitySettingsArray EmitterSettings;
	FNiagaraEmitterScalabilitySettings& Low = EmitterSettings.Settings.AddDefaulted_GetRef();
	Low.Platforms = FNiagaraPlatformSet(FNiagaraPlatformSet::CreateQualityLevelMask(LowQualityLevel));
	Low.bScaleSpawnCount = true;
	Low.SpawnCountScale = Spec.LowSpawnCountScale;

	const bool bSame = !bMade && EffectType->UpdateFrequency == ENiagaraScalabilityUpdateFrequency::SpawnOnly
		&& FNiagaraSystemScalabilitySettingsArray::StaticStruct()->CompareScriptStruct(
			&EffectType->SystemScalabilitySettings, &SystemSettings, PPF_None)
		&& FNiagaraEmitterScalabilitySettingsArray::StaticStruct()->CompareScriptStruct(
			&EffectType->EmitterScalabilitySettings, &EmitterSettings, PPF_None);
	if (bSame)
	{
		return true;
	}

	EffectType->Modify();
	EffectType->UpdateFrequency = ENiagaraScalabilityUpdateFrequency::SpawnOnly;
	EffectType->SystemScalabilitySettings = SystemSettings;
	EffectType->EmitterScalabilitySettings = EmitterSettings;
	EffectType->PostEditChange();
	EffectType->MarkPackageDirty();
	bOutChanged = true;
	return true;
}

bool UVestigeBurstEffectsLibrary::MakeBurstSystem(
	const FString& AssetPath, const FVestigeBurstSystemSpec& Spec, const bool bRebuild, bool& bOutChanged)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(UVestigeBurstEffectsLibrary::MakeBurstSystem);
	bOutChanged = false;
	if (!IsAssetPathValid(AssetPath) || !IsSpecValid(Spec))
	{
		return false;
	}
	UNiagaraEmitter* Template = LoadObject<UNiagaraEmitter>(nullptr, TemplateEmitterPath);
	UNiagaraScript* ScaleSize = LoadObject<UNiagaraScript>(nullptr, ScaleSizeModulePath);
	if (Template == nullptr || ScaleSize == nullptr)
	{
		UE_LOG(LogVestigeEditor, Error, TEXT("The template emitter %s or the module %s isn't there."), TemplateEmitterPath,
			ScaleSizeModulePath);
		return false;
	}

	FNiagaraExternalEditContext Creation;
	UNiagaraSystem* System = FindOrLoad<UNiagaraSystem>(AssetPath);
	const bool bMade = System == nullptr;
	if (bMade)
	{
		System = UNiagaraExternalEditUtilities::CreateNiagaraSystem(
			FPackageName::GetShortName(AssetPath), FPackageName::GetLongPackagePath(AssetPath), nullptr, Creation);
	}
	if (System == nullptr || LogErrors(Creation, TEXT("MakeBurstSystem")))
	{
		return false;
	}

	const FString SpecHash = HashSpec(Spec);
	UPackage* Package = System->GetOutermost();
	if (!bMade && !bRebuild && Package->GetMetaData().GetValue(System, SpecHashKey) == SpecHash)
	{
		return true;
	}

	// Only a finished build carries a hash, so a build that fails halfway can't pass for the finished one in this session.
	Package->GetMetaData().RemoveValue(System, SpecHashKey);
	{
		FNiagaraExternalEditContext Structure(System);
		BuildStructure(System, Spec, Template, ScaleSize, Structure);
		if (LogErrors(Structure, TEXT("MakeBurstSystem structure")))
		{
			return false;
		}
	}
	{
		FNiagaraExternalEditContext Values(System);
		SetValues(System, Spec, Values);
		SetMaterials(System, Spec, Values);
		if (LogErrors(Values, TEXT("MakeBurstSystem values")) || !CheckEmitters(System, Spec))
		{
			return false;
		}
	}
	SetBounds(System, Spec);
	{
		FNiagaraExternalEditContext Diagnostics(System);
		if (!CompilesClean(System, Diagnostics))
		{
			return false;
		}
	}

	Package->GetMetaData().SetValue(System, SpecHashKey, *SpecHash);
	System->MarkPackageDirty();
	bOutChanged = true;
	return true;
}
