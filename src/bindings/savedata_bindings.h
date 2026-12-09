#pragma once
#include "gmMachine.h"
#include <string>

bool IsSaveDataSafeToExit();
void ServiceSaveDataRequests();
void ShutdownSaveDataRequests();
void RegisterSaveDataBindings(gmMachine& a_machine);
bool GetSaveTicketInfo(const gmVariable& ticket, std::string& path, bool& error);
bool ReadSaveTicketBytes(const gmVariable& ticket, std::string& bytes);
gmVariable SaveRequestBytes(gmMachine& machine, const std::string& filename,
                            const std::string& bytes, bool compressed = false);
