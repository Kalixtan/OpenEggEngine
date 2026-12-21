#include "gmThread.h"
#include "sequencer_bindings.h"
#include "gmCall.h"
#include "gmTableObject.h"
#include "gmUserObject.h"
#include "gmIncGC.h"
#include "gmOperators.h"
#include "../core/process_manager.h" // RootGmVariable/UnrootGmVariable
#include "../core/retail_object_id.h"
#include "../core/retail_math.h"
#include "../core/strict_calls.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <limits>
#include <string>
#include <utility>

namespace {

gmType g_sequencerType = -1;
gmType g_sequencerListRefType = -1;
gmType g_sequencerTriggerType = -1;
gmType g_sequencerTriggerListType = -1;
gmType g_sequencerActionType = -1;
uint64_t g_nextSequencerSerial = 1;

void ShadeReference(gmMachine& machine, const gmVariable& value) {
#if GM_USE_INCGC
    if (value.IsReference()) {
        machine.GetGC()->WriteBarrier(machine.GetObject(value.m_value.m_ref));
    }
#else
    (void)machine;
    (void)value;
#endif
}

float RetailFselMaxZero(float value) {
    // PPC fsel selects its original second operand for NaN comparisons; the
    // ordinary std::max ordering would instead return the zero operand.
    return std::isnan(value) ? value : std::max(0.0f, value);
}

struct SequencerTrigger {
    uint64_t serial = 0;
    int pattern = 0;
    int step = 0;
    gmVariable action = gmVariable::s_null; // normally a SEQUENCERACTION native object
    bool looped = true;
    // restart(step) inserts a native one-shot action whose callback resets
    // the sequencer. It does not carry a script action or returned handle.
    bool restartAction = false;
    gmVariable handle = gmVariable::s_null;
};

struct SequencerTriggerList {
    gmMachine* machine = nullptr;
    bool ownerAlive = true;
    uint64_t nextSerial = 1;
    std::vector<SequencerTrigger> values;
    // Retail trigger iterators retain their current node after clearTriggers.
    // Keep cleared nodes alive for existing cursors, but exclude them from
    // list size, reset, and normal traversal.
    std::vector<SequencerTrigger> retired;
};

struct SequencerTriggerHandle {
    int pattern = 0;
    int step = 0;
    bool looped = true;
    gmVariable action = gmVariable::s_null;
    gmMachine* machine = nullptr;
};

struct SequencerData {
    int32_t objectId = 0;       // retail constructor assigns the next object ID
    int bpm = 98;                // retail constructor +0x4c
    int numStepsPerPattern = 32; // retail constructor +0x54
    int loopLen = 1;             // number of patterns before +0x24 wraps, retail +0x58
    int currentStep = -1;        // retail constructor +0x28; first tick reaches step zero
    int currentPattern = 0;
    float volume = 1.0f;
    float pan = 0.0f;
    bool isPlaying = false;
    gmVariable handle = gmVariable::s_null; // GM sequencer object returned by SEQUENCER()
    uint64_t serial = 0;         // insertion order in retail's manager list
    std::shared_ptr<SequencerTriggerList> triggers = std::make_shared<SequencerTriggerList>();
    float msTillNextStep = 0.0f; // retail countdown at +0x48
    float msPerStep = (1.0f / (98.0f * 0.01666666753590107f)) * 1000.0f * 0.125f;

