#include "gmThread.h"
#include "online_coordinator_bindings.h"
#include "gmTableObject.h"
#include "gmStringObject.h"
#include "../core/engine_context.h"
#include "../core/file_helper.h"
#include "../core/network_client.h"
#include "../core/system_config.h"
#include <cstdio>
#include <cstdlib>

namespace {

NetworkClient* g_networkClient = nullptr;
// Desktop has no Commerce backend; retain the retail-visible failure state.
int g_storeState = 0;
int g_storeLastError = 0;
int g_storeOperationState = 0;
int g_storeOperationResult = 0;
int CoordinatorState() { return g_networkClient ? g_networkClient->CoordinatorState() : 1; }
int GM_CDECL gmf_IsOnline(gmThread* a_thread) { a_thread->PushInt(CoordinatorState() == 30); return GM_OK; }
int GM_CDECL gmf_IsOffline(gmThread* a_thread) { int state = CoordinatorState(); a_thread->PushInt(state == 2 || state == 4); return GM_OK; }
int GM_CDECL gmf_IsDisabled(gmThread* a_thread) { a_thread->PushInt(CoordinatorState() == 1); return GM_OK; }
int GM_CDECL gmf_IsConnecting(gmThread* a_thread) { int state = CoordinatorState(); a_thread->PushInt(state != 1 && state != 2 && state != 4 && state != 30); return GM_OK; }
// Retail reads a platform byte in zero-filled BSS; this PS3 image never writes it.
int GM_CDECL gmf_IsReadyGoOffline(gmThread* a_thread) { a_thread->PushInt(1); return GM_OK; }
int GM_CDECL gmf_IsLoggedIntoPlatform(gmThread* a_thread) {
    // A replacement-server session does not sign the desktop into PSN.
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_HasChatPermissions(gmThread* a_thread) { a_thread->PushInt(g_networkClient && g_networkClient->HasChatPermissions()); return GM_OK; }
int GM_CDECL gmf_IsSendQueueFull(gmThread* a_thread) { a_thread->PushInt(!g_networkClient || g_networkClient->IsSendQueueFull()); return GM_OK; }
int GM_CDECL gmf_IsWaitingForEulaAcceptance(gmThread* a_thread) {
    a_thread->PushInt(CoordinatorState() == 23);
    return GM_OK;
}
int GM_CDECL gmf_GetLastError(gmThread* a_thread) { a_thread->PushInt(g_networkClient ? g_networkClient->CoordinatorError() : 0); return GM_OK; }
int GM_CDECL gmf_GetOnlineID(gmThread* a_thread) { a_thread->PushNewString(g_networkClient ? g_networkClient->PlatformOnlineId().c_str() : ""); return GM_OK; }
int GM_CDECL gmf_NetworkPlatformOnline(gmThread* a_thread) { a_thread->PushInt(0); return GM_OK; }
int GM_CDECL gmf_NetworkIsSignedIn(gmThread* a_thread) {
    const int state = g_networkClient ? g_networkClient->ReplacementNetworkState() : 0;
    a_thread->PushInt(state > 2);
    return GM_OK;
}
// Replacement-server identity is separate from a PSN connection.
int GM_CDECL gmf_OpenEggReplacementServerAuthenticated(gmThread* a_thread) {
    a_thread->PushInt(g_networkClient && g_networkClient->IdentityReady());
    return GM_OK;
}
int GM_CDECL gmf_OpenEggPsnSignedIn(gmThread* a_thread) {
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_NetworkIsOnline(gmThread* a_thread) {
    const int state = g_networkClient ? g_networkClient->ReplacementNetworkState() : 0;
    a_thread->PushInt(state > 3);
    return GM_OK;
}
int GM_CDECL gmf_NetworkAccountRestricted(gmThread* a_thread) {
    a_thread->PushInt(SystemConfig::Get().networkAccountRestricted);
    return GM_OK;
}
int GM_CDECL gmf_NetworkChatRestricted(gmThread* a_thread) { a_thread->PushInt(!SystemConfig::Get().networkCommunityAllowed); return GM_OK; }
int GM_CDECL gmf_GoOnline(gmThread*) { if (g_networkClient) g_networkClient->GoOnline(); return GM_OK; }
int GM_CDECL gmf_GoOffline(gmThread*) { if (g_networkClient) g_networkClient->GoOffline(); return GM_OK; }


int GM_CDECL gmf_NetworkStoreUnavailable(gmThread* a_thread) {
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreIsAvailable(gmThread* a_thread) {
    a_thread->PushInt(1);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreDownloadFinished(gmThread* a_thread) {
    a_thread->PushInt(1);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreNoOp(gmThread*) { return GM_OK; }
int GM_CDECL gmf_NetworkStoreLaunch(gmThread* a_thread) {
    g_storeState = 1;
    g_storeLastError = 1;
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreFinish(gmThread*) {
    g_storeState = 0;
    g_storeLastError = 0;
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreIsRunning(gmThread* a_thread) {
    a_thread->PushInt(g_storeState != 0);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreIsInitialized(gmThread* a_thread) {
    a_thread->PushInt(g_storeState == 2);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreIsCheckoutRunning(gmThread* a_thread) {
    a_thread->PushInt(g_storeOperationState == 1);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreBeginCheckout(gmThread*) {
    g_storeOperationResult = 2;
    g_storeOperationState = 0;
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreEndCheckout(gmThread*) {
    g_storeOperationState = 0;
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreBeginDownload(gmThread*) {
    g_storeOperationResult = 2;
    g_storeOperationState = 0;
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreEndDownload(gmThread*) {
    g_storeOperationState = 0;
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreSetIconPosition(gmThread*) { return GM_OK; }
int GM_CDECL gmf_NetworkStoreGetLastError(gmThread* a_thread) {
    a_thread->PushInt(g_storeLastError);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreGetNumProducts(gmThread* a_thread) {
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreGetCheckoutResult(gmThread* a_thread) {
    a_thread->PushInt(g_storeOperationResult);
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreGetLongDescription(gmThread* a_thread) {
    a_thread->PushString(a_thread->GetMachine()->AllocStringObject(""));
    return GM_OK;
}
int GM_CDECL gmf_NetworkStoreGetProductTable(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmTableObject* product = machine.AllocTableObject();
    product->Set(&machine, "productId", gmVariable(machine.AllocStringObject("")));
    product->Set(&machine, "skuId", gmVariable(machine.AllocStringObject("")));
    product->Set(&machine, "name", gmVariable(machine.AllocStringObject("")));
    product->Set(&machine, "price", gmVariable(machine.AllocStringObject("")));
    product->Set(&machine, "shortDesc", gmVariable(machine.AllocStringObject("")));
    product->Set(&machine, "purchased", gmVariable((gmint)0));
    a_thread->PushTable(product);
    return GM_OK;
}

// Complete the retail Network wrapper table even when the current archive
// does not call a platform-specific method. These APIs depend on PSN, the
// PS3 browser, Vita Near, Facebook, or platform SNS. No desktop backend is
// available, so getters/request actions report unavailable and fire-and-
// forget actions are inert. Keeping the symbols registered lets archived
// platform branches fail closed rather than raising an unknown-native error.
int GM_CDECL gmf_NetworkUnavailable(gmThread* a_thread) {
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_NetworkNoOp(gmThread*) { return GM_OK; }

int GM_CDECL gmf_Network_TrophyUnlock(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(trophyId, 0, 0);
    std::fprintf(stderr, "[Network_TrophyUnlock] trophy %d rejected (no trophy backend)\n", trophyId);
    a_thread->PushInt(-1);
    return GM_OK;
}
int GM_CDECL gmf_Network_TrophySetup(gmThread* a_thread) { (void)a_thread; return GM_OK; }
int GM_CDECL gmf_Network_GetIsTrophyQueueFull(gmThread* a_thread) { a_thread->PushInt(0); return GM_OK; }

int GM_CDECL gmf_Network_ActivityStreamPost(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    // Retail reads three required slots before its optional-argument checks.
    // Reject missing slots safely; its wrapper returns -1 for null required values.
    if (count < 3) return GM_EXCEPTION;
    for (int i = 0; i < 3; ++i) {
        if (a_thread->Param(i).m_type == GM_NULL) return GM_EXCEPTION;
    }
    for (int i = 3; i < count && i < 6; ++i) {
        if (a_thread->Param(i).m_type != GM_STRING) return GM_EXCEPTION;
    }
    // The retail PS3 helper returns unsupported; the wrapper ignores it.
    return GM_OK;
}

int GM_CDECL gmf_Network_WebBrowserLaunch(gmThread* a_thread) {
    (void)a_thread->Param(0, gmVariable::s_null);
    a_thread->PushInt(-4);
    return GM_OK;
}

int GM_CDECL gmf_Network_WebBrowserFinish(gmThread* a_thread) {
    a_thread->PushInt(-4);
    return GM_OK;
}

int GM_CDECL gmf_Network_NearDeleteGift(gmThread* a_thread) { (void)a_thread; return GM_OK; }
int GM_CDECL gmf_Network_NearSendGift(gmThread* a_thread) {
    // The PS3 wrapper reads four strings, opens argument 2 from file area 1,
    // reads into a temporary buffer, then returns integer 0 on both paths.
    // There is no Near service call in the traced function.
    if (a_thread->GetNumParams() >= 4 && a_thread->Param(2).m_type == GM_STRING) {
        gmMachine& machine = *a_thread->GetMachine();
        auto* pathObject = static_cast<gmStringObject*>(machine.GetObject(a_thread->Param(2).m_value.m_ref));
        FileHelper* files = GetEngineContext().fileHelper;
        if (pathObject && files) {
            std::string discarded;
            files->ReadTextFile(pathObject->GetString(), discarded);
        }
    }
    a_thread->PushInt(0);
    return GM_OK;
}
int GM_CDECL gmf_Network_NearGetExternalGiftDetails(gmThread* a_thread) {
    if (a_thread->GetNumParams() < 2) return GM_EXCEPTION;
    GM_TABLE_PARAM(out, 1);
    gmMachine& m = *a_thread->GetMachine();
    // The PS3 helper leaves its output buffers unwritten; their contents are unknown.
    out->Set(&m, "name", gmVariable(m.AllocStringObject("")));
    out->Set(&m, "description", gmVariable(m.AllocStringObject("")));
    out->Set(&m, "data", gmVariable(m.AllocStringObject("")));
    a_thread->PushTable(out);
    return GM_OK;
}

int GM_CDECL gmf_Network_LiveAreaReplaceFrame(gmThread* a_thread) {
    (void)a_thread;
    a_thread->PushInt(1);
    return GM_OK;
}

int GM_CDECL gmf_Network_GetNetworkLanguageCode(gmThread* a_thread) {
    a_thread->PushNewString(SystemConfig::Get().NetworkLanguage());
    return GM_OK;
}
int GM_CDECL gmf_Network_SetNetworkLanguageFont(gmThread* a_thread) {
    EngineContext& context = GetEngineContext();
    if (context.networkLanguageFontConfigured) return GM_OK;

    std::string language;
    if (a_thread->GetNumParams() == 0) {
        language = SystemConfig::Get().NetworkLanguage();
    } else if (a_thread->Param(0).m_type == GM_STRING) {
        char buffer[128] = {};
        if (const char* value = a_thread->Param(0).AsString(
                a_thread->GetMachine(), buffer, sizeof(buffer)))
            language = value;
    }

    // Retail's locale selector defaults unknown strings to locale index 0.
    // Its Japanese title also forces that locale regardless of the argument.
    if (SystemConfig::Get().networkProductRegion == "SCEJ") language = "ja";
    static const char* const locales[] = {
        "ja", "en", "fr", "es", "de", "it", "nl", "pt", "ru", "ko",
        "zh_hant", "zh", "fi", "sv", "da", "no", "pl", "pt_br", "en_gb", "es_mx"
    };
    bool known = false;
    for (const char* locale : locales) {
        if (language == locale) {
            known = true;
            break;
        }
    }
    if (!known) language = "ja";

    if (language == "ja") context.networkLanguageFont = context.japaneseFont;
    else if (language == "ru") context.networkLanguageFont = context.russianFont;
    else if (language == "ko") context.networkLanguageFont = context.koreanFont;
    else if (language == "zh_hant") context.networkLanguageFont = context.traditionalChineseFont;
    BitmapFont* fallback = context.networkLanguageFont ? context.networkLanguageFont : context.systemLanguageFont;
    if (context.normalFont) context.normalFont->SetFallbackFont(fallback);
    if (context.heavyFont) context.heavyFont->SetFallbackFont(fallback);
    context.networkLanguageFontConfigured = true;
    return GM_OK;
}
int GM_CDECL gmf_Network_ClearNetworkLanguageFont(gmThread* a_thread) {
    (void)a_thread;
    EngineContext& context = GetEngineContext();
    if (context.currentFont == context.networkLanguageFont)
        context.currentFont = context.normalFont;
    context.networkLanguageFont = nullptr;
    if (context.normalFont) context.normalFont->SetFallbackFont(context.systemLanguageFont);
    if (context.heavyFont) context.heavyFont->SetFallbackFont(context.systemLanguageFont);
    context.networkLanguageFontConfigured = false;
    return GM_OK;
}

// The retail DLC helper uses these during normal boot and in entity-menu
// construction. Retail checks PSN EDAT entitlements; this desktop build has
// no PSN DRM backend. A local INI debug switch can report the known pack IDs
// as available for development, but does not mount or supply DLC assets.
int GM_CDECL gmf_Network_RunDLCCheck(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    return GM_OK;
}
int GM_CDECL gmf_Network_IsDLCCheckComplete(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    a_thread->PushInt(1);
    return GM_OK;
}
int GM_CDECL gmf_Network_IsDLCAvailable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(dlcPack, 0, "");
    bool available = false;
    if (dlcPack[0] != '\0') {
        // Retail's local DLC ID parser uses base 0 and ignores trailing text.
        const long pack = std::strtol(dlcPack, nullptr, 0);
        available = pack >= 1 && pack <= 15 &&
            (SystemConfig::Get().debugAllDlcAvailable ||
             SystemConfig::Get().availableDlcPacks.count(static_cast<int>(pack)) != 0);
    }
    a_thread->PushInt(available ? 1 : 0);
    return GM_OK;
}

} // namespace

void RegisterOnlineCoordinatorBindings(gmMachine& a_machine, NetworkClient& a_networkClient) {
    g_networkClient = &a_networkClient;
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsOnline", gmf_IsOnline);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsOffline", gmf_IsOffline);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsDisabled", gmf_IsDisabled);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsConnecting", gmf_IsConnecting);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsWaitingForEulaAcceptance",
                                      gmf_IsWaitingForEulaAcceptance);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsReadyGoOffline", gmf_IsReadyGoOffline);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsLoggedIntoPlatform", gmf_IsLoggedIntoPlatform);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_HasChatPermissions", gmf_HasChatPermissions);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_IsSendQueueFull", gmf_IsSendQueueFull);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_GetLastError", gmf_GetLastError);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_GetOnlineID", gmf_GetOnlineID);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_GoOnline", gmf_GoOnline);
    a_machine.RegisterLibraryFunction("OnlineCoordinator_GoOffline", gmf_GoOffline);

    a_machine.RegisterLibraryFunction("Network_TrophyUnlock", gmf_Network_TrophyUnlock);
    a_machine.RegisterLibraryFunction("Network_TrophySetup", gmf_Network_TrophySetup);
    a_machine.RegisterLibraryFunction("Network_GetIsTrophyQueueFull", gmf_Network_GetIsTrophyQueueFull);
    a_machine.RegisterLibraryFunction("Network_IsSignedIn", gmf_NetworkIsSignedIn);
    a_machine.RegisterLibraryFunction("Network_IsOnline", gmf_NetworkIsOnline);
    a_machine.RegisterLibraryFunction("OpenEgg_Network_IsReplacementServerAuthenticated",
                                      gmf_OpenEggReplacementServerAuthenticated);
    a_machine.RegisterLibraryFunction("OpenEgg_Network_IsPSNSignedIn", gmf_OpenEggPsnSignedIn);
    a_machine.RegisterLibraryFunction("Network_IsAccountRestricted", gmf_NetworkAccountRestricted);
    a_machine.RegisterLibraryFunction("Network_IsChatRestricted", gmf_NetworkChatRestricted);
    a_machine.RegisterLibraryFunction("Network_ActivityStreamPost", gmf_Network_ActivityStreamPost);
    a_machine.RegisterLibraryFunction("Network_WebBrowserLaunch", gmf_Network_WebBrowserLaunch);
    a_machine.RegisterLibraryFunction("Network_WebBrowserIsAvailable", gmf_NetworkUnavailable);
    a_machine.RegisterLibraryFunction("Network_WebBrowserIsRunning", gmf_NetworkUnavailable);
    a_machine.RegisterLibraryFunction("Network_WebBrowserFinish", gmf_Network_WebBrowserFinish);
    a_machine.RegisterLibraryFunction("Network_NearLaunchApp", gmf_NetworkNoOp);
    a_machine.RegisterLibraryFunction("Network_NearSendGift", gmf_Network_NearSendGift);
    a_machine.RegisterLibraryFunction("Network_NearDeleteGift", gmf_Network_NearDeleteGift);
    a_machine.RegisterLibraryFunction("Network_NearGetExternalGiftDetails", gmf_Network_NearGetExternalGiftDetails);
    a_machine.RegisterLibraryFunction("Network_LiveAreaReplaceFrame", gmf_Network_LiveAreaReplaceFrame);
    a_machine.RegisterLibraryFunction("Network_GetNetworkLanguageCode", gmf_Network_GetNetworkLanguageCode);
    a_machine.RegisterLibraryFunction("Network_SetNetworkLanguageFont", gmf_Network_SetNetworkLanguageFont);
    a_machine.RegisterLibraryFunction("Network_ClearNetworkLanguageFont", gmf_Network_ClearNetworkLanguageFont);
    a_machine.RegisterLibraryFunction("Network_PostLevelPublishedToFb", gmf_NetworkNoOp);
    a_machine.RegisterLibraryFunction("Network_GetServiceSnsState", gmf_NetworkUnavailable);
    a_machine.RegisterLibraryFunction("Network_RunDLCCheck", gmf_Network_RunDLCCheck);
    a_machine.RegisterLibraryFunction("Network_IsDLCCheckComplete", gmf_Network_IsDLCCheckComplete);
    a_machine.RegisterLibraryFunction("Network_IsDLCAvailable", gmf_Network_IsDLCAvailable);

    a_machine.RegisterLibraryFunction("Network_StoreIsAvailable", gmf_NetworkStoreIsAvailable);
    a_machine.RegisterLibraryFunction("Network_StoreIsRunning", gmf_NetworkStoreIsRunning);
    a_machine.RegisterLibraryFunction("Network_StoreLaunch", gmf_NetworkStoreLaunch);
    a_machine.RegisterLibraryFunction("Network_StoreFinish", gmf_NetworkStoreFinish);
    a_machine.RegisterLibraryFunction("Network_StoreIsInitialized", gmf_NetworkStoreIsInitialized);
    a_machine.RegisterLibraryFunction("Network_StoreGetNumProducts", gmf_NetworkStoreGetNumProducts);
    a_machine.RegisterLibraryFunction("Network_StoreGetLastError", gmf_NetworkStoreGetLastError);
    a_machine.RegisterLibraryFunction("Network_StoreGetLongDescription", gmf_NetworkStoreGetLongDescription);
    a_machine.RegisterLibraryFunction("Network_StoreBeginCheckout", gmf_NetworkStoreBeginCheckout);
    a_machine.RegisterLibraryFunction("Network_StoreIsCheckoutRunning", gmf_NetworkStoreIsCheckoutRunning);
    a_machine.RegisterLibraryFunction("Network_StoreGetCheckoutResult", gmf_NetworkStoreGetCheckoutResult);
    a_machine.RegisterLibraryFunction("Network_StoreEndCheckout", gmf_NetworkStoreEndCheckout);
    a_machine.RegisterLibraryFunction("Network_StoreBeginDownload", gmf_NetworkStoreBeginDownload);
    a_machine.RegisterLibraryFunction("Network_StoreEndDownload", gmf_NetworkStoreEndDownload);
    a_machine.RegisterLibraryFunction("Network_StoreGetProductTable", gmf_NetworkStoreGetProductTable);
    a_machine.RegisterLibraryFunction("Network_StoreSetIconPosition", gmf_NetworkStoreSetIconPosition);
    a_machine.RegisterLibraryFunction("Network_StoreGetIsDownloadFinished", gmf_NetworkStoreDownloadFinished);
    a_machine.RegisterLibraryFunction("Network_StoreGetHasContentToInstall", gmf_NetworkStoreUnavailable);
    a_machine.RegisterLibraryFunction("Network_StoreBeginInstallContent", gmf_NetworkStoreNoOp);
    a_machine.RegisterLibraryFunction("Network_StoreEndInstallContent", gmf_NetworkStoreNoOp);
    // One patched script contains this misspelling; keep it harmless too.
    a_machine.RegisterLibraryFunction("NetNetwork_StoreIsCheckoutRunning", gmf_NetworkStoreUnavailable);
}
