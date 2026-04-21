#include <RED4ext/RED4ext.hpp>
#include <RED4ext/RTTISystem.hpp>
#include <RED4ext/GameStates.hpp>
#include <RED4ext/Scripting/Functions.hpp>
#include <RED4ext/Scripting/Stack.hpp>
#include "Rui.hpp"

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
        result = Rui::RenderPageIntoWidget(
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
    auto* mod = Rui::RuiSystem::Get().GetMod(modName.c_str());
    if (mod) {
        result = RED4ext::CString(mod->config.entryPage.c_str());
    }

    if (aOut) {
        *aOut = result;
    }
}

static void NativeGetModCount(RED4ext::IScriptable* aContext,
                              RED4ext::CStackFrame* aFrame,
                              int32_t* aOut,
                              int64_t a4)
{
    aFrame->code++;
    if (aOut) {
        *aOut = static_cast<int32_t>(Rui::RuiSystem::Get().GetModNames().size());
    }
}

static void NativeGetModNameByIndex(RED4ext::IScriptable* aContext,
                                     RED4ext::CStackFrame* aFrame,
                                     RED4ext::CString* aOut,
                                     int64_t a4)
{
    int32_t index;
    RED4ext::GetParameter(aFrame, &index);
    aFrame->code++;

    if (aOut) {
        auto names = Rui::RuiSystem::Get().GetModNames();
        if (index >= 0 && index < static_cast<int32_t>(names.size())) {
            *aOut = RED4ext::CString(names[index].c_str());
        } else {
            *aOut = RED4ext::CString("");
        }
    }
}

static void NativeGetModLabel(RED4ext::IScriptable* aContext,
                               RED4ext::CStackFrame* aFrame,
                               RED4ext::CString* aOut,
                               int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::GetParameter(aFrame, &modName);
    aFrame->code++;

    if (aOut) {
        auto* mod = Rui::RuiSystem::Get().GetMod(modName.c_str());
        if (mod && !mod->config.injectLabel.empty()) {
            *aOut = RED4ext::CString(mod->config.injectLabel.c_str());
        } else if (mod) {
            // Fall back to mod name from config
            *aOut = RED4ext::CString(mod->config.mod.c_str());
        } else {
            *aOut = RED4ext::CString("");
        }
    }
}

static void NativeGetModIcon(RED4ext::IScriptable* aContext,
                              RED4ext::CStackFrame* aFrame,
                              RED4ext::CString* aOut,
                              int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::GetParameter(aFrame, &modName);
    aFrame->code++;

    if (aOut) {
        auto* mod = Rui::RuiSystem::Get().GetMod(modName.c_str());
        if (mod && !mod->config.injectIcon.empty()) {
            *aOut = RED4ext::CString(mod->config.injectIcon.c_str());
        } else {
            *aOut = RED4ext::CString("ico_inteli");
        }
    }
}

static void NativeSetString(RED4ext::IScriptable* aContext,
                             RED4ext::CStackFrame* aFrame,
                             void* aOut,
                             int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::CString name;
    RED4ext::CString value;
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &name);
    RED4ext::GetParameter(aFrame, &value);
    aFrame->code++;

    auto* obs = Rui::RuiSystem::Get().GetOrCreateObservable(modName.c_str(), name.c_str());
    if (obs) {
        obs->Set(std::string(value.c_str()));
    }
}

static void NativeSetInt(RED4ext::IScriptable* aContext,
                          RED4ext::CStackFrame* aFrame,
                          void* aOut,
                          int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::CString name;
    int32_t value;
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &name);
    RED4ext::GetParameter(aFrame, &value);
    aFrame->code++;

    auto* obs = Rui::RuiSystem::Get().GetOrCreateObservable(modName.c_str(), name.c_str());
    if (obs) {
        obs->Set(std::to_string(value));
    }
}

static void NativeGetWidgetByID(RED4ext::IScriptable* aContext,
                                 RED4ext::CStackFrame* aFrame,
                                 RED4ext::WeakHandle<RED4ext::IScriptable>* aOut,
                                 int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::CString widgetId;
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &widgetId);
    aFrame->code++;

    if (aOut) {
        *aOut = Rui::RuiSystem::Get().GetWidgetByID(modName.c_str(), widgetId.c_str());
    }
}

static void NativeGetWidgetIDCount(RED4ext::IScriptable* aContext,
                                    RED4ext::CStackFrame* aFrame,
                                    int32_t* aOut,
                                    int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::GetParameter(aFrame, &modName);
    aFrame->code++;

    if (aOut) {
        *aOut = Rui::RuiSystem::Get().GetWidgetIDCount(modName.c_str());
    }
}

static void NativeGetWidgetIDByIndex(RED4ext::IScriptable* aContext,
                                      RED4ext::CStackFrame* aFrame,
                                      RED4ext::CString* aOut,
                                      int64_t a4)
{
    RED4ext::CString modName;
    int32_t index;
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &index);
    aFrame->code++;

    if (aOut) {
        auto id = Rui::RuiSystem::Get().GetWidgetIDByIndex(modName.c_str(), index);
        *aOut = RED4ext::CString(id.c_str());
    }
}