    int EffectiveLen() const { return numStepsPerPattern; }
    float CalculateMsPerStep() const {
        return (1.0f / ((float)bpm * 0.01666666753590107f)) * 1000.0f * 0.125f;
    }
    float MsPerStep() const { return msPerStep; }
};

struct SequencerTriggerListRefData {
    std::shared_ptr<SequencerTriggerList> list;
    uint64_t currentSerial = 0; // zero is the end sentinel
};

struct SequencerActionData {
    gmVariable boundTable = gmVariable::s_null;
    bool tagged = false;
};

struct SequencerActionHandle {
    std::shared_ptr<SequencerActionData> data;
};

SequencerActionData* ActionData(gmUserObject* object) {
    if (!object || object->GetType() != g_sequencerActionType) return nullptr;
    auto* handle = static_cast<SequencerActionHandle*>(object->m_user);
    return handle ? handle->data.get() : nullptr;
}

std::vector<SequencerData*>& AllSequencers() {
    static std::vector<SequencerData*> all;
    return all;
}

std::vector<uint64_t>& PausedSequencerSerials() {
    static std::vector<uint64_t> paused;
    return paused;
}

struct SequencerListRefData { uint64_t currentSerial = 0; };

SequencerTrigger* FindTriggerBySerial(SequencerTriggerList* list, uint64_t serial) {
    if (!list || serial == 0) return nullptr;
    for (auto& trigger : list->values)
        if (trigger.serial == serial) return &trigger;
    for (auto& trigger : list->retired)
        if (trigger.serial == serial) return &trigger;
    return nullptr;
}

SequencerTriggerListRefData* ThisTriggerListRef(gmThread* thread) {
    return (SequencerTriggerListRefData*)thread->ThisUserCheckType(g_sequencerTriggerListType);
}
int GM_CDECL gmf_triggerList_isValid(gmThread* thread) {
    auto* ref = ThisTriggerListRef(thread);
    thread->PushInt(ref && FindTriggerBySerial(ref->list.get(), ref->currentSerial) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_triggerList_get(gmThread* thread) {
    auto* ref = ThisTriggerListRef(thread);
    SequencerTrigger* trigger = ref ? FindTriggerBySerial(ref->list.get(), ref->currentSerial) : nullptr;
    if (trigger) {
        // Retail wraps the list entry again for each get() call. The trigger
        // data stays in the list; only the script-facing handle is new.
        auto* handle = new SequencerTriggerHandle();
        handle->pattern = trigger->pattern;
        handle->step = trigger->step;
        handle->looped = trigger->looped;
        handle->action = trigger->action;
        handle->machine = thread->GetMachine();
        thread->PushNewUser(handle, g_sequencerTriggerType);
    } else {
        thread->PushNull();
    }
    return GM_OK;
}
int GM_CDECL gmf_triggerList_goToNext(gmThread* thread) {
    auto* ref = ThisTriggerListRef(thread);
    if (!ref || !ref->list) return GM_OK;
    if (ref->currentSerial == 0) {
        ref->currentSerial = ref->list->values.empty() ? 0 : ref->list->values.front().serial;
        return GM_OK;
    }
    for (size_t i = 0; i < ref->list->values.size(); ++i) {
        if (ref->list->values[i].serial != ref->currentSerial) continue;
        ref->currentSerial = i + 1 < ref->list->values.size()
            ? ref->list->values[i + 1].serial : 0;
        return GM_OK;
    }
    ref->currentSerial = 0;
    return GM_OK;
}
int GM_CDECL gmf_triggerList_reset(gmThread* thread) {
    auto* ref = ThisTriggerListRef(thread);
    if (ref)
        ref->currentSerial = ref->list && !ref->list->values.empty()
            ? ref->list->values.front().serial : 0;
    return GM_OK;
}
int GM_CDECL gmf_triggerList_size(gmThread* thread) {
    auto* ref = ThisTriggerListRef(thread);
    thread->PushInt(ref && ref->list ? (gmint)ref->list->values.size() : 0);
    return GM_OK;
}
void GM_CDECL TriggerListRefGCDestruct(gmMachine*, gmUserObject* object) {
    auto* ref = (SequencerTriggerListRefData*)object->m_user;
    if (ref && ref->list && ref->list->ownerAlive && ref->list.use_count() == 2) {
        ref->list->retired.clear();
    }
    delete ref;
}
gmFunctionEntry s_sequencerTriggerListLib[] = {
    {"get", gmf_triggerList_get, nullptr},
    {"isValid", gmf_triggerList_isValid, nullptr},
    {"goToNext", gmf_triggerList_goToNext, nullptr},
    {"reset", gmf_triggerList_reset, nullptr},
    {"size", gmf_triggerList_size, nullptr},
};

SequencerData* FindSequencerBySerial(uint64_t serial) {
    if (serial == 0) return nullptr;
    for (SequencerData* s : AllSequencers())
        if (s && s->serial == serial) return s;
    return nullptr;
}

uint64_t FirstSequencerSerialAfter(uint64_t serial) {
    uint64_t next = 0;
    for (SequencerData* s : AllSequencers())
        if (s && s->serial > serial && (next == 0 || s->serial < next)) next = s->serial;
    return next;
}

int GM_CDECL gmf_sequencerListRef_isValid(gmThread* a_thread) {
    auto* it = (SequencerListRefData*)a_thread->ThisUserCheckType(g_sequencerListRefType);
    a_thread->PushInt(it && FindSequencerBySerial(it->currentSerial) ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_sequencerListRef_goToNext(gmThread* a_thread) {
    auto* it = (SequencerListRefData*)a_thread->ThisUserCheckType(g_sequencerListRefType);
    if (it) {
        it->currentSerial = it->currentSerial == 0
            ? FirstSequencerSerialAfter(0)
            : FirstSequencerSerialAfter(it->currentSerial);
    }
    return GM_OK;
}

int GM_CDECL gmf_sequencerListRef_get(gmThread* a_thread) {
    auto* it = (SequencerListRefData*)a_thread->ThisUserCheckType(g_sequencerListRefType);
    SequencerData* s = it ? FindSequencerBySerial(it->currentSerial) : nullptr;
    if (s) a_thread->Push(s->handle);
    else a_thread->PushNull();
    return GM_OK;
}

int GM_CDECL gmf_sequencerListRef_reset(gmThread* a_thread) {
    auto* it = (SequencerListRefData*)a_thread->ThisUserCheckType(g_sequencerListRefType);
    if (it) it->currentSerial = FirstSequencerSerialAfter(0);
    return GM_OK;
}

int GM_CDECL gmf_sequencerListRef_size(gmThread* a_thread) {
    a_thread->PushInt((gmint)AllSequencers().size());
    return GM_OK;
}

gmFunctionEntry s_sequencerListRefLib[] = {
    {"get", gmf_sequencerListRef_get, nullptr},
    {"isValid", gmf_sequencerListRef_isValid, nullptr},
    {"goToNext", gmf_sequencerListRef_goToNext, nullptr},
    {"reset", gmf_sequencerListRef_reset, nullptr},
    {"size", gmf_sequencerListRef_size, nullptr},
};

void GM_CDECL SequencerListRefGCDestruct(gmMachine*, gmUserObject* a_object) {
    delete (SequencerListRefData*)a_object->m_user;
}

int WrapStep(int a_step, int a_len) {
    if (a_len == 0) return a_step;
    int w = a_step % a_len;
    if (w < 0) w += a_len;
    return w;
}

int StepsForNoteType(int a_type) {
    return a_type >= 0 && a_type <= 5 ? 1 << a_type : 0;
}

struct TriggerPosition { int pattern; int step; };

TriggerPosition NextNotePosition(const SequencerData& a_seq, int a_noteType) {
    const int spacing = StepsForNoteType(a_noteType);
    if (spacing <= 0) return {a_seq.currentPattern, 0};
    int pattern = a_seq.currentPattern;
    int step = (a_seq.currentStep / spacing) * spacing + spacing;
    if (a_seq.numStepsPerPattern > 0 && step >= a_seq.numStepsPerPattern) {
        ++pattern;
        step -= a_seq.numStepsPerPattern;
        if (pattern >= a_seq.loopLen) pattern = 0;
    }
    return {pattern, step};
}

void InsertTrigger(SequencerData& a_seq, SequencerTrigger a_trigger) {
    if (a_trigger.serial == 0)
        a_trigger.serial = a_seq.triggers->nextSerial++;
    auto& triggers = a_seq.triggers->values;
    auto it = std::upper_bound(triggers.begin(), triggers.end(), a_trigger,
        [](const SequencerTrigger& value, const SequencerTrigger& existing) {
            return value.pattern < existing.pattern ||
                (value.pattern == existing.pattern && value.step < existing.step);
        });
    triggers.insert(it, std::move(a_trigger));
}

void FireTrigger(gmMachine& a_machine, const gmVariable& a_action) {
    if (a_action.m_type != g_sequencerActionType) return;
    auto* userObject = static_cast<gmUserObject*>(
        a_machine.GetObject(a_action.m_value.m_ref));
    auto* action = ActionData(userObject);
    if (!action || action->boundTable.m_type != GM_TABLE) return;
    gmTableObject* callbackTable = static_cast<gmTableObject*>(
        a_machine.GetObject(action->boundTable.m_value.m_ref));
    if (!callbackTable) return;
    static const bool s_traceTriggerActions =
        std::getenv("GE3_TRACE_SEQUENCER_STEPS") != nullptr;
    if (s_traceTriggerActions) {
        gmVariable parent = callbackTable->Get(&a_machine, "parent");
        int setup = -1;
        if (parent.m_type == GM_TABLE) {
            auto* parentTable = static_cast<gmTableObject*>(a_machine.GetObject(parent.m_value.m_ref));
            gmVariable called = parentTable
                ? parentTable->Get(&a_machine, "calledSetupLevel") : gmVariable::s_null;
            setup = called.m_type == GM_INT ? called.m_value.m_int : -1;
        }
        std::fprintf(stderr, "[sequencer-fire] execute=%d setup=%d\n",
            callbackTable->Get(&a_machine, "execute").m_type == GM_FUNCTION ? 1 : 0,
            setup);
    }
    gmCall call;
    // The callback is looked up on the selected table but called with the
    // SEQUENCERACTION instance as `this`.
    if (call.BeginTableFunction(&a_machine, "execute", callbackTable, a_action)) {
        call.End();
    }
}

SequencerData* ThisSequencer(gmThread* a_thread) {
    return (SequencerData*)a_thread->ThisUserCheckType(g_sequencerType);
}

gmVariable CreateSequencerTriggerHandle(gmMachine& a_machine, int a_pattern,
                                        int a_step, bool a_looped,
                                        const gmVariable& a_action);

SequencerTriggerHandle* ThisTriggerHandle(gmThread* a_thread) {
    return (SequencerTriggerHandle*)a_thread->ThisUserCheckType(g_sequencerTriggerType);
}
int GM_CDECL gmf_trigger_getPattern(gmThread* a_thread) {
    auto* trigger = ThisTriggerHandle(a_thread); if (!trigger) return GM_EXCEPTION;
    a_thread->PushInt(trigger->pattern);
    return GM_OK;
}
int GM_CDECL gmf_trigger_getStep(gmThread* a_thread) {
    auto* trigger = ThisTriggerHandle(a_thread); if (!trigger) return GM_EXCEPTION;
    a_thread->PushInt(trigger->step);
    return GM_OK;
}
int GM_CDECL gmf_trigger_getLooped(gmThread* a_thread) {
    auto* trigger = ThisTriggerHandle(a_thread); if (!trigger) return GM_EXCEPTION;
    a_thread->PushInt(trigger->looped ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_trigger_getAction(gmThread* a_thread) {
    auto* trigger = ThisTriggerHandle(a_thread); if (!trigger) return GM_EXCEPTION;
    if (trigger->action.m_type == g_sequencerActionType) {
        auto* object = static_cast<gmUserObject*>(
            a_thread->GetMachine()->GetObject(trigger->action.m_value.m_ref));
        auto* handle = object && object->GetType() == g_sequencerActionType
            ? static_cast<SequencerActionHandle*>(object->m_user) : nullptr;
        if (handle) {
            a_thread->PushNewUser(new SequencerActionHandle{handle->data},
                                  g_sequencerActionType);
            return GM_OK;
        }
    }
    a_thread->Push(trigger->action);
    return GM_OK;
}
gmFunctionEntry s_sequencerTriggerLib[] = {
    {"getPattern", gmf_trigger_getPattern, nullptr},
    {"getStep", gmf_trigger_getStep, nullptr},
    {"getLooped", gmf_trigger_getLooped, nullptr},
    {"getAction", gmf_trigger_getAction, nullptr},
};
void GM_CDECL SequencerTriggerGCDestruct(gmMachine*, gmUserObject* a_object) {
    auto* trigger = (SequencerTriggerHandle*)a_object->m_user;
    delete trigger;
}

bool IsActionTagged(gmMachine& a_machine, const gmVariable& a_action) {
    if (a_action.m_type != g_sequencerActionType) return false;
    auto* object = static_cast<gmUserObject*>(
        a_machine.GetObject(a_action.m_value.m_ref));
    auto* action = ActionData(object);
    return action && action->tagged;
}

// ---------------------------------------------------------------------
// SEQUENCER
// ---------------------------------------------------------------------

// The retail constructor's argument is a GameSystem pointer at +0x60;
// its own timing defaults are BPM 98 and 32 steps per pattern.
int GM_CDECL gmf_SEQUENCER(gmThread* a_thread) {
    a_thread->Push(CreateSequencerInstance(*a_thread->GetMachine(), 98));
    return GM_OK;
}

int GM_CDECL gmf_getNumStepsPerPattern(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->numStepsPerPattern);
    return GM_OK;
}
int GM_CDECL gmf_getSequencerObjectID(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->objectId);
    return GM_OK;
}
int GM_CDECL gmf_setNumStepsPerPattern(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    const gmVariable& arg = a_thread->Param(0);
    const int32_t numSteps = arg.m_type == GM_FLOAT
        ? RetailMath::Fctiwz(arg.m_value.m_float)
        : arg.m_value.m_int;
    s->numStepsPerPattern = numSteps;
    s->msPerStep = s->CalculateMsPerStep();
    s->msTillNextStep = 0.0f;
    return GM_OK;
}
int GM_CDECL gmf_getBPM(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->bpm);
    return GM_OK;
}
int GM_CDECL gmf_setLoopLen(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(n, 0, 1.0f);
    s->loopLen = (int)n;
    return GM_OK;
}
int GM_CDECL gmf_setCurrentStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    const gmVariable& arg = a_thread->Param(0);
    s->currentStep = arg.m_type == GM_FLOAT
        ? RetailMath::Fctiwz(arg.m_value.m_float)
        : arg.m_value.m_int; // Retail writes directly, without wrapping or side effects.
    return GM_OK;
}
int GM_CDECL gmf_setVolume(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(v, 0, 1.0f);
    s->volume = v;
    return GM_OK;
}
int GM_CDECL gmf_setPan(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(v, 0, 0.0f);
    s->pan = v;
    return GM_OK;
}
int GM_CDECL gmf_setBPM(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    if (a_thread->GetNumParams() < 1 || a_thread->GetNumParams() > 2) return GM_EXCEPTION;
    const gmVariable& bpmArg = a_thread->Param(0);
    s->bpm = bpmArg.m_type == GM_FLOAT
        ? RetailMath::Fctiwz(bpmArg.m_value.m_float)
        : bpmArg.m_value.m_int;
    s->msPerStep = s->CalculateMsPerStep();
    if (a_thread->GetNumParams() == 1 || a_thread->Param(1).m_value.m_int == 0)
        s->msTillNextStep = 0.0f;
    return GM_OK;
}
int GM_CDECL gmf_restart(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    if (a_thread->GetNumParams() > 1) return GM_EXCEPTION;
    if (a_thread->GetNumParams() == 1) {
        GM_FLOAT_OR_INT_PARAM(step, 0, 0.0f);
        const int integerStep = (int)step;
        SequencerTrigger trigger;
        trigger.step = s->numStepsPerPattern > 0
            ? WrapStep(integerStep, s->numStepsPerPattern) : std::max(0, integerStep);
        trigger.looped = false;
        trigger.restartAction = true;
        gmMachine& machine = *a_thread->GetMachine();
        trigger.handle = CreateSequencerTriggerHandle(machine, trigger.pattern,
            trigger.step, trigger.looped, trigger.action);
        ShadeReference(machine, trigger.handle);
        InsertTrigger(*s, std::move(trigger));
        return GM_OK;
    }
    s->currentPattern = 0;
    s->currentStep = -1;
    s->isPlaying = true;
    return GM_OK;
}
int GM_CDECL gmf_start(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    s->isPlaying = true;
    return GM_OK;
}
int GM_CDECL gmf_stop(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    s->isPlaying = false;
    return GM_OK;
}
int GM_CDECL gmf_isPlaying(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->isPlaying ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_getNumStepsPerNote(gmThread* a_thread) {
    if (!ThisSequencer(a_thread)) return GM_EXCEPTION;
    const int noteType = a_thread->Param(0).m_value.m_int;
    a_thread->PushInt(StepsForNoteType(noteType));
    return GM_OK;
}
int GM_CDECL gmf_getNoteTime(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    const int noteType = a_thread->Param(0).m_value.m_int;
    a_thread->PushFloat((float)StepsForNoteType(noteType) * s->CalculateMsPerStep());
    return GM_OK;
}
int GM_CDECL gmf_getMSPerStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushFloat(s->MsPerStep());
    return GM_OK;
}

int SetTriggerImpl(gmThread* a_thread, bool a_sixteenStep) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    gmMachine& m = *a_thread->GetMachine();
    int n = a_thread->GetNumParams();
    if (n < 2 || n > 4) { GM_EXCEPTION_MSG("setTrigger: expecting 2-4 params"); return GM_EXCEPTION; }
    GM_INT_PARAM(first, 0, 0);
    gmVariable action;
    int pattern = 0;
    int step = first;
    bool looped = true;
    if (n == 2) {
        action = a_thread->Param(1);
    } else if (n == 3 && a_thread->Param(1).m_type == GM_INT) {
        // (pattern, step, action)
        pattern = first;
        step = a_thread->Param(1).m_value.m_int;
        action = a_thread->Param(2);
    } else if (n == 3) {
        // (step, action, looped)
        action = a_thread->Param(1);
        GM_INT_PARAM(lp, 2, 1);
        looped = (lp != 0);
    } else {
        GM_INT_PARAM(explicitStep, 1, 0);
        pattern = first;
        step = explicitStep;
        action = a_thread->Param(2);
        GM_INT_PARAM(lp, 3, 1);
        looped = (lp != 0);
    }

    if (a_sixteenStep) step *= StepsForNoteType(1);
    const bool explicitPattern = n == 4 || (n == 3 && a_thread->Param(1).m_type == GM_INT);
    if (!explicitPattern) step = s->numStepsPerPattern > 0
        ? WrapStep(step, s->numStepsPerPattern) : std::max(0, step);
    SequencerTrigger t;
    t.pattern = pattern;
    t.step = step;
    t.action = action;
    t.looped = looped;
    t.handle = CreateSequencerTriggerHandle(m, pattern, step, looped, action);
    gmVariable handle = t.handle;
    ShadeReference(m, t.handle);
    InsertTrigger(*s, std::move(t));
    a_thread->Push(handle);
    return GM_OK;
}
int GM_CDECL gmf_setTrigger(gmThread* a_thread) { return SetTriggerImpl(a_thread, false); }
int GM_CDECL gmf_setTrigger16(gmThread* a_thread) { return SetTriggerImpl(a_thread, true); }

int GM_CDECL gmf_setTriggerOnNext(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    gmMachine& m = *a_thread->GetMachine();
    int n = a_thread->GetNumParams();
    if (n < 2 || n > 3) { GM_EXCEPTION_MSG("setTriggerOnNext: expecting 2-3 params"); return GM_EXCEPTION; }
    GM_INT_PARAM(noteType, 0, 0);
    gmVariable action = a_thread->Param(1);
    bool looped = true;
    if (n == 3) { GM_INT_PARAM(lp, 2, 1); looped = (lp != 0); }

    const TriggerPosition pos = NextNotePosition(*s, noteType);
    SequencerTrigger t;
    t.pattern = pos.pattern;
    t.step = pos.step;
    t.action = action;
    t.looped = looped;
    t.handle = CreateSequencerTriggerHandle(m, pos.pattern, pos.step, looped, action);
    gmVariable handle = t.handle;
    ShadeReference(m, t.handle);
    InsertTrigger(*s, std::move(t));
    a_thread->Push(handle);
    return GM_OK;
}
int GM_CDECL gmf_moveTriggerToFront(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1);
    gmVariable handle = a_thread->Param(0);
    if (handle.m_type == g_sequencerTriggerType) {
        auto& triggers = s->triggers->values;
        for (size_t i = 0; i < triggers.size(); ++i) {
            if (triggers[i].handle.m_type == g_sequencerTriggerType &&
                triggers[i].handle.m_value.m_ref == handle.m_value.m_ref) {
                if (triggers.size() > 1 && i + 1 == triggers.size()) {
                    static bool warned = false;
                    if (!warned) {
                        std::fprintf(stderr, "[sequencer] warning: moving the last of multiple triggers crashed retail PS3 in the parity probe\n");
                        warned = true;
                    }
                }
                SequencerTrigger t = triggers[i];
                triggers.erase(triggers.begin() + i);
                if (i == triggers.size() && !triggers.empty()) {
                    // Retail dereferences the list sentinel here. Keep this
                    // path safe after the warning above.
                    auto firstAtPosition = std::lower_bound(triggers.begin(), triggers.end(), t,
                        [](const SequencerTrigger& existing, const SequencerTrigger& value) {
                            return existing.pattern < value.pattern ||
                                (existing.pattern == value.pattern && existing.step < value.step);
                        });
                    triggers.insert(firstAtPosition, std::move(t));
                } else {
                    // Retail starts at the successor, walks back while the
                    // moved position is <= its current node, then inserts before it.
                    size_t at = i;
                    while (at > 0 &&
                           (t.pattern < triggers[at].pattern ||
                            (t.pattern == triggers[at].pattern && t.step <= triggers[at].step))) {
                        --at;
                    }
                    triggers.insert(triggers.begin() + at, std::move(t));
                }
                break;
            }
        }
    }
    return GM_OK;
}
int GM_CDECL gmf_clearTriggers(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    auto& values = s->triggers->values;
    if (s->triggers.use_count() > 1) {
        s->triggers->retired.insert(s->triggers->retired.end(),
            std::make_move_iterator(values.begin()),
            std::make_move_iterator(values.end()));
    } else {
        s->triggers->retired.clear();
    }
    values.clear();
    return GM_OK;
}
int GM_CDECL gmf_getNumTriggers(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt((int)s->triggers->values.size());
    return GM_OK;
}
int GM_CDECL gmf_getWrappedStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(step, 0, 0.0f);
    a_thread->PushInt(WrapStep(step, s->EffectiveLen()));
    return GM_OK;
}
int GM_CDECL gmf_gotoStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    if (a_thread->GetNumParams() < 1 || a_thread->GetNumParams() > 2) return GM_EXCEPTION;
    GM_FLOAT_OR_INT_PARAM(step, 0, 0.0f);
    const int integerStep = (int)step;
    bool wrap = a_thread->GetNumParams() == 1 || a_thread->Param(1).m_value.m_int != 0;
    s->currentPattern = 0;
    s->currentStep = wrap ? (s->numStepsPerPattern > 0
        ? WrapStep(integerStep, s->numStepsPerPattern) : std::max(0, integerStep))
        : integerStep;
    return GM_OK;
}
int GM_CDECL gmf_getCurrentStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->currentStep);
    return GM_OK;
}
int GM_CDECL gmf_getCurrentStep16(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->currentStep / 2);
    return GM_OK;
}
int GM_CDECL gmf_getCurrentPattern(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushInt(s->currentPattern);
    return GM_OK;
}
int GM_CDECL gmf_getMSTillNextStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    a_thread->PushFloat(RetailFselMaxZero(s->msTillNextStep));
    return GM_OK;
}
int GM_CDECL gmf_getMSTillNextStepAccurate(gmThread* a_thread) { return gmf_getMSTillNextStep(a_thread); }
int GM_CDECL gmf_getMSTillNextStep16(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    const float remaining = std::max(0.0f, s->msTillNextStep);
    a_thread->PushFloat((s->currentStep % 2 == 0) ? remaining * 2.0f : remaining);
    return GM_OK;
}
int GM_CDECL gmf_getMSTillNextNoteStep(gmThread* a_thread) {
    if (!ThisSequencer(a_thread)) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1);
    // Retail calls its next-position helper but returns a constant zero.
    a_thread->PushFloat(0.0f);
    return GM_OK;
}
int GM_CDECL gmf_getAllTriggers(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    auto* ref = new SequencerTriggerListRefData();
    ref->list = s->triggers;
    if (!ref->list->values.empty())
        ref->currentSerial = ref->list->values.front().serial;
    a_thread->PushNewUser(ref, g_sequencerTriggerListType);
    return GM_OK;
}
int GM_CDECL gmf_getNextNoteStep(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_INT_PARAM(noteType, 0, 0);
    a_thread->PushInt(NextNotePosition(*s, noteType).step);
    return GM_OK;
}
int GM_CDECL gmf_getNextNotePattern(gmThread* a_thread) {
    SequencerData* s = ThisSequencer(a_thread); if (!s) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_INT_PARAM(noteType, 0, 0);
    a_thread->PushInt(NextNotePosition(*s, noteType).pattern);
    return GM_OK;
}
int GM_CDECL gmf_sequencerTest(gmThread* a_thread) {
    if (!ThisSequencer(a_thread)) return GM_EXCEPTION;
    return GM_OK; // retail helper FUN_0016d9c8 is empty
}

