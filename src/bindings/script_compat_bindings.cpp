#include "entity_handle.h"
#include "gmThread.h"
#include "script_compat_bindings.h"
#include "gmTableObject.h"
#include "gmCall.h"
#include "../core/engine_context.h"
#include "../core/strict_calls.h"
#include "vector2d_bindings.h"
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>
#include <random>
#include <cstdint>


namespace {
struct RandomState {
    explicit RandomState(std::uint32_t value) : seed(value), generator(value) {}
    std::uint32_t seed;
    std::mt19937 generator;
    bool hasGaussian = false;
    float gaussian = 0.0f;
};
gmType g_randomType = -1;
RandomState g_globalRandom{1};

float RandomUnit(RandomState& state) {
    return static_cast<float>(state.generator()) * 0x1p-32f;
}

float RandomRange(RandomState& state, float lo, float hi) {
    return std::fma(RandomUnit(state), hi - lo, lo);
}

int RandomInteger(RandomState& state, int lo, int hi) {
    const std::uint32_t span = static_cast<std::uint32_t>(hi) - static_cast<std::uint32_t>(lo) + 1u;
    const float offset = RandomUnit(state) * static_cast<float>(static_cast<std::int32_t>(span));
    if (!std::isfinite(offset) || offset >= 2147483648.0f || offset < -2147483648.0f)
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(lo) + 0x80000000u);
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(lo) + static_cast<std::uint32_t>(static_cast<std::int32_t>(offset)));
}

RandomState* ThisRandom(gmThread* thread) {
    return static_cast<RandomState*>(thread->ThisUserCheckType(g_randomType));
}

int GM_CDECL gmf_randomConstructor(gmThread* thread) {
    if (thread->GetNumParams() > 1) return GM_EXCEPTION;
    const std::uint32_t seed = thread->GetNumParams()
        ? static_cast<std::uint32_t>(thread->Param(0).m_value.m_int) : 1u;
    thread->PushNewUser(new RandomState(seed), g_randomType);
    return GM_OK;
}

int GM_CDECL gmf_randomOriginalSeed(gmThread* thread) {
    RandomState* state = ThisRandom(thread);
    if (!state) return GM_EXCEPTION;
    thread->PushInt(static_cast<std::int32_t>(state->seed));
    return GM_OK;
}

int GM_CDECL gmf_randomNext(gmThread* thread) {
    RandomState* state = ThisRandom(thread);
    if (!state) return GM_EXCEPTION;
    if (thread->GetNumParams() == 0) thread->PushFloat(RandomUnit(*state));
    else if (thread->GetNumParams() == 2) {
        const float lo = thread->ParamFloatOrInt(0, 0.0f);
        const float hi = thread->ParamFloatOrInt(1, 0.0f);
        thread->PushFloat(RandomRange(*state, lo, hi));
    } else return GM_EXCEPTION;
    return GM_OK;
}

int GM_CDECL gmf_randomNextInt(gmThread* thread) {
    RandomState* state = ThisRandom(thread);
    if (!state || thread->GetNumParams() < 2) return GM_EXCEPTION;
    const int lo = thread->Param(0).m_value.m_int;
    const int hi = thread->Param(1).m_value.m_int;
    thread->PushFloat(static_cast<float>(RandomInteger(*state, lo, hi)));
    return GM_OK;
}

int GM_CDECL gmf_randomNextGaussian(gmThread* thread) {
    RandomState* state = ThisRandom(thread);
    if (!state || thread->GetNumParams() < 2) return GM_EXCEPTION;
    const float mean = thread->ParamFloatOrInt(0, 0.0f);
    const float deviation = thread->ParamFloatOrInt(1, 0.0f);
    float sample;
    if (state->hasGaussian) {
        sample = state->gaussian;
        state->hasGaussian = false;
    } else {
        float x, y, square;
        do {
            x = std::fma(RandomUnit(*state), 2.0f, -1.0f);
            y = std::fma(RandomUnit(*state), 2.0f, -1.0f);
            square = std::fma(x, x, y * y);
        } while (square >= 1.0f);
        const float scale = std::sqrt(static_cast<float>(-2.0f * std::log(static_cast<double>(square))) / square);
        sample = scale * x;
        state->gaussian = scale * y;
        state->hasGaussian = true;
    }
    thread->PushFloat(std::fma(deviation, sample, mean));
    return GM_OK;
}

void GM_CDECL RandomGCDestruct(gmMachine*, gmUserObject* object) {
    delete static_cast<RandomState*>(object->m_user);
}

