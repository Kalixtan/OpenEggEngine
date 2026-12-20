#pragma once
#include <string>

bool StoreCredential(const std::string& profile, const std::string& server,
                     const char* kind, const std::string& value);
bool LoadCredential(const std::string& profile, const std::string& server,
                    const char* kind, std::string& value);
bool ClearCredential(const std::string& profile, const std::string& server, const char* kind);