gmFunctionEntry s_sequencerLib[] = {
    {"getObjectID", gmf_getSequencerObjectID, nullptr},
    {"getNumStepsPerPattern", gmf_getNumStepsPerPattern, nullptr},
    {"setNumStepsPerPattern", gmf_setNumStepsPerPattern, nullptr},
    {"setVolume", gmf_setVolume, nullptr},
    {"setPan", gmf_setPan, nullptr},
    {"setBPM", gmf_setBPM, nullptr},
    {"getBPM", gmf_getBPM, nullptr},
    {"setLoopLen", gmf_setLoopLen, nullptr},
    {"setCurrentStep", gmf_setCurrentStep, nullptr},
    {"restart", gmf_restart, nullptr},
    {"start", gmf_start, nullptr},
    {"stop", gmf_stop, nullptr},
    {"isPlaying", gmf_isPlaying, nullptr},
    {"getNumStepsPerNote", gmf_getNumStepsPerNote, nullptr},
    {"getNoteTime", gmf_getNoteTime, nullptr},
    {"getMSPerStep", gmf_getMSPerStep, nullptr},
    {"setTrigger", gmf_setTrigger, nullptr},
    {"setTrigger16", gmf_setTrigger16, nullptr},
    {"setTriggerOnNext", gmf_setTriggerOnNext, nullptr},
    {"moveTriggerToFront", gmf_moveTriggerToFront, nullptr},
    {"clearTriggers", gmf_clearTriggers, nullptr},
    {"getNumTriggers", gmf_getNumTriggers, nullptr},
    {"getWrappedStep", gmf_getWrappedStep, nullptr},
    {"gotoStep", gmf_gotoStep, nullptr},
    {"getCurrentStep", gmf_getCurrentStep, nullptr},
    {"getCurrentStep16", gmf_getCurrentStep16, nullptr},
    {"getCurrentPattern", gmf_getCurrentPattern, nullptr},
    {"getMSTillNextStep", gmf_getMSTillNextStep, nullptr},
    {"getMSTillNextStepAccurate", gmf_getMSTillNextStepAccurate, nullptr},
    {"getMSTillNextStep16", gmf_getMSTillNextStep16, nullptr},
    {"getMSTillNextNoteStep", gmf_getMSTillNextNoteStep, nullptr},
    {"getAllTriggers", gmf_getAllTriggers, nullptr},
    {"getNextNoteStep", gmf_getNextNoteStep, nullptr},
    {"getNextNotePattern", gmf_getNextNotePattern, nullptr},
    {"test", gmf_sequencerTest, nullptr},
};