gmFunctionEntry s_randomMethods[] = {
    {"getOriginalSeed", gmf_randomOriginalSeed, nullptr},
    {"getNext", gmf_randomNext, nullptr},
    {"getNextInt", gmf_randomNextInt, nullptr},
    {"getNextGaussian", gmf_randomNextGaussian, nullptr},
};

float Random01() {
    return RandomUnit(g_globalRandom);
}
} // namespace

int GM_CDECL gmf_RANDOM_GetRandomReal(gmThread* a_thread) {
    int n = a_thread->GetNumParams();
    if (n == 2) {
        // Two-parameter form: (lo, hi)
        GM_FLOAT_OR_INT_PARAM(lo, 0, 0.0f);
        GM_FLOAT_OR_INT_PARAM(hi, 1, 1.0f);
        a_thread->PushFloat(RandomRange(g_globalRandom, lo, hi));
    } else if (n == 0) {
        // Zero-parameter form: random [0, 1)
        a_thread->PushFloat(Random01());
    } else return GM_EXCEPTION;
    return GM_OK;
}

int GM_CDECL gmf_RANDOM_GetRandomInteger(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_FLOAT_OR_INT_PARAM(lo, 0, 0.0f);
    GM_FLOAT_OR_INT_PARAM(hi, 1, 0.0f);
    int ilo = (int)lo, ihi = (int)hi;
    a_thread->PushInt(RandomInteger(g_globalRandom, ilo, ihi));
    return GM_OK;
}
int GM_CDECL gmf_RANDOM_GetRandomBoolean(gmThread* a_thread) {
    a_thread->PushInt((g_globalRandom.generator() & 0x10u) == 0u);
    return GM_OK;
}
int GM_CDECL gmf_RANDOM_GetRandomSign(gmThread* thread) {
    thread->PushFloat((g_globalRandom.generator() & 0x80000000u) ? -1.0f : 1.0f);
    return GM_OK;
}

int GM_CDECL gmf_REALPOINT(gmThread* a_thread) {
    if (StrictCalls::GetMode() != StrictCalls::Mode::Off)
        std::fputs("[strict] REALPOINT() raises a GameMonkey exception on PS3.\n", stderr);
    return GM_EXCEPTION;
}

static int g_alarmIDCounter = 0;
int GM_CDECL gmf_getUniqueAlarmID(gmThread* a_thread) {
    a_thread->PushInt(g_alarmIDCounter++);
    return GM_OK;
}

static int g_lfoIDCounter = 0;
int GM_CDECL gmf_getUniqueLFOID(gmThread* a_thread) {
    a_thread->PushInt(g_lfoIDCounter++);
    return GM_OK;
}


struct AlarmState {
    gmVariable owner;
    int alarmId = 0;
    float intervalMs = 0.0f;
    float elapsedMs = 0.0f;
    bool repeat = false;
    bool enabled = true;
};
std::vector<AlarmState> g_alarms;

gmVariable CanonicalOwner(gmMachine& a_machine, const gmVariable& a_owner) {
    if (a_owner.m_type != GM_TABLE) return a_owner;
    gmTableObject* table = (gmTableObject*)a_machine.GetObject(a_owner.m_value.m_ref);
    if (!table) return a_owner;
    gmVariable behavior = table->Get(&a_machine, "__behaviorOwner");
    return behavior.m_type == GM_TABLE ? behavior : a_owner;
}

AlarmState* FindAlarm(gmMachine& a_machine, const gmVariable& a_owner, int a_id) {
    gmVariable canonical = CanonicalOwner(a_machine, a_owner);
    for (auto& a : g_alarms) {
        gmVariable existingOwner = CanonicalOwner(a_machine, a.owner);
        if (a.alarmId == a_id && a.owner.m_type == GM_TABLE && canonical.m_type == GM_TABLE &&
            existingOwner.m_value.m_ref == canonical.m_value.m_ref) {
            return &a;
        }
    }
    return nullptr;
}

gmType g_alarmHandleType = -1;

struct AlarmHandleData {
    gmVariable owner;
    int alarmId;
    bool standalone = false;
    AlarmState standaloneState;
};

AlarmState* ThisAlarm(gmThread* a_thread) {
    AlarmHandleData* h = (AlarmHandleData*)a_thread->ThisUserCheckType(g_alarmHandleType);
    if (!h) return nullptr;
    if (h->standalone) return &h->standaloneState;
    return FindAlarm(*a_thread->GetMachine(), h->owner, h->alarmId);
}

