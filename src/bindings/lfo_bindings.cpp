#include "gmThread.h"
#include "lfo_bindings.h"
#include "../core/engine_context.h"
#include <algorithm>

namespace {

gmType g_triangleLfoType = -1;

struct TriangleLfoData {
    // Retail stores 2 / rate here; the effective rate is cycles per ms.
    float rateScalar = 0.001f;
    float rangeMin = 0.0f;     // setRange()
    float rangeMax = 1.0f;
    float contourX = 0.5f;
    float contourY = 0.5f;
    float phase01 = 0.0f;      // 0..1 through the current cycle
    float direction = 1.0f;
    float value = 0.0f;        // getValue()
};

TriangleLfoData* ThisTriangleLfo(gmThread* a_thread) {
    return (TriangleLfoData*)a_thread->ThisUserCheckType(g_triangleLfoType);
}

void RecomputeValue(TriangleLfoData* p) {
    float shaped;
    if (p->phase01 < p->contourX) {
        shaped = (p->phase01 / p->contourX) * p->contourY;
    } else {
        shaped = ((p->phase01 - p->contourX) / (1.0f - p->contourX)) *
            (1.0f - p->contourY) + p->contourY;
    }
    p->value = p->rangeMin + (p->rangeMax - p->rangeMin) * shaped;
}

int GM_CDECL gmf_TRIANGLELFO(gmThread* a_thread) {
    TriangleLfoData* data = new TriangleLfoData();
    RecomputeValue(data);
    a_thread->PushNewUser(data, g_triangleLfoType);
    return GM_OK;
}

int GM_CDECL gmf_setRate(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(v, 0, 1000.0f);
    p->rateScalar = v > 0.0f ? 2.0f / v : 2.0f;
    return GM_OK;
}

int GM_CDECL gmf_getRate(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    a_thread->PushFloat(1.0f / (p->rateScalar * 2.0f));
    return GM_OK;
}

int GM_CDECL gmf_setRange(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(2);
    GM_FLOAT_OR_INT_PARAM(a, 0, 0.0f);
    GM_FLOAT_OR_INT_PARAM(b, 1, 1.0f);
    p->rangeMin = a;
    p->rangeMax = b;
    RecomputeValue(p);
    return GM_OK;
}

int GM_CDECL gmf_setPhase(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(v, 0, 0.0f);
    p->phase01 = std::max(0.0f, std::min(1.0f, v));
    RecomputeValue(p);
    return GM_OK;
}

int GM_CDECL gmf_setRandomPhase(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    p->phase01 = GetEngineContext().gameSystem.NextRandom01();
    RecomputeValue(p);
    return GM_OK;
}

int GM_CDECL gmf_setContour(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(2);
    GM_FLOAT_OR_INT_PARAM(x, 0, 0.5f);
    GM_FLOAT_OR_INT_PARAM(y, 1, 0.5f);
    // Retail rejects the two singular endpoints but passes other values on.
    if (x == 0.0f || x == 1.0f) return GM_EXCEPTION;
    p->contourX = x;
    p->contourY = y;
    RecomputeValue(p);
    return GM_OK;
}


int GM_CDECL gmf_update(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    GM_CHECK_NUM_PARAMS(1); GM_FLOAT_OR_INT_PARAM(deltaMs, 0, 0.0f);
    float step = deltaMs * p->rateScalar;
    if (!(step > 0.0f)) step = 0.0f;
    else if (step > 1.0f) step = 1.0f;
    p->phase01 += p->direction * step;
    if (p->phase01 > 1.0f) {
        p->phase01 = 2.0f - p->phase01;
        p->direction = -1.0f;
    } else if (p->phase01 < 0.0f) {
        p->phase01 = -p->phase01;
        p->direction = 1.0f;
    }
    RecomputeValue(p);
    return GM_OK;
}

int GM_CDECL gmf_getValue(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    a_thread->PushFloat(p->value);
    return GM_OK;
}

int GM_CDECL gmf_reset(gmThread* a_thread) {
    TriangleLfoData* p = ThisTriangleLfo(a_thread); if (!p) return GM_EXCEPTION;
    p->phase01 = 0.0f;
    p->direction = 1.0f;
    RecomputeValue(p);
    return GM_OK;
}

gmFunctionEntry s_triangleLfoLib[] = {
    {"setRate", gmf_setRate, nullptr},
    {"getRate", gmf_getRate, nullptr},
    {"setRange", gmf_setRange, nullptr},
    {"setPhase", gmf_setPhase, nullptr},
    {"setRandomPhase", gmf_setRandomPhase, nullptr},
    {"setContour", gmf_setContour, nullptr},
    {"update", gmf_update, nullptr},
    {"getValue", gmf_getValue, nullptr},
    {"reset", gmf_reset, nullptr},
};

void GM_CDECL TriangleLfoGCDestruct(gmMachine* a_machine, gmUserObject* a_object) {
    delete (TriangleLfoData*)a_object->m_user;
}

} // namespace

void RegisterLfoBindings(gmMachine& a_machine) {
    g_triangleLfoType = a_machine.CreateUserType("TRIANGLELFO");
    a_machine.RegisterTypeLibrary(g_triangleLfoType, s_triangleLfoLib,
                                   sizeof(s_triangleLfoLib) / sizeof(s_triangleLfoLib[0]));
    a_machine.RegisterUserCallbacks(g_triangleLfoType, nullptr, TriangleLfoGCDestruct, nullptr);
    a_machine.RegisterLibraryFunction("TRIANGLELFO", gmf_TRIANGLELFO);
}