void GM_CDECL SequencerGCDestruct(gmMachine* a_machine, gmUserObject* a_object) {
    SequencerData* data = (SequencerData*)a_object->m_user;
    data->triggers->ownerAlive = false;
    // The native destructor clears the trigger list before removing the
    // sequencer from its manager. An iterator may still hold this list here.
    data->triggers->values.clear();
    auto& paused = PausedSequencerSerials();
    paused.erase(std::remove(paused.begin(), paused.end(), data->serial), paused.end());
    auto& all = AllSequencers();
    for (auto it = all.begin(); it != all.end(); ++it) {
        if (*it == data) { all.erase(it); break; }
    }
    delete data;
}


int GM_CDECL gmf_SEQUENCER_GetAllSequencers(gmThread* a_thread) {
    auto* it = new SequencerListRefData();
    it->currentSerial = FirstSequencerSerialAfter(0);
    a_thread->PushNewUser(it, g_sequencerListRefType);
    return GM_OK;
}
int GM_CDECL gmf_SEQUENCER_PauseAllSequencers(gmThread* a_thread) {
    for (SequencerData* sequencer : AllSequencers()) {
        if (!sequencer || !sequencer->isPlaying) continue;
        sequencer->isPlaying = false;
        PausedSequencerSerials().push_back(sequencer->serial);
    }
    return GM_OK;
}
int GM_CDECL gmf_SEQUENCER_UnpauseAllSequencers(gmThread* a_thread) {
    for (uint64_t serial : PausedSequencerSerials()) {
        SequencerData* sequencer = FindSequencerBySerial(serial);
        if (sequencer) sequencer->isPlaying = true;
    }
    PausedSequencerSerials().clear();
    return GM_OK;
}
int GM_CDECL gmf_SEQUENCER_OnNoteCollect(gmThread* a_thread) {
    (void)a_thread;
    return GM_OK;
}
int GM_CDECL gmf_SEQUENCER_SetMasterPulse(gmThread* a_thread) {
    (void)a_thread; // retail helper FUN_0016b880 is empty
    return GM_OK;
}