int GM_CDECL gmf_alarm_setInterval(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread); if (!a) return GM_OK; // leniency: stale/deleted alarm
    GM_CHECK_NUM_PARAMS(1);
    GM_FLOAT_OR_INT_PARAM(ms, 0, 0.0f);
    a->intervalMs = ms;
    return GM_OK;
}
int GM_CDECL gmf_alarm_hardReset(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread); if (!a) return GM_OK;
    a->elapsedMs = 0.0f;
    return GM_OK;
}
int GM_CDECL gmf_alarm_reset(gmThread* a_thread) { return gmf_alarm_hardReset(a_thread); }
int GM_CDECL gmf_alarm_setIntervalAndHardReset(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread); if (!a) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(ms, 0, 0.0f);
    a->intervalMs = ms;
    a->elapsedMs = 0.0f;
    return GM_OK;
}
int GM_CDECL gmf_alarm_getInterval(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    a_thread->PushFloat(a ? a->intervalMs : 0.0f);
    return GM_OK;
}
int GM_CDECL gmf_alarm_isAlarming(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    a_thread->PushInt((a && a->enabled && a->elapsedMs >= a->intervalMs) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_alarm_getTimeTillAlarm(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    a_thread->PushFloat(a ? std::max(0.0f, a->intervalMs - a->elapsedMs) : 0.0f);
    return GM_OK;
}
int GM_CDECL gmf_alarm_getAlarmPercentage(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    float pct = !a ? 0.0f : (a->intervalMs <= 0.0f ? 1.0f :
        std::min(1.0f, a->elapsedMs / a->intervalMs));
    a_thread->PushFloat(pct);
    return GM_OK;
}
int GM_CDECL gmf_alarm_getMSElapsed(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    a_thread->PushFloat(a ? a->elapsedMs : 0.0f);
    return GM_OK;
}
int GM_CDECL gmf_alarm_isEnabled(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    a_thread->PushInt((a && a->enabled) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_alarm_setIsEnabled(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread); if (!a) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_INT_PARAM(v, 0, 1);
    a->enabled = (v != 0);
    return GM_OK;
}
int GM_CDECL gmf_alarm_phaseReset(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread); if (!a) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(phase, 0, 0.0f);
    a->elapsedMs = a->intervalMs * std::max(0.0f, std::min(1.0f, phase));
    return GM_OK;
}
int GM_CDECL gmf_alarm_randomReset(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread); if (!a) return GM_OK;
    a->elapsedMs = a->intervalMs * Random01();
    return GM_OK;
}
int GM_CDECL gmf_alarm_update(gmThread* a_thread) {
    AlarmState* a = ThisAlarm(a_thread);
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(ms, 0, 0.0f);
    if (a && a->enabled) a->elapsedMs += ms;
    a_thread->PushInt((a && a->enabled && a->elapsedMs >= a->intervalMs) ? 1 : 0);
    return GM_OK;
}

void GM_CDECL AlarmHandleGC(gmMachine*, gmUserObject* a_object) {
    delete (AlarmHandleData*)a_object->m_user;
}

void EnsureAlarmHandleType(gmMachine& a_machine) {
    if (g_alarmHandleType >= 0) return;
    g_alarmHandleType = a_machine.CreateUserType("ALARM");
    static gmFunctionEntry lib[] = {
        {"setInterval", gmf_alarm_setInterval, nullptr},
        {"setIntervalAndHardReset", gmf_alarm_setIntervalAndHardReset, nullptr},
        {"hardReset", gmf_alarm_hardReset, nullptr},
        {"reset", gmf_alarm_reset, nullptr},
        {"phaseReset", gmf_alarm_phaseReset, nullptr},
        {"randomReset", gmf_alarm_randomReset, nullptr},
        {"update", gmf_alarm_update, nullptr},
        {"getInterval", gmf_alarm_getInterval, nullptr},
        {"isAlarming", gmf_alarm_isAlarming, nullptr},
        {"getTimeTillAlarm", gmf_alarm_getTimeTillAlarm, nullptr},
        {"getAlarmPercentage", gmf_alarm_getAlarmPercentage, nullptr},
        {"getMSElapsed", gmf_alarm_getMSElapsed, nullptr},
        {"isEnabled", gmf_alarm_isEnabled, nullptr},
        {"setIsEnabled", gmf_alarm_setIsEnabled, nullptr},
    };
    a_machine.RegisterTypeLibrary(g_alarmHandleType, lib, sizeof(lib) / sizeof(lib[0]));
    a_machine.RegisterUserCallbacks(g_alarmHandleType, nullptr, AlarmHandleGC, nullptr);
}

int GM_CDECL gmf_ALARM(gmThread* a_thread) {
    // Retail accepts zero, one, or two arguments. The native wrapper reads
    // the first value as the interval and ignores a second argument.
    if (a_thread->GetNumParams() > 2) return GM_EXCEPTION;
    AlarmHandleData* handle = new AlarmHandleData();
    handle->standalone = true;
    if (a_thread->GetNumParams() >= 1) {
        GM_FLOAT_OR_INT_PARAM(ms, 0, 0.0f);
        handle->standaloneState.intervalMs = ms;
    }
    EnsureAlarmHandleType(*a_thread->GetMachine());
    a_thread->PushNewUser(handle, g_alarmHandleType);
    return GM_OK;
}

gmVariable MakeAlarmHandle(gmMachine& a_machine, const gmVariable& a_owner, int a_id) {
    EnsureAlarmHandleType(a_machine);
    AlarmHandleData* h = new AlarmHandleData{a_owner, a_id};
    gmVariable v; v.SetUser(a_machine.AllocUserObject(h, g_alarmHandleType));
    return v;
}

// addAlarm(id, intervalMs, repeat) -- see this section's header comment.
// Real callers all ignore the return value except via a SEPARATE
// getAlarm(id) call later, but returning a real handle here (rather than
// null) costs nothing and matches retail's own `ALARM(...)`-return shape.
int GM_CDECL gmf_addAlarm(gmThread* a_thread) {
    gmTableObject* self = EntityStorage(*a_thread->GetThis());
    if (!self) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(2);
    GM_INT_PARAM(id, 0, 0);
    GM_FLOAT_OR_INT_PARAM(intervalMs, 1, 0.0f);
    bool startReady = (a_thread->GetNumParams() >= 3) ? (a_thread->ParamInt(2, 0) != 0) : false;
    gmMachine& m = *a_thread->GetMachine();
    gmVariable owner = CanonicalOwner(*a_thread->GetMachine(), gmVariable(self));
    AlarmState* existing = FindAlarm(m, owner, id);
    if (existing) {
        existing->intervalMs = intervalMs;
        existing->repeat = true;
        existing->elapsedMs = startReady ? intervalMs : 0.0f;
        existing->enabled = true;
    } else {
        AlarmState a;
        a.owner = owner; a.alarmId = id; a.intervalMs = intervalMs; a.repeat = true;
        a.elapsedMs = startReady ? intervalMs : 0.0f;
        g_alarms.push_back(a);
    }
    a_thread->Push(MakeAlarmHandle(m, owner, id));
    return GM_OK;
}

int GM_CDECL gmf_deleteAlarm(gmThread* a_thread) {
    gmTableObject* self = EntityStorage(*a_thread->GetThis());
    if (!self) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_INT_PARAM(id, 0, 0);
    gmVariable owner = CanonicalOwner(*a_thread->GetMachine(), gmVariable(self));
    for (size_t i = 0; i < g_alarms.size(); ++i) {
        if (g_alarms[i].alarmId == id && g_alarms[i].owner.m_type == GM_TABLE &&
            CanonicalOwner(*a_thread->GetMachine(), g_alarms[i].owner).m_value.m_ref == owner.m_value.m_ref) {
            g_alarms.erase(g_alarms.begin() + (long)i);
            break;
        }
    }
    return GM_OK;
}

int GM_CDECL gmf_getAlarm(gmThread* a_thread) {
    gmTableObject* self = EntityStorage(*a_thread->GetThis());
    if (!self) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_INT_PARAM(id, 0, 0);
    gmMachine& m = *a_thread->GetMachine();
    gmVariable owner = CanonicalOwner(m, gmVariable(self));
    if (!FindAlarm(m, owner, id)) { a_thread->PushNull(); return GM_OK; }
    a_thread->Push(MakeAlarmHandle(m, owner, id));
    return GM_OK;
}

void TickAlarms(gmMachine& a_machine, float a_deltaMs) {
    struct FireEvent { gmVariable owner; int id; };
    std::vector<FireEvent> toFire;
    for (auto& a : g_alarms) {
        if (!a.enabled) continue;
        a.elapsedMs += a_deltaMs;
        if (a.elapsedMs >= a.intervalMs) {
            toFire.push_back({a.owner, a.alarmId});
            if (a.repeat) a.elapsedMs -= a.intervalMs;
            else a.enabled = false;
        }
    }
    for (auto& ev : toFire) {
        if (ev.owner.m_type != GM_TABLE) continue;
        gmTableObject* self = (gmTableObject*)a_machine.GetObject(ev.owner.m_value.m_ref);
        if (!self) continue;
        gmTableObject* target = self;
        gmVariable targetVar = ev.owner;
        if (self->Get(&a_machine, "onAlarm").m_type != GM_FUNCTION) {
            gmVariable behaviorOwner = self->Get(&a_machine, "__behaviorOwner");
            if (behaviorOwner.m_type == GM_TABLE) {
                gmTableObject* ownerTbl = (gmTableObject*)a_machine.GetObject(behaviorOwner.m_value.m_ref);
                if (ownerTbl && ownerTbl->Get(&a_machine, "onAlarm").m_type == GM_FUNCTION) {
                    target = ownerTbl; targetVar = behaviorOwner;
                }
            }
        }
        if (target->Get(&a_machine, "onAlarm").m_type != GM_FUNCTION) continue;
        gmCall call;
        if (call.BeginTableFunction(&a_machine, "onAlarm", target, EntityScriptValue(targetVar))) {
            call.AddParamInt(ev.id);
            call.End();
        }
    }
}

gmType g_lfoType = -1;
struct LFOData {
    float phase = 0.0f;
    float pulsePhase = 0.0f;
    float rateScalar = 0.001f;
    float lo = 0.0f;
    float hi = 1.0f;
    float contourX = 0.5f;
    float contourY = 0.5f;
    int waveform = 0;
};
LFOData* ThisLFO(gmThread* a_thread) { return (LFOData*)a_thread->ThisUserCheckType(g_lfoType); }
void SetLfoPhase(LFOData* l, float v) {
    if (l->waveform == 1) {
        l->phase = v > 0.5f ? 1.0f : 0.0f;
        l->pulsePhase = v > 0.5f ? (2.0f * v - 1.0f) : (2.0f * v);
    } else {
        l->phase = std::max(0.0f, std::min(1.0f, v));
    }
}
float LfoContourValue(float phase, float contourX, float contourY) {
    if (contourX == 0.0f || contourX == 1.0f) return 0.0f;
    if (phase < contourX) return (phase / contourX) * contourY;
    return ((phase - contourX) / (1.0f - contourX)) *
        (1.0f - contourY) + contourY;
}
float LfoOutputValue(float phase, float lo, float hi, float contourX, float contourY) {
    if (contourX == 0.0f) return lo;
    if (contourX == 1.0f) return hi;
    const float shaped = LfoContourValue(phase, contourX, contourY);
    return lo + (hi - lo) * shaped;
}
int GM_CDECL gmf_lfo_setPhase(gmThread* a_thread) {
    LFOData* l = ThisLFO(a_thread); if (!l) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(v, 0, 0.0f);
    SetLfoPhase(l, v);
    return GM_OK;
}
int GM_CDECL gmf_lfo_setRandomPhase(gmThread* a_thread) {
    LFOData* l = ThisLFO(a_thread); if (!l) return GM_OK;
    SetLfoPhase(l, GetEngineContext().gameSystem.NextRandom01());
    return GM_OK;
}
int GM_CDECL gmf_lfo_setRate(gmThread* a_thread) {
    LFOData* l = ThisLFO(a_thread); if (!l) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(v, 0, 1.0f);
    l->rateScalar = v > 0.0f ? 2.0f / v : 2.0f;
    return GM_OK;
}
int GM_CDECL gmf_lfo_setRange(gmThread* a_thread) { LFOData* l = ThisLFO(a_thread); if (!l) return GM_OK; GM_CHECK_NUM_PARAMS(2); GM_FLOAT_OR_INT_PARAM(lo, 0, 0.0f); GM_FLOAT_OR_INT_PARAM(hi, 1, 1.0f); l->lo = lo; l->hi = hi; return GM_OK; }
int GM_CDECL gmf_lfo_setContour(gmThread* a_thread) {
    LFOData* l = ThisLFO(a_thread); if (!l) return GM_OK;
    GM_CHECK_NUM_PARAMS(2);
    GM_FLOAT_OR_INT_PARAM(x, 0, 0.5f);
    GM_FLOAT_OR_INT_PARAM(y, 1, 0.5f);
    if (x == 0.0f || x == 1.0f) return GM_EXCEPTION;
    l->contourX = x;
    l->contourY = y;
    return GM_OK;
}
int GM_CDECL gmf_lfo_getValue(gmThread* a_thread) {
    LFOData* l = ThisLFO(a_thread);
    if (!l) { a_thread->PushFloat(0.0f); return GM_OK; }
    a_thread->PushFloat(LfoOutputValue(l->phase, l->lo, l->hi,
                                        l->contourX, l->contourY));
    return GM_OK;
}
int GM_CDECL gmf_lfo_update(gmThread* a_thread) {
    LFOData* l = ThisLFO(a_thread); if (!l) return GM_OK;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(ms, 0, 0.0f);
    float step = ms * l->rateScalar;
    if (!(step > 0.0f)) step = 0.0f;
    else if (step > 1.0f) step = 1.0f;
    if (l->waveform == 1) {
        l->pulsePhase += step;
        if (l->pulsePhase > 1.0f) {
            l->pulsePhase -= 1.0f;
            l->phase = l->phase == 0.0f ? 1.0f : 0.0f;
        }
    } else {
        l->phase += step;
        if (l->phase > 1.0f) l->phase -= 1.0f;
    }
    return GM_OK;
}
gmVariable MakeLFO(gmMachine& a_machine, int a_waveform) {
    if (g_lfoType < 0) {
        g_lfoType = a_machine.CreateUserType("LFO");
        static gmFunctionEntry lib[] = {
            {"setPhase", gmf_lfo_setPhase, nullptr},
            {"setRandomPhase", gmf_lfo_setRandomPhase, nullptr},
            {"setRate", gmf_lfo_setRate, nullptr},
            {"setRange", gmf_lfo_setRange, nullptr},
            {"setContour", gmf_lfo_setContour, nullptr},
            {"getValue", gmf_lfo_getValue, nullptr},
            {"update", gmf_lfo_update, nullptr},
        };
        a_machine.RegisterTypeLibrary(g_lfoType, lib, sizeof(lib) / sizeof(lib[0]));
    }
    LFOData* l = new LFOData();
    l->waveform = a_waveform;
    gmVariable v; v.SetUser(a_machine.AllocUserObject(l, g_lfoType));
    return v;
}
int GM_CDECL gmf_SAWLFO(gmThread* a_thread) { a_thread->Push(MakeLFO(*a_thread->GetMachine(), 0)); return GM_OK; }
int GM_CDECL gmf_PULSELFO(gmThread* a_thread) { a_thread->Push(MakeLFO(*a_thread->GetMachine(), 1)); return GM_OK; }
// No gmf_TRIANGLELFO here -- lfo_bindings.cpp registers the real global
// "TRIANGLELFO" constructor now (see RegisterScriptCompatBindings's own
// comment on why this file no longer competes with it).

std::string LfoSlot(int a_id) { return "__lfo_" + std::to_string(a_id); }

int GM_CDECL gmf_addLFO(gmThread* a_thread) {
    gmTableObject* self = EntityStorage(*a_thread->GetThis());
    if (!self) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(2);
    GM_INT_PARAM(id, 0, 0);
    gmMachine& machine = *a_thread->GetMachine();
    gmVariable owner = CanonicalOwner(machine, gmVariable(self));
    gmTableObject* table = (gmTableObject*)machine.GetObject(owner.m_value.m_ref);
    if (table) table->Set(&machine, LfoSlot(id).c_str(), a_thread->Param(1));
    a_thread->Push(a_thread->Param(1));
    return GM_OK;
}
int GM_CDECL gmf_deleteLFO(gmThread* a_thread) {
    gmTableObject* self = EntityStorage(*a_thread->GetThis());
    if (!self) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_INT_PARAM(id, 0, 0);
    gmMachine& machine = *a_thread->GetMachine();
    gmVariable owner = CanonicalOwner(machine, gmVariable(self));
    gmTableObject* table = (gmTableObject*)machine.GetObject(owner.m_value.m_ref);
    if (table) table->Set(&machine, LfoSlot(id).c_str(), gmVariable::s_null);
    return GM_OK;
}

constexpr float kGameBoardMinX = -2399.0f;
constexpr float kGameBoardMinY = -1339.0f;
constexpr float kGameBoardMaxX = 2399.0f;
constexpr float kGameBoardMaxY = 1339.0f;
constexpr float kGameBoardHalfWidth = kGameBoardMaxX;   // board is origin-centred
constexpr float kGameBoardHalfHeight = kGameBoardMaxY;

int GM_CDECL gmf_GameBoard_getMinPos(gmThread* a_thread) {
    a_thread->Push(MakeVector2D(*a_thread->GetMachine(), -kGameBoardHalfWidth, -kGameBoardHalfHeight));
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_getMaxPos(gmThread* a_thread) {
    a_thread->Push(MakeVector2D(*a_thread->GetMachine(), kGameBoardHalfWidth, kGameBoardHalfHeight));
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_getMidPos(gmThread* a_thread) {
    a_thread->Push(MakeVector2D(*a_thread->GetMachine(), 0.0f, 0.0f));
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_getWidth(gmThread* a_thread) { a_thread->PushFloat(kGameBoardHalfWidth * 2.0f); return GM_OK; }
int GM_CDECL gmf_GameBoard_getHeight(gmThread* a_thread) { a_thread->PushFloat(kGameBoardHalfHeight * 2.0f); return GM_OK; }
int GM_CDECL gmf_GameBoard_getRangeX(gmThread* a_thread) { a_thread->PushFloat(kGameBoardHalfWidth * 2.0f); return GM_OK; }
int GM_CDECL gmf_GameBoard_getRangeY(gmThread* a_thread) { a_thread->PushFloat(kGameBoardHalfHeight * 2.0f); return GM_OK; }
int GM_CDECL gmf_GameBoard_getRange(gmThread* a_thread) {
    a_thread->Push(MakeVector2D(*a_thread->GetMachine(), kGameBoardHalfWidth * 2.0f, kGameBoardHalfHeight * 2.0f));
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_getHypotenuse(gmThread* a_thread) {
    float w = kGameBoardHalfWidth * 2.0f, h = kGameBoardHalfHeight * 2.0f;
    a_thread->PushFloat(std::sqrt(w * w + h * h));
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_makeRandomPos(gmThread* a_thread) {
    float x = -kGameBoardHalfWidth + (kGameBoardHalfWidth * 2.0f) * Random01();
    float y = -kGameBoardHalfHeight + (kGameBoardHalfHeight * 2.0f) * Random01();
    a_thread->Push(MakeVector2D(*a_thread->GetMachine(), x, y));
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_isInGameBoard(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    gmMachine& m = *a_thread->GetMachine();
    float x = 0, y = 0;
    bool ok = false;
    if (a_thread->GetNumParams() >= 2) {
        GM_FLOAT_OR_INT_PARAM(px, 0, 0.0f); GM_FLOAT_OR_INT_PARAM(py, 1, 0.0f);
        x = px; y = py; ok = true;
    } else {
        ok = GetVector2D(m, a_thread->Param(0), x, y);
    }
    bool inBoard = ok && x >= -kGameBoardHalfWidth && x <= kGameBoardHalfWidth &&
                    y >= -kGameBoardHalfHeight && y <= kGameBoardHalfHeight;
    a_thread->PushInt(inBoard ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_GameBoard_setBoundsNoop(gmThread* a_thread) { return GM_OK; }

gmFunctionEntry s_gameBoardLib[] = {
    {"getMinPos", gmf_GameBoard_getMinPos, nullptr},
    {"getMaxPos", gmf_GameBoard_getMaxPos, nullptr},
    {"getMidPos", gmf_GameBoard_getMidPos, nullptr},
    {"getWidth", gmf_GameBoard_getWidth, nullptr},
    {"getHeight", gmf_GameBoard_getHeight, nullptr},
    {"getRangeX", gmf_GameBoard_getRangeX, nullptr},
    {"getRangeY", gmf_GameBoard_getRangeY, nullptr},
    {"getRange", gmf_GameBoard_getRange, nullptr},
    {"getHypotenuse", gmf_GameBoard_getHypotenuse, nullptr},
    {"makeRandomPos", gmf_GameBoard_makeRandomPos, nullptr},
    {"makeRandomPosOutsideOfGameBoard", gmf_GameBoard_makeRandomPos, nullptr},
    {"isInGameBoard", gmf_GameBoard_isInGameBoard, nullptr},
    {"setMinPos", gmf_GameBoard_setBoundsNoop, nullptr},
    {"setMaxPos", gmf_GameBoard_setBoundsNoop, nullptr},
};

// setTexture() -- Stub (not in binary)
int GM_CDECL gmf_setTexture(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    return GM_OK;
}

// setIsUsesTexture() -- Stub
int GM_CDECL gmf_setIsUsesTexture(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    return GM_OK;
}

// isUsesTexture() -- Stub
int GM_CDECL gmf_isUsesTexture(gmThread* a_thread) {
    a_thread->PushInt(0);
    return GM_OK;
}

// beginTexture() -- Stub (not in binary)
int GM_CDECL gmf_beginTexture(gmThread* a_thread) {
    return GM_OK;
}

// endTexture() -- Stub (not in binary)
int GM_CDECL gmf_endTexture(gmThread* a_thread) {
    return GM_OK;
}

// loadTexture() -- Stub
int GM_CDECL gmf_loadTexture(gmThread* a_thread) {
    a_thread->PushNull();
    return GM_OK;
}

// deleteLoadedTextures() -- Stub
int GM_CDECL gmf_deleteLoadedTextures(gmThread* a_thread) {
    return GM_OK;
}

// drawTexture() -- Stub
int GM_CDECL gmf_drawTexture(gmThread* a_thread) {
    return GM_OK;
}

void RegisterScriptCompatBindings(gmMachine& a_machine) {
    // Global random functions
    g_globalRandom = RandomState{1};
    g_randomType = a_machine.CreateUserType("RANDOM");
    a_machine.RegisterTypeLibrary(g_randomType, s_randomMethods, sizeof(s_randomMethods) / sizeof(s_randomMethods[0]));
    a_machine.RegisterUserCallbacks(g_randomType, nullptr, RandomGCDestruct, nullptr);
    a_machine.RegisterLibraryFunction("RANDOM", gmf_randomConstructor);
    a_machine.RegisterLibraryFunction("RANDOM_GetRandomSign", gmf_RANDOM_GetRandomSign);
    a_machine.GetGlobals()->Set(&a_machine, "RANDOM_GetRandomReal",
        gmVariable(a_machine.AllocFunctionObject(gmf_RANDOM_GetRandomReal)));
    a_machine.GetGlobals()->Set(&a_machine, "RANDOM_GetRandomInteger",
        gmVariable(a_machine.AllocFunctionObject(gmf_RANDOM_GetRandomInteger)));
    a_machine.GetGlobals()->Set(&a_machine, "RANDOM_GetRandomBoolean",
        gmVariable(a_machine.AllocFunctionObject(gmf_RANDOM_GetRandomBoolean)));
    a_machine.GetGlobals()->Set(&a_machine, "SAWLFO",
        gmVariable(a_machine.AllocFunctionObject(gmf_SAWLFO)));
    a_machine.GetGlobals()->Set(&a_machine, "PULSELFO",
        gmVariable(a_machine.AllocFunctionObject(gmf_PULSELFO)));

    // REALPOINT type (2D point/vector)
    a_machine.GetGlobals()->Set(&a_machine, "REALPOINT",
        gmVariable(a_machine.AllocFunctionObject(gmf_REALPOINT)));

    // Alarm ID management
    EnsureAlarmHandleType(a_machine);
    a_machine.GetGlobals()->Set(&a_machine, "ALARM",
        gmVariable(a_machine.AllocFunctionObject(gmf_ALARM)));
    a_machine.GetGlobals()->Set(&a_machine, "getUniqueAlarmID",
        gmVariable(a_machine.AllocFunctionObject(gmf_getUniqueAlarmID)));
    a_machine.GetGlobals()->Set(&a_machine, "addAlarm",
        gmVariable(a_machine.AllocFunctionObject(gmf_addAlarm)));
    a_machine.GetGlobals()->Set(&a_machine, "deleteAlarm",
        gmVariable(a_machine.AllocFunctionObject(gmf_deleteAlarm)));
    a_machine.GetGlobals()->Set(&a_machine, "getAlarm",
        gmVariable(a_machine.AllocFunctionObject(gmf_getAlarm)));

    // LFO ID management
    a_machine.GetGlobals()->Set(&a_machine, "getUniqueLFOID",
        gmVariable(a_machine.AllocFunctionObject(gmf_getUniqueLFOID)));
    a_machine.GetGlobals()->Set(&a_machine, "addLFO",
        gmVariable(a_machine.AllocFunctionObject(gmf_addLFO)));
    a_machine.GetGlobals()->Set(&a_machine, "deleteLFO",
        gmVariable(a_machine.AllocFunctionObject(gmf_deleteLFO)));

    // Texture functions
    a_machine.GetGlobals()->Set(&a_machine, "setTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_setTexture)));
    a_machine.GetGlobals()->Set(&a_machine, "setIsUsesTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_setIsUsesTexture)));
    a_machine.GetGlobals()->Set(&a_machine, "isUsesTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_isUsesTexture)));
    a_machine.GetGlobals()->Set(&a_machine, "loadTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_loadTexture)));
    a_machine.GetGlobals()->Set(&a_machine, "deleteLoadedTextures",
        gmVariable(a_machine.AllocFunctionObject(gmf_deleteLoadedTextures)));
    a_machine.GetGlobals()->Set(&a_machine, "drawTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_drawTexture)));
    a_machine.GetGlobals()->Set(&a_machine, "beginTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_beginTexture)));
    a_machine.GetGlobals()->Set(&a_machine, "endTexture",
        gmVariable(a_machine.AllocFunctionObject(gmf_endTexture)));

    a_machine.RegisterLibrary(s_gameBoardLib, sizeof(s_gameBoardLib) / sizeof(s_gameBoardLib[0]), "GameBoard");
}

bool IsPointInGameBoard(float a_x, float a_y) {
    return a_x >= -kGameBoardHalfWidth && a_x <= kGameBoardHalfWidth &&
           a_y >= -kGameBoardHalfHeight && a_y <= kGameBoardHalfHeight;
}
