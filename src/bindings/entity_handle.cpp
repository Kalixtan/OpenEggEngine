#include "entity_handle.h"
#include "gmIncGC.h"
#include "gmStringObject.h"
#include "gmTableObject.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <cstring>
#include <unordered_map>

namespace {
gmType entityType = -1;
gmType entityBaseType = -1;

struct EntityHandle {
    gmTableObject* storage;
    gmTableObject* behavior;
    bool attached;
};

// Borrowed keys and values. The collector owns the user object, which traces both tables.
std::unordered_map<gmTableObject*, gmUserObject*> handles;

EntityHandle* GetHandle(const gmVariable& value) {
    if (value.m_type != entityType && value.m_type != entityBaseType) return nullptr;
    auto* object = value.GetUserObjectSafe();
    return object ? static_cast<EntityHandle*>(object->m_user) : nullptr;
}

int GM_CDECL GetTable(gmThread* thread) {
    const auto* handle = GetHandle(*thread->GetThis());
    if (!handle) return GM_EXCEPTION;
    if (handle->behavior) thread->PushTable(handle->behavior);
    else thread->PushNull();
    return GM_OK;
}

void GM_CDECL ReadIndex(gmThread*, gmVariable* args) {
    auto* handle = GetHandle(args[0]);
    args[0] = handle->behavior ? handle->behavior->Get(args[1]) : gmVariable::s_null;
}

void GM_CDECL ReadMember(gmThread* thread, gmVariable* args) {
    auto* handle = GetHandle(args[0]);
    gmVariable registered = thread->GetMachine()->GetTypeVariable(args[0].m_type, args[1]);
    if (!registered.IsNull()) {
        args[0] = registered;
        return;
    }
    // EntityBase wraps this optional callback through the native handle.
    // Its cached trampoline must win over the raw script-table function.
    const gmStringObject* member = args[1].GetStringObjectSafe();
    if (member && member->GetString() &&
        std::strcmp(member->GetString(), "onMusicTrigger") == 0) {
        gmVariable nativeMethod = handle->storage->Get(args[1]);
        if (!nativeMethod.IsNull()) {
            args[0] = nativeMethod;
            return;
        }
    }
    gmVariable result = handle->behavior ? handle->behavior->Get(args[1]) : gmVariable::s_null;
    args[0] = result.IsNull() ? handle->storage->Get(args[1]) : result;
}

void GM_CDECL WriteMember(gmThread* thread, gmVariable* args) {
    auto* table = GetHandle(args[0])->behavior;
    if (table) table->Set(thread->GetMachine(), args[2], args[1]);
}

void GM_CDECL WriteIndex(gmThread* thread, gmVariable* args) {
    auto* table = GetHandle(args[0])->behavior;
    if (table) table->Set(thread->GetMachine(), args[1], args[2]);
}

bool GM_CDECL Trace(gmMachine*, gmUserObject* object, gmGarbageCollector* gc, int, int& work) {
    auto* handle = static_cast<EntityHandle*>(object->m_user);
    gc->GetNextObject(handle->storage);
    if (handle->behavior && handle->behavior != handle->storage) {
        gc->GetNextObject(handle->behavior);
        ++work;
    }
    work += 2;
    return true;
}

void GM_CDECL Destroy(gmMachine*, gmUserObject* object) {
    auto* handle = static_cast<EntityHandle*>(object->m_user);
    for (auto* table : {handle->storage, handle->behavior}) {
        auto found = handles.find(table);
        if (found != handles.end() && found->second == object) handles.erase(found);
    }
    delete handle;
}
}

void RegisterEntityHandleTypes(gmMachine& machine, gmCFunction objectID,
                               gmCFunction physicsData, gmCFunction setUID) {
    entityType = machine.CreateUserType("ENTITY");
    entityBaseType = machine.CreateUserType("ENTITYBASE");
    machine.RegisterTypeLibraryFunction(entityBaseType, "setUIDData", setUID);
    for (auto type : {entityType, entityBaseType}) {
        machine.RegisterTypeLibraryFunction(type, "getTable", GetTable);
        machine.RegisterTypeLibraryFunction(type, "getPhysicsData", physicsData);
        machine.RegisterTypeLibraryFunction(type, "getObjectID", objectID);
        machine.RegisterUserCallbacks(type, Trace, Destroy);
        machine.RegisterTypeOperator(type, O_GETDOT, nullptr, ReadMember);
        machine.RegisterTypeOperator(type, O_SETDOT, nullptr, WriteMember);
        machine.RegisterTypeOperator(type, O_GETIND, nullptr, ReadIndex);
        machine.RegisterTypeOperator(type, O_SETIND, nullptr, WriteIndex);
    }
}

gmVariable MakeEntityHandle(gmMachine& machine, gmTableObject* storage, EntityKind kind) {
    auto* behavior = kind == EntityKind::Raw ? nullptr : machine.AllocTableObject();
    auto* object = machine.AllocUserObject(new EntityHandle{storage, behavior, false},
                                            kind == EntityKind::Authored ? entityBaseType : entityType);
    handles[storage] = object;
    return gmVariable(object);
}

gmTableObject* EntityBehaviorTable(const gmVariable& value) {
    auto* handle = GetHandle(value);
    return handle ? handle->behavior : nullptr;
}

void AttachEntityBehavior(gmMachine& machine, const gmVariable& value, gmTableObject* behavior) {
    auto* handle = GetHandle(value);
    handle->behavior = behavior;
    handle->attached = true;
    if (machine.IsGCRunning()) machine.GetGC()->GetNextObject(behavior);
    handles[behavior] = value.GetUserObjectSafe();
}

bool IsEntityHandle(const gmVariable& value) {
    return GetHandle(value) != nullptr;
}

gmTableObject* EntityStorage(const gmVariable& value) {
    if (auto* handle = GetHandle(value)) return handle->attached ? handle->behavior : handle->storage;
    return value.GetTableObjectSafe();
}

gmTableObject* EntityHandleStorage(const gmVariable& value) {
    if (auto* handle = GetHandle(value)) return handle->storage;
    return value.GetTableObjectSafe();
}

gmVariable EntityScriptValue(const gmVariable& value) {
    if (auto* table = value.GetTableObjectSafe()) {
        auto found = handles.find(table);
        if (found != handles.end()) return gmVariable(found->second);
    }
    return value;
}