static void NativeGetString(RED4ext::IScriptable* aContext,
                             RED4ext::CStackFrame* aFrame,
                             RED4ext::CString* aOut,
                             int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::CString name;
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &name);
    aFrame->code++;

    if (aOut) {
        auto* obs = Rui::RuiSystem::Get().GetOrCreateObservable(modName.c_str(), name.c_str());
        if (obs) {
            *aOut = RED4ext::CString(obs->Get().c_str());
        } else {
            *aOut = RED4ext::CString("");
        }
    }
}

static void NativeGetInt(RED4ext::IScriptable* aContext,
                          RED4ext::CStackFrame* aFrame,
                          int32_t* aOut,
                          int64_t a4)
{
    RED4ext::CString modName;
    RED4ext::CString name;
    RED4ext::GetParameter(aFrame, &modName);
    RED4ext::GetParameter(aFrame, &name);
    aFrame->code++;

    if (aOut) {
        auto* obs = Rui::RuiSystem::Get().GetOrCreateObservable(modName.c_str(), name.c_str());
        if (obs && !obs->Get().empty()) {
            try { *aOut = std::stoi(obs->Get()); }
            catch (...) { *aOut = 0; }
        } else {
            *aOut = 0;
        }
    }
}

// Called by RED4ext after all RTTI types are registered — safe to create functions here
static void PostRegisterTypes()
{
    auto* rtti = RED4ext::CRTTISystem::Get();
    RED4ext::CBaseFunction::Flags flags = {.isNative = true, .isStatic = true};

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiRenderPage", "RuiRenderPage", &NativeRenderPage);
        func->flags = flags;
        func->AddParam("whandle:inkWidget", "parentWidget");
        func->AddParam("String", "modName");
        func->AddParam("String", "pageName");
        func->SetReturnType("Bool");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetModEntryPage", "RuiGetModEntryPage", &NativeGetModEntryPage);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetModCount", "RuiGetModCount", &NativeGetModCount);
        func->flags = flags;
        func->SetReturnType("Int32");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetModNameByIndex", "RuiGetModNameByIndex", &NativeGetModNameByIndex);
        func->flags = flags;
        func->AddParam("Int32", "index");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetModLabel", "RuiGetModLabel", &NativeGetModLabel);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetModIcon", "RuiGetModIcon", &NativeGetModIcon);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiSetString", "RuiSetString", &NativeSetString);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->AddParam("String", "name");
        func->AddParam("String", "value");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiSetInt", "RuiSetInt", &NativeSetInt);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->AddParam("String", "name");
        func->AddParam("Int32", "value");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetString", "RuiGetString", &NativeGetString);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->AddParam("String", "name");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetInt", "RuiGetInt", &NativeGetInt);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->AddParam("String", "name");
        func->SetReturnType("Int32");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetWidgetByID", "RuiGetWidgetByID", &NativeGetWidgetByID);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->AddParam("String", "widgetId");
        func->SetReturnType("whandle:inkWidget");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetWidgetIDCount", "RuiGetWidgetIDCount", &NativeGetWidgetIDCount);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->SetReturnType("Int32");
        rtti->RegisterFunction(func);
    }

    {
        auto* func = RED4ext::CGlobalFunction::Create("RuiGetWidgetIDByIndex", "RuiGetWidgetIDByIndex", &NativeGetWidgetIDByIndex);
        func->flags = flags;
        func->AddParam("String", "modName");
        func->AddParam("Int32", "index");
        func->SetReturnType("String");
        rtti->RegisterFunction(func);
    }
}

static void RegisterTypes()
{
    // No custom types to register — Rui only uses global functions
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
        Rui::SetSdkContext(aHandle, aSdk);
        aSdk->logger->Info(aHandle, "Rui v0.1.0 loading...");
        Rui::RuiSystem::Get().Initialize();

        // Register native functions via RTTI callbacks — they fire later when
        // the RTTI system is fully initialized (not during Load).
        auto* rtti = RED4ext::CRTTISystem::Get();
        rtti->AddRegisterCallback(RegisterTypes);
        rtti->AddPostRegisterCallback(PostRegisterTypes);

        aSdk->logger->Info(aHandle, "Rui loaded successfully!");
        break;
    }
    case RED4ext::v1::EMainReason::Unload:
    {
        aSdk->logger->Info(aHandle, "Rui unloading...");
        Rui::RuiSystem::Get().Shutdown();
        break;
    }
    }
    return true;
}

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* aInfo)
{
    aInfo->name = L"Rui";
    aInfo->author = L"Modder";
    aInfo->version = RED4EXT_V1_SEMVER(0, 1, 0);
    aInfo->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    aInfo->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports()
{
    return RED4EXT_API_VERSION_1;
}
