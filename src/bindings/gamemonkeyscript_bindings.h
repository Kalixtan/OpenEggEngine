#pragma once
#include "gmMachine.h"
#include <string>

void RegisterGameMonkeyScriptBindings(gmMachine& a_machine);
enum class GameHook { Update, PreDraw, PostDraw };
void CallRegisteredGameHook(gmMachine& machine, GameHook hook, int argument, bool hasArgument);
bool FlushPendingGamePreDrawError(gmMachine& machine, const std::string& processPath);
void RememberGameMonkeyScriptLoaded(const std::string& path);
void RecordGameMonkeyScriptCompilationError(gmMachine& machine, const std::string& path);
void LogGameMonkeyScriptCompilationError(gmMachine& machine, const std::string& path);
void LogMissingScript(const std::string& path, bool fileMissing = false);
void LogMissingShaderParameter(const std::string& name);
void LogEntityCreationFailure(const std::string& name);
void LogDisabledAudioUnload();
bool LogProcessRuntimeException(gmMachine& machine, const std::string& path, const gmLog::Marker& marker,
                                const std::string& globalFunction = {}, bool globalScope = false,
                                bool includePending = false);
void LogProcessInitWarning(const std::string& path);

// Services one pending GameMonkeyScript.clean() pass at the native frame
// update point. Retail consumes one requested pass per frame.
void ServiceGameMonkeyScriptCleanPass(gmMachine& a_machine);

// Native manager equivalents for GameMonkeyScript.clean/isCollectingGarbage.
void RequestGameMonkeyScriptCleanPasses(int a_passes);
int GetGameMonkeyScriptCleanPassesRemaining();

gmVariable JsonStringToGmVariable(gmMachine& a_machine, const std::string& a_json, const gmVariable* a_extra = nullptr);
std::string GmVariableToJsonString(gmMachine& a_machine, const gmVariable& a_var);