// ---------------------------------------------------------------------
// SEQUENCERACTION -- retail native userdata with a dynamic property table.
// Retail has three own type-library methods (setTable, tagForRemoval,
// isTaggedForRemoval) plus two inherited registrations, and its GM object
// receiver supports arbitrary script fields such as execute and parent.
// ---------------------------------------------------------------------

SequencerActionData* ThisAction(gmThread* a_thread) {
    auto* handle = static_cast<SequencerActionHandle*>(
        a_thread->ThisUserCheckType(g_sequencerActionType));
    return handle ? handle->data.get() : nullptr;
}

void GM_CDECL SequencerActionGetDot(gmThread* a_thread, gmVariable* a_operands) {
    auto* object = static_cast<gmUserObject*>(
        a_thread->GetMachine()->GetObject(a_operands[0].m_value.m_ref));
    auto* action = ActionData(object);
    gmTableObject* table = action && action->boundTable.m_type == GM_TABLE
        ? static_cast<gmTableObject*>(a_thread->GetMachine()->GetObject(
            action->boundTable.m_value.m_ref)) : nullptr;
    a_operands[0] = table ? table->Get(a_operands[1]) : gmVariable::s_null;
}

void GM_CDECL SequencerActionSetDot(gmThread* a_thread, gmVariable* a_operands) {
    auto* object = static_cast<gmUserObject*>(
        a_thread->GetMachine()->GetObject(a_operands[0].m_value.m_ref));
    auto* action = ActionData(object);
    gmTableObject* table = action && action->boundTable.m_type == GM_TABLE
        ? static_cast<gmTableObject*>(a_thread->GetMachine()->GetObject(
            action->boundTable.m_value.m_ref)) : nullptr;
    if (table) {
        table->Set(a_thread->GetMachine(), a_operands[2], a_operands[1]);
    }
}

