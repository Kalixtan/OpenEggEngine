#include "gmThread.h"
#include "videohelper_bindings.h"
#include "shape_bindings.h"
#include "vector2d_bindings.h"
#include "gmTableObject.h"
#include "../ported_native/ground_math.h"
#include "../core/retail_math.h"
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>


namespace {

// Retail shape-mode values verified against VMSHAPE.endShape at 0x7ba38 and
// its primitive table at 0x3a1384. See shape_bindings.cpp for the full map.
constexpr int kShapeTypeTriangleFan = 6;
constexpr int kShapeTypeTriangles = 4;
constexpr int kShapeTypeTriangleStrip = 5;
constexpr int kShapeTypeLineStrip = 2;

void RetailRoundedRectOutlinePoint(float angle, float x, float y,
                                   float halfWidth, float halfHeight,
                                   float curve, float& outX, float& outY) {
    const float rawCos = GroundRenderMath::RetailGroundSinCos(angle, true);
    const float powCos = GroundRenderMath::RetailPlayerPow(std::fabs(rawCos), curve);
    const float rawSin = GroundRenderMath::RetailGroundSinCos(angle, false);
    const float powSin = GroundRenderMath::RetailPlayerPow(std::fabs(rawSin), curve);
    const float signedCos = rawCos < 0.0f ? -powCos : powCos;
    const float signedSin = rawSin < 0.0f ? -powSin : powSin;
    outX = static_cast<float>(static_cast<double>(signedCos) * halfWidth + x);
    outY = static_cast<float>(static_cast<double>(signedSin) * halfHeight + y);
}

// Both the builder and its returned shape retain two floats per vertex.
constexpr int kShapeVertexBudget = 64 * 1024 * 1024 / (4 * sizeof(float));

int RetailIntArgument(gmThread* a_thread, int index) {
    const gmVariable& value = a_thread->Param(index);
    if (value.m_type == GM_FLOAT)
        return RetailMath::Fctiwz(value.m_value.m_float);
    return value.m_value.m_int;
}

float RetailRoundedRectFloatArg(gmThread* a_thread, int index) {
    const gmVariable& value = a_thread->Param(index);
    if (value.m_type == GM_FLOAT) return value.m_value.m_float;
    return static_cast<float>(value.m_value.m_int);
}

int RoundedRectArgs(gmThread* a_thread, int& base, gmUserObject*& existing) {
    gmMachine& machine = *a_thread->GetMachine();
    existing = GM_NUM_PARAMS > 0
        ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    // Retail's native wrapper always reserves argument 0 for the optional
    // shape cache, including when it is null; geometry starts at argument 1.
    base = 1;
    // x, y, z, width, height, curve; quality is optional and defaults to 61.
    return GM_NUM_PARAMS >= base + 6 ? GM_OK : GM_EXCEPTION;
}

int GM_CDECL gmf_VIDEOHELPER_DrawRoundedRectCentered(gmThread* a_thread) {
    int base = 0;
    gmUserObject* existing = nullptr;
    if (RoundedRectArgs(a_thread, base, existing) != GM_OK) return GM_EXCEPTION;

    // Native wrapper reads a float only for GM_FLOAT; other tags use the raw
    // integer payload. This also preserves zero/null payloads instead of the
    // ParamFloatOrInt fallback.
    const float x = RetailRoundedRectFloatArg(a_thread, base + 0);
    const float y = RetailRoundedRectFloatArg(a_thread, base + 1);
    const float z = RetailRoundedRectFloatArg(a_thread, base + 2);
    const float hw = RetailRoundedRectFloatArg(a_thread, base + 3) * 0.5f;
    const float hh = RetailRoundedRectFloatArg(a_thread, base + 4) * 0.5f;
    const float curve = RetailRoundedRectFloatArg(a_thread, base + 5);
    const int q = GM_NUM_PARAMS > base + 6
        ? RetailIntArgument(a_thread, base + 6) : 61;
    if (q >= kShapeVertexBudget) {
        GM_EXCEPTION_MSG("Rounded rectangle exceeds the vertex buffer budget");
        return GM_EXCEPTION;
    }

    constexpr float kTau = 6.2831854820251465f;
    // Retail calculates the step with fdivs, then advances the binary32
    // angle with fadds on every iteration.
    const float angleStep = kTau / static_cast<float>(q);
    std::vector<float> xy;
    xy.reserve(static_cast<size_t>(std::max(q, 0)) * 2 + 2);
    float angle = 0.0f;
    for (int i = 0; i < q; ++i) {
        float px = 0.0f, py = 0.0f;
        RetailRoundedRectOutlinePoint(angle, x, y, hw, hh, curve, px, py);
        xy.push_back(px); xy.push_back(py);
        angle += angleStep;
    }
    if (std::getenv("GE3_TRACE_ROUNDED_RECT")) {
        static unsigned int traceCount = 0;
        if (traceCount++ < 32) {
            std::fprintf(stderr,
                "[roundrect] outline q=%d count=%zu curve=%.6g half=(%.6g,%.6g) first=(%.6g,%.6g)\n",
                q, xy.size() / 2, curve, hw, hh, xy.empty() ? 0.0f : xy[0],
                xy.size() < 2 ? 0.0f : xy[1]);
        }
    }
    // The retail builder explicitly appends its initial rightmost point.
    xy.push_back(x + hw); xy.push_back(y);
    PushShapeFromVerts(a_thread, 0x102, xy.data(),
        static_cast<int>(xy.size() / 2), z, existing,
        /*preserve existing primitive*/ existing != nullptr,
        /*push the shape return value*/ true);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledHalfRoundedRectCentered(gmThread* a_thread) {
    int base = 0;
    gmUserObject* existing = nullptr;
    if (RoundedRectArgs(a_thread, base, existing) != GM_OK) return GM_EXCEPTION;
    const float x = RetailRoundedRectFloatArg(a_thread, base);
    const float y = RetailRoundedRectFloatArg(a_thread, base + 1);
    const float z = RetailRoundedRectFloatArg(a_thread, base + 2);
    const float w = RetailRoundedRectFloatArg(a_thread, base + 3);
    const float h = RetailRoundedRectFloatArg(a_thread, base + 4);
    const float curve = RetailRoundedRectFloatArg(a_thread, base + 5);
    const int q = GM_NUM_PARAMS > base + 6 ? RetailIntArgument(a_thread, base + 6) : 61;
    if (q >= kShapeVertexBudget) return GM_EXCEPTION;

    const float hw = w * 0.5f, hh = h * 0.5f;
    const bool heightIsShorter = h < w;
    const float radius = heightIsShorter ? hh : hw;
    const float offsetX = heightIsShorter ? hw - hh : 0.0f;
    const float offsetY = heightIsShorter ? 0.0f : hh - hw;
    const int pairs = q > 0 ? q / 4 + (q % 4 != 0) : 0;
    std::vector<float> xy;
    xy.reserve(4 + static_cast<size_t>(pairs) * 4);
    xy.insert(xy.end(), {x + hw, y + hh, x + hw, y - hh});
    constexpr float kTau = 6.2831854820251465f;
    float angle = 1.5707963705062866f;
    const float step = q > 0 ? kTau / static_cast<float>(q) : 0.0f;
    for (int i = 0; i < pairs; ++i, angle += step) {
        const float rawCos = GroundRenderMath::RetailGroundSinCos(angle, true);
        const float rawSin = GroundRenderMath::RetailGroundSinCos(angle, false);
        const float cosPow = GroundRenderMath::RetailPlayerPow(std::fabs(rawCos), curve);
        const float sinPow = GroundRenderMath::RetailPlayerPow(std::fabs(rawSin), curve);
        const float dx = (rawCos < 0.0f ? -cosPow : cosPow) * radius;
        const float dy = (rawSin < 0.0f ? -sinPow : sinPow) * radius;
        const float adjustedX = dx + (dx > 0.0f ? offsetX : -offsetX);
        const float adjustedY = dy + (dy > 0.0f ? offsetY : -offsetY);
        xy.insert(xy.end(), {x + adjustedX, y + adjustedY, x + adjustedX, y - adjustedY});
    }
    PushShapeFromVerts(a_thread, kShapeTypeTriangleStrip, xy.data(),
        static_cast<int>(xy.size() / 2), z, existing, false, true);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledRoundedRectCentered(gmThread* a_thread) {
    int base = 0;
    gmUserObject* existing = nullptr;
    if (RoundedRectArgs(a_thread, base, existing) != GM_OK) return GM_EXCEPTION;

    const float x = RetailRoundedRectFloatArg(a_thread, base + 0);
    const float y = RetailRoundedRectFloatArg(a_thread, base + 1);
    const float z = RetailRoundedRectFloatArg(a_thread, base + 2);
    const float w = RetailRoundedRectFloatArg(a_thread, base + 3);
    const float h = RetailRoundedRectFloatArg(a_thread, base + 4);
    const float hw = w * 0.5f;
    const float hh = h * 0.5f;
    const float curve = RetailRoundedRectFloatArg(a_thread, base + 5);
    const int q = GM_NUM_PARAMS > base + 6
        ? RetailIntArgument(a_thread, base + 6) : 61;
    if (q >= kShapeVertexBudget) {
        GM_EXCEPTION_MSG("Rounded rectangle exceeds the vertex buffer budget");
        return GM_EXCEPTION;
    }

    // Retail FUN_001acfa8 emits paired vertices for a triangle strip. It
    // applies the curve as the exponent of a superellipse (the same signed
    // sin/cos powers as MATH_SIN_POW/MATH_COS_POW), then offsets the shorter
    // axis to make the requested width and height. q is a full revolution;
    // only its first half is needed because each iteration emits both sides.
    const int pairs = q > 0 ? q / 2 + q % 2 : 0;
    const bool heightIsShorter = h < w;
    const float radius = heightIsShorter ? hh : hw;
    const float offsetX = heightIsShorter ? hw - hh : 0.0f;
    const float offsetY = heightIsShorter ? 0.0f : hh - hw;
    constexpr float kTau = 6.2831854820251465f;
    const float angleStep = q > 0 ? kTau / static_cast<float>(q) : 0.0f;
    std::vector<float> xy;
    xy.reserve(static_cast<size_t>(pairs) * 4);
    float angle = 0.0f;
    for (int i = 0; i < pairs; ++i, angle += angleStep) {
        const float rawCos = GroundRenderMath::RetailGroundSinCos(angle, true);
        const float rawSin = GroundRenderMath::RetailGroundSinCos(angle, false);
        const float powCos = GroundRenderMath::RetailPlayerPow(std::fabs(rawCos), curve);
        const float powSin = GroundRenderMath::RetailPlayerPow(std::fabs(rawSin), curve);
        const double signedCos = rawCos < 0.0f ? -powCos : powCos;
        const double signedSin = rawSin < 0.0f ? -powSin : powSin;
        const float dx = static_cast<float>(signedCos * radius);
        const float dy = static_cast<float>(signedSin * radius);
        const float offsetDx = static_cast<float>(static_cast<double>(dx) +
            (dx > 0.0f ? offsetX : -offsetX));
        const float offsetDy = static_cast<float>(static_cast<double>(dy) +
            (dy > 0.0f ? offsetY : -offsetY));
        const float px = static_cast<float>(static_cast<double>(offsetDx) + x);
        const float py = static_cast<float>(static_cast<double>(offsetDy) + y);
        const float mirroredY = static_cast<float>(static_cast<double>(y) - offsetDy);
        xy.push_back(px); xy.push_back(py);
        xy.push_back(px); xy.push_back(mirroredY);
    }
    if (std::getenv("GE3_TRACE_ROUNDED_RECT")) {
        static unsigned int traceCount = 0;
        if (traceCount++ < 32) {
            std::fprintf(stderr,
                "[roundrect] fill q=%d count=%zu curve=%.6g radius=%.6g half=(%.6g,%.6g) first=(%.6g,%.6g)\n",
                q, xy.size() / 2, curve, radius, hw, hh, xy.empty() ? 0.0f : xy[0],
                xy.size() < 2 ? 0.0f : xy[1]);
        }
    }
    PushShapeFromVerts(a_thread, kShapeTypeTriangleStrip, xy.data(),
        static_cast<int>(xy.size() / 2), z, existing,
        /*set the rounded-rectangle primitive*/ false,
        /*push the shape return value*/ true);
    return GM_OK;
}

void PushFilledRect(gmThread* thread, gmUserObject* existing, float x1, float y1,
                    float x2, float y2, float z) {
    const float xy[] = {x1, y1, x2, y1, x2, y2, x1, y1, x2, y2, x1, y2};
    PushShapeFromVerts(thread, kShapeTypeTriangles, xy, 6, z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false);
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledRect(gmThread* a_thread) {
    gmMachine& m = *a_thread->GetMachine();
    gmUserObject* existing = (GM_NUM_PARAMS > 0)
        ? AsShapeObject(m, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;           // index of x1
    if (GM_NUM_PARAMS < base + 4) return GM_EXCEPTION;

    const float x1 = a_thread->ParamFloatOrInt(base + 0, 0.0f);
    const float y1 = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    const float x2 = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const float y2 = a_thread->ParamFloatOrInt(base + 3, 0.0f);
    const float z = a_thread->ParamFloatOrInt(base + 4, 0.0f);

    PushFilledRect(a_thread, existing, x1, y1, x2, y2, z);
    return GM_OK;
}

void AppendThickLineVertices(std::vector<float>& out, float x1, float y1,
                             float x2, float y2, float thickness) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    if (dx == 0.0f && dy == 0.0f) {
        dx = 1.0f;
        dy = 1.0f;
    }
    const float length = std::sqrt(std::fma(dy, dy, dx * dx));
    const float directionX = dx / length;
    const float halfWidth = thickness * 0.5f;
    const float normalX = -(dy / length * halfWidth);

    // Both PS3 writers store triangles ABC and ACD. Their y offsets use
    // fused multiply-add/subtract, while the x offset is rounded separately.
    const float ax = x1 - normalX;
    const float ay = -std::fma(directionX, halfWidth, -y1);
    const float bx = x1 + normalX;
    const float by = std::fma(directionX, halfWidth, y1);
    const float cx = x2 + normalX;
    const float cy = std::fma(directionX, halfWidth, y2);
    const float dxCorner = x2 - normalX;
    const float dyCorner = -std::fma(directionX, halfWidth, -y2);
    const float xy[] = {ax, ay, bx, by, cx, cy, ax, ay, cx, cy, dxCorner, dyCorner};
    out.insert(out.end(), std::begin(xy), std::end(xy));
}

int GM_CDECL gmf_VIDEOHELPER_DrawThickLine2D(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = GM_NUM_PARAMS > 0
        ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    const bool vectorArgs = GM_NUM_PARAMS == base + 4;
    if (!vectorArgs && GM_NUM_PARAMS != base + 6) {
        return GM_EXCEPTION;
    }

    float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f;
    float z = 0.0f, thickness = 0.0f;
    if (vectorArgs) {
        // Retail accepts vector2D endpoints both with and without a cached
        // shape; a cached call updates the mesh without returning it again.
        if (!GetVector2D(machine, a_thread->Param(base + 0), x1, y1) ||
            !GetVector2D(machine, a_thread->Param(base + 1), x2, y2))
            return GM_EXCEPTION;
        z = a_thread->ParamFloatOrInt(base + 2, 0.0f);
        thickness = a_thread->ParamFloatOrInt(base + 3, 0.0f);
    } else {
        x1 = a_thread->ParamFloatOrInt(base + 0, 0.0f);
        y1 = a_thread->ParamFloatOrInt(base + 1, 0.0f);
        x2 = a_thread->ParamFloatOrInt(base + 2, 0.0f);
        y2 = a_thread->ParamFloatOrInt(base + 3, 0.0f);
        z = a_thread->ParamFloatOrInt(base + 4, 0.0f);
        thickness = a_thread->ParamFloatOrInt(base + 5, 0.0f);
    }
    std::vector<float> xy;
    AppendThickLineVertices(xy, x1, y1, x2, y2, thickness);
    PushShapeFromVerts(a_thread, kShapeTypeTriangles, xy.data(), 6, z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false);
    return GM_OK;
}

void ReadPolygonPoint(gmMachine& machine, const gmVariable& point, float& x, float& y) {
    x = 0.0f;
    y = 0.0f;
    if (GetVector2D(machine, point, x, y)) return;
    // Retail reads the two inline payload words as coordinates regardless of tag.
    // Missing keys have zero payload. Host object references have no PS3 address.
    if (point.m_type == GM_FLOAT) x = point.m_value.m_float;
    if (point.m_type == GM_INT) std::memcpy(&x, &point.m_value.m_int, sizeof(x));
}

int DrawThickRect(gmThread* thread, bool centered) {
    gmMachine& machine = *thread->GetMachine();
    gmUserObject* existing = thread->GetNumParams() > 0 ? AsShapeObject(machine, thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (thread->GetNumParams() < base + 6) return GM_EXCEPTION;
    float x1 = thread->ParamFloatOrInt(base, 0), y1 = thread->ParamFloatOrInt(base+1, 0);
    float x2, y2, z, thickness = thread->ParamFloatOrInt(base+5, 0);
    if (centered) {
        z = thread->ParamFloatOrInt(base+2, 0);
        const float w = thread->ParamFloatOrInt(base+3, 0), h = thread->ParamFloatOrInt(base+4, 0);
        const float x = x1, y = y1;
        x1 = -static_cast<float>(static_cast<double>(w) * 0.5 - static_cast<double>(x));
        y1 = -static_cast<float>(static_cast<double>(h) * 0.5 - static_cast<double>(y));
        x2 = static_cast<float>(static_cast<double>(x) + static_cast<double>(w) * 0.5);
        y2 = static_cast<float>(static_cast<double>(y) + static_cast<double>(h) * 0.5);
    } else {
        x2 = thread->ParamFloatOrInt(base+2, 0); y2 = thread->ParamFloatOrInt(base+3, 0);
        z = thread->ParamFloatOrInt(base+4, 0);
    }
    std::vector<float> xy;
    // Retail's uncached helper releases the first three intermediate shapes.
    if (existing) {
        AppendThickLineVertices(xy, x1, y1, x2, y1, thickness);
        AppendThickLineVertices(xy, x2, y1, x2, y2, thickness);
        AppendThickLineVertices(xy, x2, y2, x1, y2, thickness);
    }
    AppendThickLineVertices(xy, x1, y2, x1, y1, thickness);
    PushShapeFromVerts(thread, kShapeTypeTriangles, xy.data(), static_cast<int>(xy.size()/2), z, existing, true, false, nullptr, true);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawThickRect(gmThread* thread) { return DrawThickRect(thread, false); }
int GM_CDECL gmf_VIDEOHELPER_DrawThickRectCentered(gmThread* thread) { return DrawThickRect(thread, true); }

int GM_CDECL gmf_VIDEOHELPER_ShowDisplaySafeAreaSettings(gmThread*) {
    // The PS3 wrapper calls a native function that immediately returns.
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawLine(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = GM_NUM_PARAMS > 0 ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    const int count = GM_NUM_PARAMS - base;
    float x1, y1, x2, y2, z1 = 0.0f, z2 = 0.0f;
    if (count == 3) {
        if (!GetVector2D(machine, a_thread->Param(base), x1, y1) ||
            !GetVector2D(machine, a_thread->Param(base+1), x2, y2)) return GM_EXCEPTION;
        z1 = z2 = a_thread->ParamFloatOrInt(base+2, 0.0f);
    } else if (count == 4 || count == 5) {
        x1 = a_thread->ParamFloatOrInt(base, 0.0f); y1 = a_thread->ParamFloatOrInt(base+1, 0.0f);
        x2 = a_thread->ParamFloatOrInt(base+2, 0.0f); y2 = a_thread->ParamFloatOrInt(base+3, 0.0f);
        if (count == 5) z1 = z2 = a_thread->ParamFloatOrInt(base+4, 0.0f);
    } else if (count == 6) {
        x1 = a_thread->ParamFloatOrInt(base, 0.0f); y1 = a_thread->ParamFloatOrInt(base+1, 0.0f);
        z1 = a_thread->ParamFloatOrInt(base+2, 0.0f); x2 = a_thread->ParamFloatOrInt(base+3, 0.0f);
        y2 = a_thread->ParamFloatOrInt(base+4, 0.0f); z2 = a_thread->ParamFloatOrInt(base+5, 0.0f);
    } else return GM_EXCEPTION;
    const float xy[] = {x1, y1, x2, y2};
    const float depths[] = {z1, z2};
    PushShapeFromVerts(a_thread, 1, xy, 2, 0.0f, existing, true, false, depths, true, 2);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawPolygon(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = GM_NUM_PARAMS > 0 ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (GM_NUM_PARAMS < base + 2) return GM_EXCEPTION;
    gmTableObject* points = a_thread->ParamTable(base);
    if (!points) return GM_EXCEPTION;
    const float requested = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    if (!std::isfinite(requested) || requested > kShapeVertexBudget - 1) return GM_EXCEPTION;
    const int count = requested > 0.0f ? static_cast<int>(std::ceil(requested)) : 0;
    const int vertices = count + (existing ? 0 : 1);
    std::vector<float> xy(static_cast<size_t>(vertices) * 2, 0.0f);
    for (int index = 0; index < count; ++index)
        ReadPolygonPoint(machine, points->Get(index), xy[index * 2], xy[index * 2 + 1]);
    if (!existing && count > 0) {
        xy[count * 2] = xy[0];
        xy[count * 2 + 1] = xy[1];
    }
    const float z = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    PushShapeFromVerts(a_thread, kShapeTypeLineStrip, xy.data(), vertices, z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false, nullptr, true, count);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledPolygon(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = GM_NUM_PARAMS > 0
        ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (GM_NUM_PARAMS < base + 2) return GM_EXCEPTION;

    gmTableObject* points = a_thread->ParamTable(base);
    if (!points) return GM_EXCEPTION;
    const int count = RetailIntArgument(a_thread, base + 1);
    if (count > kShapeVertexBudget - 2) {
        GM_EXCEPTION_MSG("Filled polygon exceeds the vertex buffer budget");
        return GM_EXCEPTION;
    }
    const float z = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const int vertices = std::max(count, 0) + 2;
    std::vector<float> xy(static_cast<size_t>(vertices) * 2);
    float sumX = 0.0f, sumY = 0.0f;
    for (int i = 0; i < count; ++i) {
        const size_t offset = static_cast<size_t>(i + 2) * 2;
        ReadPolygonPoint(machine, points->Get(i), xy[offset], xy[offset + 1]);
        sumX += xy[offset];
        sumY += xy[offset + 1];
    }
    // The two leading entries exist even when no perimeter points were visited.
    xy[0] = sumX / static_cast<float>(count);
    xy[1] = sumY / static_cast<float>(count);
    const int lastKey = count == INT32_MIN ? INT32_MAX : count - 1;
    ReadPolygonPoint(machine, points->Get(lastKey), xy[2], xy[3]);

    PushShapeFromVerts(a_thread, kShapeTypeTriangleFan, xy.data(), vertices, z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledRectCentered(gmThread* a_thread) {
    gmMachine& m = *a_thread->GetMachine();
    gmUserObject* existing = (GM_NUM_PARAMS > 0)
        ? AsShapeObject(m, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (GM_NUM_PARAMS < base + 5) return GM_EXCEPTION;

    const float x = a_thread->ParamFloatOrInt(base + 0, 0.0f);
    const float y = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    const float z = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const float w = a_thread->ParamFloatOrInt(base + 3, 0.0f);
    const float h = a_thread->ParamFloatOrInt(base + 4, 0.0f);
    const float left = -std::fma(w, 0.5f, -x);
    const float top = -std::fma(h, 0.5f, -y);
    const float right = std::fma(w, 0.5f, x);
    const float bottom = std::fma(h, 0.5f, y);
    PushFilledRect(a_thread, existing, left, top, right, bottom, z);
    return GM_OK;
}

void PushRectOutline(gmThread* thread, gmUserObject* existing, float x1, float y1,
                     float x2, float y2, float z) {
    const float xy[] = {x1, y1, x2, y1, x2, y2, x1, y2, x1, y1};
    // Only a new strip repeats its first corner. Cached rectangles use four vertices.
    PushShapeFromVerts(thread, 0x102, xy, existing ? 4 : 5, z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false);
}

int GM_CDECL gmf_VIDEOHELPER_DrawRect(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = GM_NUM_PARAMS > 0
        ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (GM_NUM_PARAMS < base + 4) return GM_EXCEPTION;

    const float x1 = a_thread->ParamFloatOrInt(base + 0, 0.0f);
    const float y1 = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    const float x2 = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const float y2 = a_thread->ParamFloatOrInt(base + 3, 0.0f);
    const float z = a_thread->ParamFloatOrInt(base + 4, 0.0f);
    PushRectOutline(a_thread, existing, x1, y1, x2, y2, z);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawRectCentered(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = GM_NUM_PARAMS > 0
        ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (GM_NUM_PARAMS < base + 5) return GM_EXCEPTION;

    const float x = a_thread->ParamFloatOrInt(base + 0, 0.0f);
    const float y = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    const float z = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const float w = a_thread->ParamFloatOrInt(base + 3, 0.0f);
    const float h = a_thread->ParamFloatOrInt(base + 4, 0.0f);
    const float left = -std::fma(w, 0.5f, -x);
    const float top = -std::fma(h, 0.5f, -y);
    const float right = std::fma(w, 0.5f, x);
    const float bottom = std::fma(h, 0.5f, y);
    PushRectOutline(a_thread, existing, left, top, right, bottom, z);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledCircle(gmThread* a_thread) {
    gmMachine& m = *a_thread->GetMachine();
    gmUserObject* existing = (GM_NUM_PARAMS > 0)
        ? AsShapeObject(m, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    const int count = a_thread->GetNumParams();
    if ((!existing && count != 4 && count != 5) ||
        (existing && count != 5 && count != 6)) return GM_EXCEPTION;

    const float x = a_thread->ParamFloatOrInt(base + 0, 0.0f);
    const float y = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    const float z = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const float r = a_thread->ParamFloatOrInt(base + 3, 0.0f);

    const int rimVertexCount = count == base + 5
        ? a_thread->ParamInt(base + 4, 61) : 61;
    if (rimVertexCount < 0 || rimVertexCount >= kShapeVertexBudget) return GM_EXCEPTION;
    const float angInc = 6.28318548203f / (float)(rimVertexCount - 1);
    std::vector<float> xy;
    xy.reserve(((size_t)rimVertexCount + 1) * 2);
    xy.push_back(x);
    xy.push_back(y);
    float ang = 0.0f;
    for (int i = 0; i < rimVertexCount; ++i) {
        const float unitX = GroundRenderMath::RetailGroundSinCos(ang, true);
        const float unitY = GroundRenderMath::RetailGroundSinCos(ang, false);
        xy.push_back(std::fma(unitX, r, x));
        xy.push_back(std::fma(unitY, r, y));
        ang += angInc;
    }
    PushShapeFromVerts(a_thread, kShapeTypeTriangleFan, xy.data(),
                       (int)(xy.size() / 2), z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false, nullptr, true);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawCircle(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmUserObject* existing = (GM_NUM_PARAMS > 0)
        ? AsShapeObject(machine, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    const int count = a_thread->GetNumParams();
    if ((!existing && count != 4 && count != 5) ||
        (existing && count != 5 && count != 6)) return GM_EXCEPTION;

    auto readRetailReal = [&](int index) -> double {
        const gmVariable value = a_thread->Param(index);
        return value.m_type == GM_FLOAT
            ? (double)value.m_value.m_float
            : (double)value.m_value.m_int;
    };
    const double x = readRetailReal(base + 0);
    const double y = readRetailReal(base + 1);
    const double z = readRetailReal(base + 2);
    const double radius = readRetailReal(base + 3);
    const int qualityIndex = base + 4;
    const int quality = count == qualityIndex + 1
        ? a_thread->Param(qualityIndex).m_value.m_int
        : 61;

    std::vector<float> xy;
    const int pointCount = existing ? quality : quality + 1;
    if (pointCount > 0) xy.reserve((size_t)pointCount * 2);
    const float angleStep = 6.28318548203f / (float)quality;
    float angle = 0.0f;
    for (int i = 0; i < quality; ++i) {
        xy.push_back((float)(x + std::cos((double)angle) * radius));
        xy.push_back((float)(y + std::sin((double)angle) * radius));
        angle = (float)((double)angle + (double)angleStep);
    }
    if (!existing) {
        xy.push_back((float)(x + radius));
        xy.push_back((float)y);
    }

    PushShapeFromVerts(a_thread, kShapeTypeLineStrip, xy.data(),
                       (int)(xy.size() / 2), (float)z, existing,
                       /*preserve existing primitive*/ existing != nullptr,
                       /*retail pushes only newly created shapes*/ existing == nullptr);
    return GM_OK;
}

int GM_CDECL gmf_VIDEOHELPER_DrawFilledDonut(gmThread* a_thread) {
    gmMachine& m = *a_thread->GetMachine();
    gmUserObject* existing = (GM_NUM_PARAMS > 0)
        ? AsShapeObject(m, a_thread->Param(0)) : nullptr;
    const int base = existing ? 1 : 0;
    if (GM_NUM_PARAMS < base + 7) return GM_EXCEPTION;

    const float x  = a_thread->ParamFloatOrInt(base + 0, 0.0f);
    const float y  = a_thread->ParamFloatOrInt(base + 1, 0.0f);
    const float z  = a_thread->ParamFloatOrInt(base + 2, 0.0f);
    const float rx = a_thread->ParamFloatOrInt(base + 3, 0.0f);
    const float ry = a_thread->ParamFloatOrInt(base + 4, 0.0f);
    const float tx = a_thread->ParamFloatOrInt(base + 5, 0.0f);
    const float ty = a_thread->ParamFloatOrInt(base + 6, 0.0f);
    int q = (GM_NUM_PARAMS > base + 7) ? (int)a_thread->ParamInt(base + 7, 31) : 31;
    if (q < 0 || q > kShapeVertexBudget / 2) return GM_EXCEPTION;

    const float outerX = std::fma(tx, 0.5f, rx);
    const float outerY = std::fma(ty, 0.5f, ry);
    const float innerX = -std::fma(tx, 0.5f, -rx);
    const float innerY = -std::fma(ty, 0.5f, -ry);
    const float angInc = 6.28318530718f / (float)(q - 1);
    std::vector<float> xy;
    xy.reserve((size_t)q * 4);
    float ang = 0.0f;
    for (int i = 0; i < q; ++i) {
        const float dx = GroundRenderMath::RetailGroundSinCos(ang, true);
        const float dy = GroundRenderMath::RetailGroundSinCos(ang, false);
        xy.push_back(std::fma(dx, outerX, x));
        xy.push_back(std::fma(dy, outerY, y));
        xy.push_back(std::fma(dx, innerX, x));
        xy.push_back(std::fma(dy, innerY, y));
        ang += angInc;
    }
    PushShapeFromVerts(a_thread, kShapeTypeTriangleStrip, xy.data(),
                       (int)(xy.size() / 2), z, existing,
                       /*preserve existing primitive*/ true,
                       /*cached call returns null*/ false, nullptr, true);
    return GM_OK;
}

} // namespace

void RegisterVideoHelperBindings(gmMachine& a_machine) {
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawThickRect", gmf_VIDEOHELPER_DrawThickRect);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawThickRectCentered", gmf_VIDEOHELPER_DrawThickRectCentered);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_ShowDisplaySafeAreaSettings", gmf_VIDEOHELPER_ShowDisplaySafeAreaSettings);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledRect", gmf_VIDEOHELPER_DrawFilledRect);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawRect", gmf_VIDEOHELPER_DrawRect);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawRectCentered", gmf_VIDEOHELPER_DrawRectCentered);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawRoundedRectCentered", gmf_VIDEOHELPER_DrawRoundedRectCentered);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledRoundedRectCentered", gmf_VIDEOHELPER_DrawFilledRoundedRectCentered);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledHalfRoundedRectCentered", gmf_VIDEOHELPER_DrawFilledHalfRoundedRectCentered);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawThickLine2D", gmf_VIDEOHELPER_DrawThickLine2D);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawLine", gmf_VIDEOHELPER_DrawLine);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawPolygon", gmf_VIDEOHELPER_DrawPolygon);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledPolygon", gmf_VIDEOHELPER_DrawFilledPolygon);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledRectCentered", gmf_VIDEOHELPER_DrawFilledRectCentered);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledCircle", gmf_VIDEOHELPER_DrawFilledCircle);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawCircle", gmf_VIDEOHELPER_DrawCircle);
    a_machine.RegisterLibraryFunction("VIDEOHELPER_DrawFilledDonut", gmf_VIDEOHELPER_DrawFilledDonut);
}
