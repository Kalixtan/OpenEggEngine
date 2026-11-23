#pragma once

#include "gmMachine.h"

enum class EntityKind { Raw, Authored, Dummy };

// The native handle owns storage; authored entities also pair it with a
// script behavior table. EntityStorage returns behavior after attachment,
// while EntityHandleStorage always returns the native storage table.
void RegisterEntityHandleTypes(gmMachine& machine, gmCFunction objectID,
                               gmCFunction physicsData, gmCFunction setUID);
gmVariable MakeEntityHandle(gmMachine& machine, gmTableObject* storage, EntityKind kind);
gmTableObject* EntityBehaviorTable(const gmVariable& value);
void AttachEntityBehavior(gmMachine& machine, const gmVariable& handle, gmTableObject* behavior);
bool IsEntityHandle(const gmVariable& value);
gmTableObject* EntityStorage(const gmVariable& value);
gmTableObject* EntityHandleStorage(const gmVariable& value);
gmVariable EntityScriptValue(const gmVariable& value);