int GM_CDECL gmf_action_setTable(gmThread* a_thread) {
    SequencerActionData* action = ThisAction(a_thread);
    if (!action) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1);
    action->boundTable = a_thread->Param(0);
    if (action->boundTable.IsReference() && a_thread->GetMachine()->IsGCRunning()) {
        gmObject* object = a_thread->GetMachine()->GetObject(
            action->boundTable.m_value.m_ref);
        if (object) a_thread->GetMachine()->GetGC()->GetNextObject(object);
    }
    return GM_OK;
}

int GM_CDECL gmf_action_tagForRemoval(gmThread* a_thread) {
    SequencerActionData* action = ThisAction(a_thread);
    if (!action) return GM_EXCEPTION;
    action->tagged = true;
    return GM_OK;
}

int GM_CDECL gmf_action_isTaggedForRemoval(gmThread* a_thread) {
    SequencerActionData* action = ThisAction(a_thread);
    a_thread->PushInt(action && action->tagged ? 1 : 0);
    return GM_OK;
}

gmFunctionEntry s_sequencerActionLib[] = {
    {"setTable", gmf_action_setTable, nullptr},
    {"tagForRemoval", gmf_action_tagForRemoval, nullptr},
    {"isTaggedForRemoval", gmf_action_isTaggedForRemoval, nullptr},
};

void GM_CDECL SequencerActionGCDestruct(gmMachine*, gmUserObject* a_object) {
    delete static_cast<SequencerActionHandle*>(a_object->m_user);
}

#if GM_USE_INCGC
bool GM_CDECL SequencerActionGCTrace(gmMachine* a_machine, gmUserObject* a_object,
                                    gmGarbageCollector* a_gc,
                                    const int, int& a_workDone) {
    auto* action = ActionData(a_object);
    if (action && action->boundTable.IsReference()) {
        gmObject* object = a_machine->GetObject(action->boundTable.m_value.m_ref);
        if (object) {
            a_gc->GetNextObject(object);
            ++a_workDone;
        }
    }
    ++a_workDone;
    return true;
}
#else
void GM_CDECL SequencerActionGCMark(gmMachine* a_machine, gmUserObject* a_object,
                                   gmuint32 a_mark) {
    auto* action = ActionData(a_object);
    auto mark = [a_machine, a_mark](gmObject* object) {
        if (object && object->NeedsMark(a_mark)) object->Mark(a_machine, a_mark);
    };
    if (action) {
        if (action->boundTable.IsReference())
            mark(a_machine->GetObject(action->boundTable.m_value.m_ref));
    }
}
#endif

int GM_CDECL gmf_SEQUENCERACTION(gmThread* a_thread) {
    const int numParams = a_thread->GetNumParams();
    if (numParams < 0 || numParams > 1) return GM_EXCEPTION;
    gmMachine* machine = a_thread->GetMachine();
    auto* handle = new SequencerActionHandle{std::make_shared<SequencerActionData>()};
    auto* action = handle->data.get();
    const bool gcWasEnabled = machine->IsGCEnabled();
    machine->EnableGC(false);
    if (numParams == 1) {
        action->boundTable = a_thread->Param(0);
    } else {
        action->boundTable = gmVariable(machine->AllocTableObject());
    }
    a_thread->PushNewUser(handle, g_sequencerActionType);
    machine->EnableGC(gcWasEnabled);
    return GM_OK;
}

gmVariable CreateSequencerTriggerHandle(gmMachine& a_machine, int a_pattern,
                                        int a_step, bool a_looped,
                                        const gmVariable& a_action) {
    // Native trigger construction consumes an ID from the same counter as
    // sequencer construction, even though the trigger has no ID getter.
    AllocateRetailObjectId();
    auto* data = new SequencerTriggerHandle();
    data->pattern = a_pattern;
    data->step = a_step;
    data->looped = a_looped;
    data->action = a_action;
    data->machine = &a_machine;
    gmVariable result(a_machine.AllocUserObject(data, g_sequencerTriggerType));
    ShadeReference(a_machine, data->action);
    return result;
}

gmTableObject* SequenceTable(gmMachine& a_machine, const gmVariable& a_value) {
    return a_value.m_type == GM_TABLE
        ? (gmTableObject*)a_machine.GetObject(a_value.m_value.m_ref) : nullptr;
}

int GM_CDECL gmf_SEQUENCE_FromTable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    gmMachine& m = *a_thread->GetMachine();
    gmTableObject* source = SequenceTable(m, a_thread->Param(0));
    gmTableObject* dest = SequenceTable(m, a_thread->Param(1));
    if (!source || !dest || source->Count() < 1) {
        a_thread->PushNull();
        return GM_OK;
    }
    int decodedSteps = 0;
    for (int word = 0; word < 16; ++word) {
        gmVariable packed = source->Get(word);
        if (packed.m_type != GM_INT) continue;
        const unsigned bits = (unsigned)packed.m_value.m_int;
        for (int step = 0; step < 16; ++step)
            dest->Set(&m, decodedSteps + step,
                      gmVariable((gmint)((bits >> (step * 2)) & 3)));
        decodedSteps += 16;
    }
    dest->Set(&m, "size", gmVariable((gmint)decodedSteps));
    a_thread->Push(a_thread->Param(1));
    return GM_OK;
}

int GM_CDECL gmf_SEQUENCE_ToString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    gmMachine& m = *a_thread->GetMachine();
    gmTableObject* source = SequenceTable(m, a_thread->Param(0));
    if (!source) { a_thread->PushNull(); return GM_OK; }
    gmVariable size = source->Get(&m, "size");
    const int count = size.m_type == GM_INT
        ? std::clamp((int)size.m_value.m_int, 0, 1024) : 0;
    std::string encoded = "z";
    encoded.reserve((size_t)count + 1);
    for (int step = 0; step < count; ++step) {
        gmVariable value = source->Get(step);
        if (value.m_type != GM_INT) continue;
        int state = value.m_value.m_int;
        // The fourth byte of retail's "012\0" lookup terminates the
        // returned C string when an otherwise valid two-bit state is 3.
        if (state == 3) break;
        encoded += "012"[(state >= 0 && state <= 2) ? state : 0];
    }
    a_thread->PushString(m.AllocStringObject(encoded.c_str()));
    return GM_OK;
}
int GM_CDECL gmf_SEQUENCE_FromString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    gmMachine& m = *a_thread->GetMachine();
    gmTableObject* dest = SequenceTable(m, a_thread->Param(1));
    if (a_thread->Param(0).m_type != GM_STRING || !dest) {
        a_thread->PushNull();
        return GM_OK;
    }
    char buffer[2048];
    const char* encoded = a_thread->Param(0).AsString(&m, buffer, sizeof(buffer));
    if (!encoded || encoded[0] != 'z') {
        a_thread->PushNull();
        return GM_OK;
    }
    int step = 0;
    for (const char* c = encoded + 1; *c; ++c, ++step)
        dest->Set(&m, step, gmVariable((gmint)((signed char)*c - '0')));
    dest->Set(&m, "size", gmVariable((gmint)step));
    a_thread->Push(a_thread->Param(1));
    return GM_OK;
}
int GM_CDECL gmf_SEQUENCE_ToTable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    gmMachine& m = *a_thread->GetMachine();
    gmTableObject* source = SequenceTable(m, a_thread->Param(0));
    gmTableObject* dest = SequenceTable(m, a_thread->Param(1));
    if (!source || !dest) { a_thread->PushNull(); return GM_OK; }
    gmVariable size = source->Get(&m, "size");
    const int count = size.m_type == GM_INT
        ? std::clamp((int)size.m_value.m_int, 0, 512) : 0;
    std::vector<unsigned> states;
    states.reserve((size_t)count);
    for (int step = 0; step < count; ++step) {
        gmVariable value = source->Get(step);
        if (value.m_type != GM_INT) continue;
        const int state = value.m_value.m_int;
        states.push_back((unsigned)((state >= 0 && state <= 3) ? state : 0));
    }
    for (size_t word = 0; word < states.size() / 16; ++word) {
        unsigned bits = 0;
        for (size_t step = 0; step < 16; ++step)
            bits |= states[word * 16 + step] << (step * 2);
        dest->Set(&m, (int)word, gmVariable((gmint)bits));
    }
    a_thread->Push(a_thread->Param(1));
    return GM_OK;
}

