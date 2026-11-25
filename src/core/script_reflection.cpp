#include "script_reflection.h"
#include "gmThread.h"
#include "gmTableObject.h"
#include <cstring>

namespace {

struct ScriptType {
    const char* name;
    int id;
};

// Native names used by the desktop VM. PS3 assigns compact and ordinary
// GameEngine3 types from two separate counters, independently of host layout.
constexpr ScriptType kScriptTypes[] = {
    {"null", 0}, {"int", 1}, {"float", 2}, {"vector2D", 3}, {"rRealPoint", 4},
    {"GAMESYSTEM", 6}, {"LOGGER", 7}, {"INPUT", 8}, {"PhysicsBody", 9},
    {"CollisionInfo", 10}, {"ShapeCollisionInfo", 11}, {"SOUNDEFFECTCHAIN", 12},
    {"SOUNDEFFECT", 13}, {"string", 37}, {"table", 38}, {"function", 39},
    {"RANDOM", 40}, {"REALPOINT", 41}, {"ALARM", 42}, {"LFO", 43},
    {"SEQUENCER", 44}, {"SEQUENCERACTION", 45}, {"SEQUENCERTRIGGER", 46},
    {"ENTITYLISTREFCONTAINER", 47}, {"PROCESSLISTREFCONTAINER", 48},
    {"SEQUENCERLISTREFCONTAINER", 49}, {"SEQUENCERTRIGGERLISTREFCONTAINER", 50},
    {"INTLISTREFCONTAINER", 51}, {"REALLISTREFCONTAINER", 52},
    {"PHYSICSJOINTLISTREFCONTAINER", 53}, {"PRINTINFO", 54}, {"COLOUR", 55},
    {"Envelope", 56}, {"File", 57}, {"GAMEMONKEYSCRIPTMODULE", 58},
    {"VIDEO", 59}, {"VIDEODRAWBUFFER", 60}, {"AUDIO", 61}, {"ENTITYMANAGER", 62},
    {"ENTITY", 63}, {"PARTICLEMANAGER", 64}, {"PARTICLE", 65}, {"PHYSICS", 66},
    {"PHYSICSSHAPECOLLECTIONDEF", 67}, {"PhysicsShape", 68}, {"MULTIBODYPHYSICSDATA", 69},
    {"PHYSICSJOINT", 70}, {"PROCESS", 71}, {"AIHELPER", 72}, {"COLOURMANAGER", 73},
    {"RENDERBUFFERTEXTURE", 74}, {"SHADER", 75}, {"PULSEPERC", 76}, {"VMSHAPE", 77},
    {"VMDRAWLIST", 78}, {"MATRIX4", 79}, {"Animation", 80}, {"ANIMATIONMODULE", 81},
    {"TEXTURE", 82}, {"SAVEREQUEST", 83}, {"ENTITYBASE", 86},
};

int ScriptId(gmMachine& machine, gmType host) {
    const char* name = machine.GetTypeName(host);
    const int id = RetailScriptTypeId(name);
    if (id >= 0) return id;
    // Desktop-only objects remain reflectable without taking a PS3 ID.
    return -1 - host;
}

gmType HostType(gmMachine& machine, int id) {
    if (id < 0) {
        const gmType host = -(id + 1);
        if (host < machine.GetTypeCount() && ScriptId(machine, host) == id) return host;
        return GM_INVALID_TYPE;
    }
    for (const auto& type : kScriptTypes) {
        if (type.id == id) return machine.GetTypeId(type.name);
    }
    return GM_INVALID_TYPE;
}

int GM_CDECL TypeId(gmThread* thread) {
    if (thread->GetNumParams()) {
        const gmVariable& value = thread->Param(0);
        gmTableObject* table = value.GetTableObjectSafe();
        const int nativeId = table ? RetailScriptTypeId(table->GetNativeTypeName()) : -1;
        thread->PushInt(nativeId == 12 || nativeId == 13 || nativeId == 71
                            ? nativeId : ScriptId(*thread->GetMachine(), value.m_type));
    }
    return GM_OK;
}

int GM_CDECL RegisterVariable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(id, 0);
    GM_CHECK_STRING_PARAM(name, 1);
    auto& machine = *a_thread->GetMachine();
    const gmType host = HostType(machine, id);
    if (host == GM_INVALID_TYPE) return GM_EXCEPTION;
    machine.RegisterTypeVariable(host, name, a_thread->Param(2));
    return GM_OK;
}

int GM_CDECL RegisterOperator(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(id, 0);
    GM_CHECK_STRING_PARAM(name, 1);
    if (a_thread->Param(2).m_type != GM_FUNCTION) return GM_EXCEPTION;
    if (HostType(*a_thread->GetMachine(), id) == GM_INVALID_TYPE) return GM_EXCEPTION;
    // The PS3 wrapper recognizes the name but installs only native handlers.
    const gmOperator op = gmGetOperator(name);
    a_thread->PushInt(op != O_MAXOPERATORS && op != O_INC && op != O_DEC);
    return GM_OK;
}

void GM_CDECL ReadTableMember(gmThread* thread, gmVariable* operands) {
    const gmVariable registered = thread->GetMachine()->GetTypeVariable(GM_TABLE, operands[1]);
    if (!registered.IsNull()) {
        operands[0] = registered;
        return;
    }
    operands[0] = operands[0].GetTableObjectSafe()->Get(operands[1]);
}

} // namespace

int RetailScriptTypeId(const char* name) {
    if (!name) return -1;
    for (const auto& type : kScriptTypes) {
        if (std::strcmp(name, type.name) == 0) return type.id;
    }
    return -1;
}

void RegisterScriptReflection(gmMachine& machine) {
    machine.RegisterLibraryFunction("typeId", TypeId);
    machine.RegisterLibraryFunction("typeRegisterVariable", RegisterVariable);
    machine.RegisterLibraryFunction("typeRegisterOperator", RegisterOperator);
    machine.RegisterTypeOperator(GM_TABLE, O_GETDOT, nullptr, ReadTableMember);
}
