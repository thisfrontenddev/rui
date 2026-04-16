#include <RED4ext/RED4ext.hpp>
#include <RED4ext/RTTISystem.hpp>
#include <RED4ext/GameStates.hpp>
#include <RED4ext/Scripting/Functions.hpp>
#include <RED4ext/Scripting/Stack.hpp>
#include "NightUI.hpp"

// =============================================================================
// Native functions exposed to redscript
// =============================================================================

static void NativeRenderPage(RED4ext::IScriptable* aContext,
                              RED4ext::CStackFrame* aFrame,
                              bool* aOut,
                              int64_t a4)
{
    RED4ext::WeakHandle<RED4ext::IScriptable> parentHandle;
    RED4ext::CString modName;
    RED4ext::CString pageName;

    RED4ext::GetParameter(aFrame, &parentHandle);
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &pageName);
    aFrame->code++;

    bool result = false;
    if (!parentHandle.Expired()) {
        result = NightUI::RenderPageIntoWidget(
            parentHandle.instance,
            modName.c_str(),
            pageName.c_str()
        );
    }

    if (aOut) {
        *aOut = result;
    }
}

static void NativeGetModEntryPage(RED4ext::IScriptable* aContext,
                                   RED4ext::CStackFrame* aFrame,
                                   RED4ext::CString* aOut,
                                   int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::GetParameter(aFrame, &modName);
    aFrame->code++;

    RED4ext::CString result("");
    auto* mod = NightUI::NightUISystem::Get().GetMod(modName.c_str());
    if (mod) {
        result = RED4ext::CString(mod->config.entryPage.c_str());
    }

    if (aOut) {
        *aOut = result;
    }
}

// Called by RED4ext after all RTTI types are registered — safe to create functions here
static void PostRegisterTypes()
{
    auto* rtti = RED4ext::CRTTISystem::Get();
    RED4ext::CBaseFunction::Flags flags = {.isNative = true, .isStatic = true};

    {
        auto* func = RED4ext::CGlobalFunction::Create("NightUIRenderPage", "NightUIRenderPage", &NativeRenderPage);
        func->flags = flags;
        func->AddParam("whandle:inkWidget", "parentWidget");
        func->AddParam("String", "modName");
        func->AddParam("String", "pageName");
        func->SetReturnType("Bool");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("NightUIGetModEntryPage", "NightUIGetModEntryPage", &NativeGetModEntryPage);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }
}

static void RegisterTypes()
{
    // No custom types to register — NightUI only uses global functions
}

// =============================================================================
// RED4ext entry points
// =============================================================================

RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle aHandle,
                                         RED4ext::v1::EMainReason aReason,
                                         const RED4ext::v1::Sdk* aSdk)
{
    switch (aReason)
    {
    case RED4ext::v1::EMainReason::Load:
    {
        NightUI::SetSdkContext(aHandle, aSdk);
        aSdk->logger->Info(aHandle, "NightUI v0.1.0 loading...");
        NightUI::NightUISystem::Get().Initialize();

        // Register native functions via RTTI callbacks — they fire later when
        // the RTTI system is fully initialized (not during Load).
        auto* rtti = RED4ext::CRTTISystem::Get();
        rtti->AddRegisterCallback(RegisterTypes);
        rtti->AddPostRegisterCallback(PostRegisterTypes);

        aSdk->logger->Info(aHandle, "NightUI loaded successfully!");
        break;
    }
    case RED4ext::v1::EMainReason::Unload:
    {
        aSdk->logger->Info(aHandle, "NightUI unloading...");
        NightUI::NightUISystem::Get().Shutdown();
        break;
    }
    }
    return true;
}

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* aInfo)
{
    aInfo->name = L"NightUI";
    aInfo->author = L"Modder";
    aInfo->version = RED4EXT_V1_SEMVER(0, 1, 0);
    aInfo->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    aInfo->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports()
{
    return RED4EXT_API_VERSION_1;
}