#if GM_USE_INCGC
void TraceTriggerList(gmMachine* machine, gmGarbageCollector* gc,
                      const std::shared_ptr<SequencerTriggerList>& list,
                      int& work) {
    if (!list) return;
    auto trace = [&](const std::vector<SequencerTrigger>& triggers) {
        for (const auto& trigger : triggers) {
            if (!trigger.handle.IsReference()) continue;
            if (gmObject* object = machine->GetObject(trigger.handle.m_value.m_ref)) {
                gc->GetNextObject(object);
                ++work;
            }
        }
    };
    trace(list->values);
    trace(list->retired);
}

bool GM_CDECL SequencerGCTrace(gmMachine* machine, gmUserObject* object,
                               gmGarbageCollector* gc, int, int& work) {
    auto* data = static_cast<SequencerData*>(object->m_user);
    if (data) TraceTriggerList(machine, gc, data->triggers, work);
    return true;
}

bool GM_CDECL TriggerListRefGCTrace(gmMachine* machine, gmUserObject* object,
                                    gmGarbageCollector* gc, int, int& work) {
    auto* data = static_cast<SequencerTriggerListRefData*>(object->m_user);
    if (data) TraceTriggerList(machine, gc, data->list, work);
    return true;
}

bool GM_CDECL SequencerTriggerGCTrace(gmMachine* machine, gmUserObject* object,
                                      gmGarbageCollector* gc, int, int& work) {
    auto* data = static_cast<SequencerTriggerHandle*>(object->m_user);
    if (data && data->action.IsReference()) {
        if (gmObject* action = machine->GetObject(data->action.m_value.m_ref)) {
            gc->GetNextObject(action);
            ++work;
        }
    }
    return true;
}
#else
void MarkTriggerList(gmMachine* machine, gmuint32 mark,
                     const std::shared_ptr<SequencerTriggerList>& list) {
    if (!list) return;
    auto trace = [&](const std::vector<SequencerTrigger>& triggers) {
        for (const auto& trigger : triggers) {
            if (!trigger.handle.IsReference()) continue;
            gmObject* object = machine->GetObject(trigger.handle.m_value.m_ref);
            if (object && object->NeedsMark(mark)) object->Mark(machine, mark);
        }
    };
    trace(list->values);
    trace(list->retired);
}
void GM_CDECL SequencerGCMark(gmMachine* machine, gmUserObject* object, gmuint32 mark) {
    auto* data = static_cast<SequencerData*>(object->m_user);
    if (data) MarkTriggerList(machine, mark, data->triggers);
}
void GM_CDECL TriggerListRefGCMark(gmMachine* machine, gmUserObject* object, gmuint32 mark) {
    auto* data = static_cast<SequencerTriggerListRefData*>(object->m_user);
    if (data) MarkTriggerList(machine, mark, data->list);
}
void GM_CDECL SequencerTriggerGCMark(gmMachine* machine, gmUserObject* object, gmuint32 mark) {
    auto* data = static_cast<SequencerTriggerHandle*>(object->m_user);
    if (data && data->action.IsReference()) {
        gmObject* action = machine->GetObject(data->action.m_value.m_ref);
        if (action && action->NeedsMark(mark)) action->Mark(machine, mark);
    }
}
#endif

} // namespace

void RegisterSequencerBindings(gmMachine& a_machine) {
    g_sequencerType = a_machine.CreateUserType("SEQUENCER");
    g_sequencerListRefType = a_machine.CreateUserType("SEQUENCERLISTREFCONTAINER");
    g_sequencerActionType = a_machine.CreateUserType("SEQUENCERACTION");
    g_sequencerTriggerType = a_machine.CreateUserType("SEQUENCERTRIGGER");
    g_sequencerTriggerListType = a_machine.CreateUserType("SEQUENCERTRIGGERLISTREFCONTAINER");
    a_machine.RegisterTypeLibrary(g_sequencerType, s_sequencerLib,
                                   sizeof(s_sequencerLib) / sizeof(s_sequencerLib[0]));
#if GM_USE_INCGC
    a_machine.RegisterUserCallbacks(g_sequencerType, SequencerGCTrace, SequencerGCDestruct, nullptr);
#else
    a_machine.RegisterUserCallbacks(g_sequencerType, SequencerGCMark, SequencerGCDestruct, nullptr);
#endif
    a_machine.RegisterTypeLibrary(g_sequencerActionType, s_sequencerActionLib,
        sizeof(s_sequencerActionLib) / sizeof(s_sequencerActionLib[0]));
#if GM_USE_INCGC
    a_machine.RegisterUserCallbacks(g_sequencerActionType, SequencerActionGCTrace,
        SequencerActionGCDestruct, nullptr);
#else
    a_machine.RegisterUserCallbacks(g_sequencerActionType, SequencerActionGCMark,
        SequencerActionGCDestruct, nullptr);
#endif
    a_machine.RegisterTypeOperator(g_sequencerActionType, O_GETDOT, nullptr,
        SequencerActionGetDot);
    a_machine.RegisterTypeOperator(g_sequencerActionType, O_SETDOT, nullptr,
        SequencerActionSetDot);
    a_machine.RegisterTypeLibrary(g_sequencerTriggerType, s_sequencerTriggerLib,
        sizeof(s_sequencerTriggerLib) / sizeof(s_sequencerTriggerLib[0]));
#if GM_USE_INCGC
    a_machine.RegisterUserCallbacks(g_sequencerTriggerType, SequencerTriggerGCTrace,
        SequencerTriggerGCDestruct, nullptr);
#else
    a_machine.RegisterUserCallbacks(g_sequencerTriggerType, SequencerTriggerGCMark,
        SequencerTriggerGCDestruct, nullptr);
#endif
    a_machine.RegisterTypeLibrary(g_sequencerTriggerListType, s_sequencerTriggerListLib,
        sizeof(s_sequencerTriggerListLib) / sizeof(s_sequencerTriggerListLib[0]));
#if GM_USE_INCGC
    a_machine.RegisterUserCallbacks(g_sequencerTriggerListType, TriggerListRefGCTrace,
        TriggerListRefGCDestruct, nullptr);
#else
    a_machine.RegisterUserCallbacks(g_sequencerTriggerListType, TriggerListRefGCMark,
        TriggerListRefGCDestruct, nullptr);
#endif
    a_machine.RegisterTypeLibrary(g_sequencerListRefType, s_sequencerListRefLib,
        sizeof(s_sequencerListRefLib) / sizeof(s_sequencerListRefLib[0]));
    a_machine.RegisterUserCallbacks(g_sequencerListRefType, nullptr,
        SequencerListRefGCDestruct, nullptr);
    a_machine.RegisterLibraryFunction("SEQUENCER", gmf_SEQUENCER);

    a_machine.RegisterLibraryFunction("SEQUENCER_GetAllSequencers", gmf_SEQUENCER_GetAllSequencers);
    a_machine.RegisterLibraryFunction("SEQUENCER_PauseAllSequencers", gmf_SEQUENCER_PauseAllSequencers);
    a_machine.RegisterLibraryFunction("SEQUENCER_UnpauseAllSequencers", gmf_SEQUENCER_UnpauseAllSequencers);
    a_machine.RegisterLibraryFunction("SEQUENCER_OnNoteCollect", gmf_SEQUENCER_OnNoteCollect);
    a_machine.RegisterLibraryFunction("SEQUENCER_SetMasterPulse", gmf_SEQUENCER_SetMasterPulse);
    a_machine.RegisterLibraryFunction("SEQUENCE_FromTable", gmf_SEQUENCE_FromTable);
    a_machine.RegisterLibraryFunction("SEQUENCE_ToString", gmf_SEQUENCE_ToString);
    a_machine.RegisterLibraryFunction("SEQUENCE_FromString", gmf_SEQUENCE_FromString);
    a_machine.RegisterLibraryFunction("SEQUENCE_ToTable", gmf_SEQUENCE_ToTable);

    a_machine.RegisterLibraryFunction("SEQUENCERACTION", gmf_SEQUENCERACTION);
}

