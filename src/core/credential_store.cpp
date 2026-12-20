#include "credential_store.h"
#ifdef OPENEGG_HAS_LIBSECRET
#include <libsecret/secret.h>

namespace {
const SecretSchema kSchema = {
    "org.openegg.credentials", SECRET_SCHEMA_NONE,
    {{"profile", SECRET_SCHEMA_ATTRIBUTE_STRING}, {"server", SECRET_SCHEMA_ATTRIBUTE_STRING},
     {"kind", SECRET_SCHEMA_ATTRIBUTE_STRING}, {nullptr, SECRET_SCHEMA_ATTRIBUTE_STRING}}
};
}

bool StoreCredential(const std::string& profile, const std::string& server,
                     const char* kind, const std::string& value) {
    GError* error = nullptr;
    gboolean ok = secret_password_store_sync(&kSchema, SECRET_COLLECTION_DEFAULT,
        "OpenEgg login", value.c_str(), nullptr, &error,
        "profile", profile.c_str(), "server", server.c_str(), "kind", kind, nullptr);
    if (error) g_error_free(error);
    return ok != FALSE;
}
bool LoadCredential(const std::string& profile, const std::string& server,
                    const char* kind, std::string& value) {
    GError* error = nullptr;
    gchar* secret = secret_password_lookup_sync(&kSchema, nullptr, &error,
        "profile", profile.c_str(), "server", server.c_str(), "kind", kind, nullptr);
    if (error) g_error_free(error);
    if (!secret) return false;
    value = secret;
    secret_password_free(secret);
    return true;
}
bool ClearCredential(const std::string& profile, const std::string& server, const char* kind) {
    GError* error = nullptr;
    gboolean ok = secret_password_clear_sync(&kSchema, nullptr, &error,
        "profile", profile.c_str(), "server", server.c_str(), "kind", kind, nullptr);
    if (error) g_error_free(error);
    return ok != FALSE;
}
#elif defined(_WIN32)
#include <windows.h>
#include <wincred.h>

namespace {
std::wstring CredentialTarget(const std::string& profile, const std::string& server, const char* kind) {
    const std::string name = "OpenEgg|" + profile + "|" + server + "|" + kind;
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(),
                                           static_cast<int>(name.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring target(static_cast<size_t>(count), L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.data(),
                             static_cast<int>(name.size()), target.data(), count)) return {};
    return target;
}
}

bool StoreCredential(const std::string& profile, const std::string& server,
                     const char* kind, const std::string& value) {
    std::wstring target = CredentialTarget(profile, server, kind);
    if (target.empty() || value.size() > CRED_MAX_CREDENTIAL_BLOB_SIZE) return false;
    CREDENTIALW credential = {};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = target.data();
    credential.CredentialBlobSize = static_cast<DWORD>(value.size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char*>(value.data()));
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&credential, 0) != FALSE;
}
bool LoadCredential(const std::string& profile, const std::string& server,
                    const char* kind, std::string& value) {
    const std::wstring target = CredentialTarget(profile, server, kind);
    PCREDENTIALW credential = nullptr;
    if (target.empty() || !CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) return false;
    value.assign(reinterpret_cast<const char*>(credential->CredentialBlob), credential->CredentialBlobSize);
    CredFree(credential);
    return true;
}
bool ClearCredential(const std::string& profile, const std::string& server, const char* kind) {
    const std::wstring target = CredentialTarget(profile, server, kind);
    if (target.empty()) return false;
    return CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) != FALSE || GetLastError() == ERROR_NOT_FOUND;
}
#else
bool StoreCredential(const std::string&, const std::string&, const char*, const std::string&) { return false; }
bool LoadCredential(const std::string&, const std::string&, const char*, std::string&) { return false; }
bool ClearCredential(const std::string&, const std::string&, const char*) { return false; }
#endif
