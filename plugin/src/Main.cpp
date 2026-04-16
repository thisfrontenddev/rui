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

static void RegisterNativeFunctions(RED4ext::v1::PluginHandle aHandle, const RED4ext::v1::Sdk* aSdk)
{
    auto* rtti = RED4ext::CRTTISystem::Get();
    if (!rtti) {
        aSdk->logger->Error(aHandle, "NightUI: RTTI system not available");
        return;
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("NightUIRenderPage", "NightUIRenderPage", &NativeRenderPage);
        if (func) {
            func->AddParam("whandle:inkWidget", "parentWidget");
            func->AddParam("String", "modName");
            func->AddParam("String", "pageName");
            func->SetReturnType("Bool");
            rtti->RegisterFunction(func);
        } else {
            aSdk->logger->Error(aHandle, "NightUI: failed to create NightUIRenderPage");
        }
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("NightUIGetModEntryPage", "NightUIGetModEntryPage", &NativeGetModEntryPage);
        if (func) {
            func->AddParam("String", "modName");
            func->SetReturnType("String");
            rtti->RegisterFunction(func);
        } else {
            aSdk->logger->Error(aHandle, "NightUI: failed to create NightUIGetModEntryPage");
        }
    }

    aSdk->logger->Info(aHandle, "NightUI: native functions registered");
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
        // TODO: RegisterNativeFunctions — CGlobalFunction::Create crashes during Load.
        // Need to investigate proper timing or alternative registration method.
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