void ResetSequencerStepTimers() {
    for (SequencerData* sequencer : AllSequencers()) {
        if (sequencer) sequencer->msTillNextStep = 0.0f;
    }
}

void UpdateAllSequencers(gmMachine& a_machine, float a_deltaMs) {
    static const bool s_traceSteps =
        std::getenv("GE3_TRACE_SEQUENCER_STEPS") != nullptr;
    // Retail walks its live intrusive list and reads the next node after each
    // sequencer update. Trigger callbacks execute arbitrary GM code, which can
    // construct another sequencer and grow this vector. Index the registry
    // afresh each iteration so a vector reallocation cannot invalidate the
    // active traversal; the growing bound also lets a callback-added
    // sequencer participate in this frame, as a node appended before retail's
    // list sentinel does.
    for (size_t sequencerIndex = 0; sequencerIndex < AllSequencers().size(); ++sequencerIndex) {
        SequencerData* s = AllSequencers()[sequencerIndex];
        if (!s) continue;
        auto& triggers = s->triggers->values;
        for (size_t i = 0; i < triggers.size(); ) {
            if (!IsActionTagged(a_machine, triggers[i].action)) {
                ++i;
                continue;
            }
            triggers.erase(triggers.begin() + i);
        }
        float msPerStep = s->MsPerStep();
        s->msTillNextStep -= a_deltaMs;
        if (s->msTillNextStep <= 0.0f) {
            s->msTillNextStep += msPerStep;
            if (s->msTillNextStep < 0.0f) s->msTillNextStep = msPerStep;
            if (!s->isPlaying) continue;
            ++s->currentStep;
            if (s->currentStep < 0) continue;
            if (s->numStepsPerPattern > 0 && s->currentStep >= s->numStepsPerPattern) {
                s->currentStep = 0;
                ++s->currentPattern;
                if (s->currentPattern >= s->loopLen) s->currentPattern = 0;
            }
            if (s_traceSteps) {
                std::fprintf(stderr,
                    "[sequencer-step] serial=%llu pattern=%d step=%d bpm=%d triggers=%zu\n",
                    static_cast<unsigned long long>(s->serial), s->currentPattern,
                    s->currentStep, s->bpm, s->triggers ? s->triggers->values.size() : 0);
            }

            struct DueAction { gmVariable action; bool restart; };
            std::vector<DueAction> dueActions;
            gmTableObject* dueRoot = nullptr;
            for (size_t i = 0; i < triggers.size(); ) {
                SequencerTrigger& t = triggers[i];
                if (t.pattern == s->currentPattern && t.step == s->currentStep) {
                    if (t.restartAction || !IsActionTagged(a_machine, t.action)) {
                        if (!t.restartAction) {
                            if (!dueRoot) {
                                dueRoot = a_machine.AllocTableObject();
                                RootGmVariable(a_machine, gmVariable(dueRoot));
                            }
                            dueRoot->Set(&a_machine, (int)dueActions.size(), t.action);
                        }
                        dueActions.push_back({t.action, t.restartAction});
                    }
                    if (!t.looped) {
                        triggers.erase(triggers.begin() + i);
                        continue;
                    }
                }
                ++i;
            }
            for (const DueAction& due : dueActions) {
                if (due.restart) {
                    s->currentPattern = 0;
                    s->currentStep = -1;
                    s->isPlaying = true;
                } else {
                    FireTrigger(a_machine, due.action);
                }
            }
            if (dueRoot) UnrootGmVariable(a_machine, gmVariable(dueRoot));
        }
    }
}

gmVariable CreateSequencerInstance(gmMachine& a_machine, int a_initialBpm) {
    SequencerData* data = new SequencerData();
    data->objectId = static_cast<int32_t>(AllocateRetailObjectId());
    data->bpm = a_initialBpm;
    data->msPerStep = data->CalculateMsPerStep();
    data->triggers->machine = &a_machine;
    gmUserObject* obj = a_machine.AllocUserObject(data, g_sequencerType);
    data->handle = gmVariable(obj);
    data->serial = g_nextSequencerSerial++;
    AllSequencers().push_back(data);
    return data->handle;
}

float GetMainSequencerMsPerStep(gmMachine& a_machine) {
    gmTableObject* globals = a_machine.GetGlobals();
    if (!globals) return 0.0f;
    const gmVariable sequencer = globals->Get(&a_machine, "MainSequencer");
    if (sequencer.m_type != g_sequencerType) return 0.0f;
    gmObject* object = a_machine.GetObject(sequencer.m_value.m_ref);
    gmUserObject* user = object ? static_cast<gmUserObject*>(object) : nullptr;
    if (!user || user->m_userType != g_sequencerType || !user->m_user) return 0.0f;
    return static_cast<SequencerData*>(user->m_user)->MsPerStep();
}

void StopMainSequencerForProcessListReset(gmMachine& a_machine) {
    gmTableObject* globals = a_machine.GetGlobals();
    if (!globals) return;
    const gmVariable sequencer = globals->Get(&a_machine, "MainSequencer");
    if (sequencer.m_type != g_sequencerType) return;
    gmObject* object = a_machine.GetObject(sequencer.m_value.m_ref);
    auto* user = object ? static_cast<gmUserObject*>(object) : nullptr;
    if (!user || user->m_userType != g_sequencerType || !user->m_user) return;
    static_cast<SequencerData*>(user->m_user)->isPlaying = false;
}
