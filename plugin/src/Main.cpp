#include <RED4ext/RED4ext.hpp>
#include "NightUI.hpp"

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
