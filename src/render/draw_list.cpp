#include "draw_list.h"
#include "draw_context.h"
#include "renderer.h"
#include "../core/engine_context.h"
#include "../core/physics_world.h"
#include "../bindings/entity_bindings.h"
#include "../bindings/entity_handle.h"
#include "../bindings/shape_bindings.h"
#include "../bindings/process_handle_bindings.h"
#include "../bindings/animation_bindings.h"
#include "../bindings/colour_bindings.h"
#include "../core/strict_calls.h"
#include "../ported_native/ppc_float.h"
#include "gmTableObject.h"
#include "gmStringObject.h"
#include <box2d/box2d.h>
#include <GL/glew.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace {

gmType g_drawListType = -1;
bool g_collectFrameLists = false;
std::vector<DrawListSubmission> g_frameLists;
size_t g_entityBegin = 0;
size_t g_entityEnd = 0;

} // namespace

DrawListData* RecordingTarget(gmThread* a_thread) {
    gmUserObject* obj = a_thread->ThisUserObject();
    if (obj && obj->m_userType == g_drawListType) {
        auto* data = static_cast<DrawListData*>(obj->m_user);
        return data && data->commandBuffer ? data : nullptr;
    }
    return nullptr;
}

void AccountKnownDrawListWork(gmThread* a_thread, size_t a_bytes, size_t a_alignment) {
    DrawListData* list = RecordingTarget(a_thread);
    if (!list || list->width <= 0) return;
    const size_t start = (list->knownWorkBytes + a_alignment - 1) & ~(a_alignment - 1);
    const size_t capacity = static_cast<size_t>(list->width);
    if (start >= capacity || a_bytes >= capacity - start) {
        if (!list->workOverflowReported) {
            std::fprintf(stderr, "ERROR: WorkBuffer overflowed\n");
            list->workOverflowReported = true;
        }
        return;
    }
    list->knownWorkBytes = start + a_bytes;
}

void ReplayDrawList(DrawListData* a_data) {
    if (!a_data) return;
    DrawContext& context = GetDrawContext();
    const bool previousSelectionProgram = context.selectionFragmentProgram;
    if (!a_data->commandBuffer) return;
    context.selectionFragmentProgram = a_data->commandBuffer->useSelectionFragmentProgram;
    ReplayDrawList(a_data->commandBuffer);
    context.selectionFragmentProgram = previousSelectionProgram;
}

void ReplayDrawList(const std::shared_ptr<DrawListData::CommandBuffer>& a_buffer) {
    if (!a_buffer) return;
    for (auto& cmd : a_buffer->commands) cmd();
}

DrawListSubmission CaptureDrawListSubmission(DrawListData* a_list,
                                             const char* a_debugLabel) {
    DrawListSubmission submission;
    if (a_list) {
        submission.commandBuffer = a_list->commandBuffer;
        submission.orderKey = a_list->orderKey;
        if (a_debugLabel) submission.debugLabel = a_debugLabel;
    }
    return submission;
}

void ReplayDrawListsInOrder(std::vector<DrawListSubmission>& a_lists, bool a_sort) {
    if (g_collectFrameLists) {
        g_frameLists.insert(g_frameLists.end(), a_lists.begin(), a_lists.end());
        a_lists.clear();
        return;
    }
    if (a_sort) std::stable_sort(a_lists.begin(), a_lists.end(), [](const DrawListSubmission& a,
                                                         const DrawListSubmission& b) {
        if (!a.commandBuffer) return static_cast<bool>(b.commandBuffer);
        if (!b.commandBuffer) return false;
        return a.orderKey < b.orderKey;
    });
    DrawContext& context = GetDrawContext();
    for (const DrawListSubmission& submission : a_lists) {
        if (!submission.commandBuffer) continue;
        // Retail sorts the native list pointers, then replays their command
        // streams against one live render-state tuple. Do not restore state
        // captured while collecting each list: opcode setters and push/pop
        // commands mutate the state at replay time and later lists inherit it.
        const bool previousSelectionProgram = context.selectionFragmentProgram;
        context.selectionFragmentProgram =
            submission.commandBuffer->useSelectionFragmentProgram;
        Renderer* renderer = GetEngineContext().renderer;
        if (std::getenv("GE3_TRACE_DRAWLISTS")) {
            GLint glCull = 0;
            glGetIntegerv(GL_CULL_FACE_MODE, &glCull);
            std::fprintf(stderr, "[drawlist-replay] cull context=%d enabled=%d face=%x\n",
                         context.culling, glIsEnabled(GL_CULL_FACE), glCull);
            float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
            if (renderer) renderer->GetColour(r, g, b, a);
            std::fprintf(stderr,
                "[drawlist-replay] begin label=%s key=%08x commands=%zu depth=%d/%d mask=%d stencil=%d:%d color=(%.3f,%.3f,%.3f,%.3f)\n",
                submission.debugLabel.empty() ? "<unnamed>" : submission.debugLabel.c_str(),
                submission.orderKey, submission.commandBuffer->commands.size(),
                context.depthTest, context.depthWrite, context.colourMask,
                context.stencilFunc, context.stencilRef, r, g, b, a);
        }
        ReplayDrawList(submission.commandBuffer);
        if (std::getenv("GE3_TRACE_DRAWLISTS")) {
            GLint glCull = 0;
            glGetIntegerv(GL_CULL_FACE_MODE, &glCull);
            std::fprintf(stderr, "[drawlist-replay] cull context=%d enabled=%d face=%x\n",
                         context.culling, glIsEnabled(GL_CULL_FACE), glCull);
            float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
            if (renderer) renderer->GetColour(r, g, b, a);
            std::fprintf(stderr,
                "[drawlist-replay] end label=%s depth=%d/%d mask=%d stencil=%d:%d color=(%.3f,%.3f,%.3f,%.3f)\n",
                submission.debugLabel.empty() ? "<unnamed>" : submission.debugLabel.c_str(),
                context.depthTest, context.depthWrite, context.colourMask,
                context.stencilFunc, context.stencilRef, r, g, b, a);
        }
        context.selectionFragmentProgram = previousSelectionProgram;
    }
    a_lists.clear();
}

void BeginDrawListFrame() {
    g_frameLists.clear();
    g_entityBegin = g_entityEnd = 0;
    // Native queue rotation resets these draw-context descriptors.
    DrawContext& context = GetDrawContext();
    context.culling = 0;
    context.depthTest = true;
    context.depthCompareIndex = 2;
    context.depthWrite = true;
    // The PS3 no-clear path starts the next frame with culling disabled.
    // Keep GL in step with the reset descriptor as well.
    if (Renderer* renderer = GetEngineContext().renderer)
        renderer->SetCulling(context.culling);
    g_collectFrameLists = true;
}

void MarkDrawListEntityBegin() { g_entityBegin = g_frameLists.size(); }
void MarkDrawListEntityEnd() { g_entityEnd = g_frameLists.size(); }

void ReplayDrawListFrame() {
    g_collectFrameLists = false;
    const size_t end = std::min(g_entityEnd, g_frameLists.size());
    const size_t begin = std::min(g_entityBegin, end);
    std::stable_sort(g_frameLists.begin() + begin, g_frameLists.begin() + end,
        [](const DrawListSubmission& a, const DrawListSubmission& b) {
            if (!a.commandBuffer) return static_cast<bool>(b.commandBuffer);
            if (!b.commandBuffer) return false;
            return a.orderKey < b.orderKey;
        });
    DrawContext& context = GetDrawContext();
    Renderer* renderer = GetEngineContext().renderer;
    std::vector<DrawListSubmission> selected;
    auto replay = [](const DrawListSubmission& submission) {
        std::vector<DrawListSubmission> list{submission};
        ReplayDrawListsInOrder(list, false);
    };
    for (size_t i = 0; i < g_frameLists.size(); ++i) {
        if (i == end) {
            for (const auto& submission : selected) {
                const int compare = context.depthCompareIndex;
                const bool write = context.depthWrite;
                const bool test = context.depthTest;
                context.depthCompareIndex = 3;
                context.depthWrite = false;
                context.depthTest = true;
                if (renderer) {
                    renderer->SetDepthTestCompareIndex(3);
                    renderer->SetDepthWrite(false);
                }
                context.selectionDepthPass = true;
                replay(submission);
                context.selectionDepthPass = false;
                context.depthCompareIndex = compare;
                context.depthWrite = write;
                context.depthTest = test;
                if (renderer) {
                    renderer->SetDepthTestCompareIndex(compare);
                    renderer->SetDepthWrite(write);
                }
                replay(submission);
            }
            selected.clear();
        }
        const auto& submission = g_frameLists[i];
        if (submission.commandBuffer && submission.commandBuffer->useSelectionFragmentProgram)
            selected.push_back(submission);
        else
            replay(submission);
    }
    g_frameLists.clear();
}

namespace {

// Retail reset clears a list's commands and retained references. It leaves
// shared render state untouched until the sorted command streams replay.
int GM_CDECL gmf_reset(gmThread* a_thread) {
    DrawListData* d = (DrawListData*)a_thread->ThisUserCheckType(g_drawListType);
    if (!d || !d->commandBuffer) return GM_EXCEPTION;
    // Retail reset is administrative: clear the owned stream and retained
    // references. Shared render state changes only when commands replay.
    d->commandBuffer->commands.clear();
    d->commandBuffer->retainedObjects.clear();
    d->knownWorkBytes = 0;
    d->orderKey = 0x200000ffu;
    return GM_OK;
}

int GM_CDECL gmf_releaseReference(gmThread* a_thread) {
    auto* data = static_cast<DrawListData*>(
        a_thread->ThisUserCheckType(g_drawListType));
    if (!data) return GM_EXCEPTION;
    data->commandBuffer.reset();
    return GM_OK;
}

void DrawEntityMarkers(Renderer& a_renderer, const std::vector<int>& a_skipUids); // defined below

// Draw collision geometry after the scene without obscuring the frame.
void DrawPhysicsBodiesImmediate(const std::vector<int>& a_nativeDrawnUids) {
    Renderer* renderer = GetEngineContext().renderer;
    if (!renderer) return;
    // Draw the overlay independently of script depth state.
    renderer->SetDepthTest(false);
    // The overlay uses world coordinates, regardless of the last script draw.
    renderer->SetUseCameraView(true);

    auto drawShape = [&](const b2Fixture* fx, const b2Transform& xf, float a_r, float a_g, float a_b, float a_fillA, float a_outlineA) {
        const b2Shape* shape = fx->GetShape();
        static std::vector<float> verts;
        verts.clear();
        if (shape->GetType() == b2Shape::e_circle) {
            const b2CircleShape* c = (const b2CircleShape*)shape;
            b2Vec2 center = b2Mul(xf, c->m_p);
            constexpr int kSegs = 24;
            for (int i = 0; i < kSegs; ++i) {
                float ang = (float)i / (float)kSegs * 2.0f * (float)M_PI;
                verts.push_back(center.x + std::cos(ang) * c->m_radius);
                verts.push_back(center.y + std::sin(ang) * c->m_radius);
            }
        } else if (shape->GetType() == b2Shape::e_polygon) {
            const b2PolygonShape* p = (const b2PolygonShape*)shape;
            for (int i = 0; i < p->m_count; ++i) {
                b2Vec2 v = b2Mul(xf, p->m_vertices[i]);
                verts.push_back(v.x);
                verts.push_back(v.y);
            }
        } else {
            return; // edge/chain -- no real usage creates these, nothing to draw
        }
        int count = (int)verts.size() / 2;
        if (count < 2) return;
        renderer->SetColour(a_r, a_g, a_b, a_fillA);
        renderer->DrawPolygon(GL_TRIANGLE_FAN, verts.data(), count);
        renderer->SetColour(a_r, a_g, a_b, a_outlineA);
        renderer->DrawPolygon(GL_LINE_LOOP, verts.data(), count);
    };

    b2World& world = GetPhysicsWorld();
    for (b2Body* body = world.GetBodyList(); body; body = body->GetNext()) {
        const b2Transform& xf = body->GetTransform();
        bool isDynamic = (body->GetType() == b2_dynamicBody);
        for (b2Fixture* fx = body->GetFixtureList(); fx; fx = fx->GetNext()) {
            if (fx->IsSensor()) {
                drawShape(fx, xf, 1.0f, 0.95f, 0.15f, 0.12f, 0.55f); // yellow, faint fill -- "here but not solid"
            } else if (isDynamic) {
                drawShape(fx, xf, 1.0f, 0.15f, 0.1f, 0.28f, 0.9f);   // red -- dynamic bodies
            } else if (body->GetType() == b2_staticBody) {
                // Solid/near-opaque means the body was explicitly made
                // static. Retail-created zero-density bodies remain dynamic.
                drawShape(fx, xf, 0.15f, 0.55f, 1.0f, 0.75f, 0.95f); // blue, solid -- static (mass 0 -> truly immovable)
            } else {
                drawShape(fx, xf, 0.9f, 0.9f, 0.9f, 0.22f, 0.8f);    // white -- kinematic (none exist yet, but distinct in case)
            }
        }
    }

    renderer->SetDepthTest(false);
    renderer->SetUseCameraView(true);
    DrawEntityMarkers(*renderer, a_nativeDrawnUids);
}

void DrawEntityMarkers(Renderer& a_renderer, const std::vector<int>& a_skipUids) {
    constexpr float kHalf = 0.45f;
    for (const EntityDebugInfo& e : GetAllEntityDebugPositions()) {
        if (!e.hasPos) continue;
        if (std::find(a_skipUids.begin(), a_skipUids.end(), e.uid) != a_skipUids.end()) continue;
        if (e.isPlayer) a_renderer.SetColour(0.15f, 0.95f, 0.95f, 0.7f);  // cyan -- player entity marker
        else a_renderer.SetColour(0.95f, 0.9f, 0.15f, 0.7f);             // yellow -- every other entity marker
        float verts[8] = {
            e.x,          e.y + kHalf,
            e.x + kHalf,  e.y,
            e.x,          e.y - kHalf,
            e.x - kHalf,  e.y,
        };
        a_renderer.DrawPolygon(GL_TRIANGLE_FAN, verts, 4);
    }
}

int GM_CDECL gmf_drawStaticSurface(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        if (Renderer* renderer = GetEngineContext().renderer)
            renderer->DrawStaticSurface();
    });
}

int GM_CDECL gmf_setDebugID(gmThread* a_thread) {
    if (!a_thread->ThisUserCheckType(g_drawListType)) return GM_EXCEPTION;
    return GM_OK;
}

int GM_CDECL gmf_callDrawList(gmThread* a_thread) {
    gmUserObject* obj = a_thread->ParamUserObject(0);
    if (!obj || obj->m_userType != g_drawListType) return GM_OK; // tolerant-null, same convention as drawShape
    DrawListData* target = (DrawListData*)obj->m_user;
    if (DrawListData* rec = RecordingTarget(a_thread)) {
        if (target && target->commandBuffer) {
            // Retail retains the referenced native list, even if its script
            // wrapper later releases its reference.
            rec->commandBuffer->retainedObjects.push_back(obj);
            auto buffer = target->commandBuffer;
            rec->commandBuffer->commands.push_back(
                [buffer] {
                    // Opcode 2 copies the caller's selection flag into the
                    // referenced native list before replaying it.
                    if (std::getenv("GE3_TRACE_DRAWLISTS"))
                        std::fprintf(stderr, "[drawlist-call] selection=%d->%d\n",
                                     buffer->useSelectionFragmentProgram,
                                     GetDrawContext().selectionFragmentProgram);
                    buffer->useSelectionFragmentProgram =
                        GetDrawContext().selectionFragmentProgram;
                    ReplayDrawList(buffer);
                });
        }
    } else {
        ReplayDrawList(target);
    }
    return GM_OK;
}

int GM_CDECL gmf_setVertexShaderParam(gmThread* a_thread) {
    const int argc = a_thread->GetNumParams();
    if (argc != 3 && argc != 4) return GM_EXCEPTION;
    const gmVariable target = a_thread->Param(0);
    gmMachine& machine = *a_thread->GetMachine();
    int entityId = 0;
    if (target.m_type == GM_TABLE || IsEntityHandle(target)) {
        gmTableObject* entity = EntityHandleStorage(target);
        if (!entity) return GM_EXCEPTION;
        const gmVariable objectId = entity->Get(&machine, "__objectID");
        if (objectId.m_type != GM_INT) return GM_EXCEPTION;
        entityId = objectId.m_value.m_int;
    } else if (argc != 3 || !GetShaderStorageId(machine, target, entityId)) {
        return GM_EXCEPTION;
    }
    const gmVariable slotArg = argc == 4 ? a_thread->Param(1) : gmVariable((gmint)0);
    const gmVariable indexArg = a_thread->Param(argc - 2);
    const gmVariable valueArg = a_thread->Param(argc - 1);
    if (valueArg.m_type != GM_FLOAT && valueArg.m_type != GM_INT) return GM_EXCEPTION;
    // The retail four-argument wrapper routes negative slots to slot zero.
    const int slot = std::max(0, (int)slotArg.m_value.m_int);
    const int index = indexArg.m_value.m_int;
    const float value = valueArg.m_type == GM_FLOAT ? valueArg.m_value.m_float : (float)valueArg.m_value.m_int;
    // The native vertex parameter writer accepts unsigned indices 0..100.
    // Out-of-range indices do not append a draw-list command.
    if (static_cast<uint32_t>(index) > 100u) return GM_OK;
    AccountKnownDrawListWork(a_thread, 4);
    AccountKnownDrawListWork(a_thread, 12);
    return DC_RecordOrRun(a_thread, [entityId, slot, index, value] {
        SetEntityShaderFloat(entityId, slot, index, value);
    });
}

// The retail fragment setter uses the same entity shader-slot lookup and
// deferred scalar write as the vertex setter. Native FUN_00081088 passes the
// selected shader reference, parameter ID, and a converted float to
// FUN_00302d7c (DrawList opcode 0x27).
int GM_CDECL gmf_setFragmentShaderParam(gmThread* a_thread) {
    const int argc = a_thread->GetNumParams();
    if (argc != 3 && argc != 4) return GM_EXCEPTION;

    gmMachine& machine = *a_thread->GetMachine();
    const gmVariable target = a_thread->Param(0);
    int entityId = 0;
    if (target.m_type == GM_TABLE || IsEntityHandle(target)) {
        gmTableObject* entity = EntityHandleStorage(target);
        if (!entity) return GM_EXCEPTION;
        const gmVariable objectId = entity->Get(&machine, "__objectID");
        if (objectId.m_type != GM_INT) return GM_EXCEPTION;
        entityId = objectId.m_value.m_int;
    } else if (argc != 3 || !GetShaderStorageId(machine, target, entityId)) {
        return GM_EXCEPTION;
    }

    // The retail wrapper passes slot and parameter fields as their raw
    // 32-bit GM payloads. Only the final value is type-checked as numeric.
    int slot = argc == 4 ? a_thread->Param(1).m_value.m_int : 0;
    const int index = a_thread->Param(argc - 2).m_value.m_int;
    const gmVariable valueArg = a_thread->Param(argc - 1);
    if (valueArg.m_type != GM_FLOAT && valueArg.m_type != GM_INT)
        return GM_EXCEPTION;
    if (slot < 0) slot = 0;
    const float value = valueArg.m_type == GM_FLOAT
        ? valueArg.m_value.m_float : (float)valueArg.m_value.m_int;
    AccountKnownDrawListWork(a_thread, 4);
    AccountKnownDrawListWork(a_thread, 12);
    return DC_RecordOrRun(a_thread, [entityId, slot, index, value] {
        SetEntityFragmentShaderFloat(entityId, slot, index, value);
    });
}

// The retail compatibility setter accepts exactly three values and stores
// the parameter ID without checking its GM tag.
int GM_CDECL gmf_hackSetFragmentShaderParam(gmThread* a_thread) {
    if (a_thread->GetNumParams() != 3) return GM_EXCEPTION;
    gmMachine& machine = *a_thread->GetMachine();
    const gmVariable target = a_thread->Param(0);
    int entityId = 0;
    if (!GetShaderStorageId(machine, target, entityId)) return GM_EXCEPTION;
    const int index = a_thread->Param(1).m_value.m_int;
    const gmVariable valueArg = a_thread->Param(2);
    if (valueArg.m_type != GM_FLOAT && valueArg.m_type != GM_INT)
        return GM_EXCEPTION;
    const float value = valueArg.m_type == GM_FLOAT
        ? valueArg.m_value.m_float : (float)valueArg.m_value.m_int;
    AccountKnownDrawListWork(a_thread, 4);
    AccountKnownDrawListWork(a_thread, 12);
    return DC_RecordOrRun(a_thread, [entityId, index, value] {
        SetEntityFragmentShaderFloat(entityId, 0, index, value);
    });
}

int GM_CDECL gmf_setAttrAlphaBlend(gmThread*) { return -1; }
int GM_CDECL gmf_invalidStencilSetter(gmThread*) { return -1; }
int GM_CDECL gmf_nop(gmThread* a_thread) {
    DrawListData* data = RecordingTarget(a_thread);
    if (!data) return GM_EXCEPTION;
    data->commandBuffer->commands.emplace_back([] {});
    return GM_OK;
}

struct RetailSplitGlyph {
    uint32_t codepoint;
    float advance;
};

uint32_t DecodeSplitGlyph(const std::string& a_text, size_t& a_offset) {
    const uint8_t lead = static_cast<uint8_t>(a_text[a_offset++]);
    const size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                          lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
    const uint8_t masks[] = {0, 0xe0, 0xf0, 0xf8, 0xfc, 0xfe};
    uint32_t codepoint = lead & static_cast<uint8_t>(~masks[length - 1]);
    for (size_t i = 1; i < length; ++i) {
        const uint8_t next = a_offset < a_text.size()
            ? static_cast<uint8_t>(a_text[a_offset]) : 0;
        if (a_offset < a_text.size()) ++a_offset;
        codepoint = (codepoint << 6) | (next & 0x3f);
    }
    return codepoint;
}

bool IsRetailSplitOpportunity(uint32_t a_cp) {
    switch (a_cp) {
    case 0x09: case 0x20:
    case 0x3001: case 0x3002: case 0x30fb: case 0x30fc:
    case 0xff01: case 0xff09: case 0xff0c: case 0xff1a: case 0xff1f:
    case 0x29:
        return true;
    default:
        return false;
    }
}

std::vector<RetailTextRange> SplitTextLikeRetailImpl(const BitmapFont* a_font,
                                                      const std::string& a_text,
                                                      float a_width, float a_scale) {
    std::vector<RetailTextRange> ranges;
    std::vector<RetailSplitGlyph> glyphs;
    size_t offset = 0;
    float fullWidth = 0.0f;
    while (offset < a_text.size()) {
        uint32_t cp = 0;
        // Retail's shared glyph parser (0x000402c4), called by the native
        // split helper (0x00040e90), maps these exact four-byte break tokens
        // to a newline glyph before measuring and wrapping the text.
        if (a_text.compare(offset, 4, "<BR>") == 0 ||
            a_text.compare(offset, 4, "<br>") == 0) {
            cp = 0x0a;
            offset += 4;
        } else {
            cp = DecodeSplitGlyph(a_text, offset);
        }
        const float advance = a_font ? a_font->GetRetailGlyphAdvance(cp) : 0.0f;
        const float scaled = static_cast<float>(static_cast<double>(advance) * a_scale);
        glyphs.push_back({cp, scaled});
        // The initial whole-string width is accumulated with PPC fmadds,
        // rather than the separately rounded advance used in the wrap loop.
        fullWidth = std::fma(advance, a_scale, fullWidth);
    }
    if (glyphs.empty()) return ranges;

    // The retail glyph parser appends a space glyph. The wrapping loop also
    // advances its source cursor for that glyph, even when it is at the NUL.
    const float trailingAdvance = a_font ? a_font->GetRetailGlyphAdvance(0x20) : 0.0f;
    const float scaledTrailing = static_cast<float>(static_cast<double>(trailingAdvance) * a_scale);
    glyphs.push_back({0x20, scaledTrailing});
    fullWidth = std::fma(trailingAdvance, a_scale, fullWidth);

    // Retail helper's initial width and threshold constants are both 0.0f.
    if (a_width == 0.0f || fullWidth < a_width) {
        ranges.push_back({0, a_text.size()});
        return ranges;
    }

    size_t lineStartByte = 0;
    size_t lastBreakByte = 0;
    size_t lastBreakGlyph = 0;
    size_t lastEmittedGlyphEnd = 0;
    float committedWidth = 0.0f;
    float wordWidth = 0.0f;
    size_t sourceByte = 0;

    for (size_t i = 0; i < glyphs.size(); ++i) {
        const RetailSplitGlyph& glyph = glyphs[i];
        const size_t glyphStart = sourceByte;
        const uint8_t lead = sourceByte < a_text.size()
            ? static_cast<uint8_t>(a_text[sourceByte]) : 0;
        size_t byteLength = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                            lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
        if (glyph.codepoint == 0x0a || glyph.codepoint == 0x0d || glyph.codepoint == 0x5e) {
            ranges.push_back({lineStartByte, glyphStart - lineStartByte});
            lineStartByte = glyphStart + byteLength;
            lastBreakByte = 0;
            lastBreakGlyph = 0;
            committedWidth = 0.0f;
            wordWidth = 0.0f;
            lastEmittedGlyphEnd = i + 1;
            if (i + 1 < glyphs.size() &&
                (glyphs[i + 1].codepoint == 0x0a || glyphs[i + 1].codepoint == 0x0d)) {
                sourceByte += byteLength;
                const uint8_t nextLead = sourceByte < a_text.size()
                    ? static_cast<uint8_t>(a_text[sourceByte]) : 0;
                byteLength = nextLead < 0x80 ? 1 : nextLead < 0xe0 ? 2 : nextLead < 0xf0 ? 3 :
                             nextLead < 0xf8 ? 4 : nextLead < 0xfc ? 5 : 6;
                lineStartByte += byteLength;
                ++i;
                lastEmittedGlyphEnd = i + 1;
            }
            sourceByte += byteLength;
            continue;
        }

        // The native helper rounds the accumulated line width before adding
        // this glyph (two PPC single-precision additions).
        const float candidateWidth = RetailAdd3Left(committedWidth, wordWidth,
                                                     glyph.advance);
        if (a_width > 0.0f && a_width < candidateWidth) {
            if (committedWidth != 0.0f && lastBreakByte >= lineStartByte) {
                ranges.push_back({lineStartByte, lastBreakByte - lineStartByte});
                lineStartByte = lastBreakByte;
                lastEmittedGlyphEnd = lastBreakGlyph;
            } else {
                ranges.push_back({lineStartByte, glyphStart - lineStartByte});
                lineStartByte = glyphStart;
                lastEmittedGlyphEnd = i;
                committedWidth = 0.0f;
                wordWidth = 0.0f;
            }
            lastBreakByte = 0;
            lastBreakGlyph = 0;
            committedWidth = 0.0f;
        }

        if (IsRetailSplitOpportunity(glyph.codepoint)) {
            committedWidth = RetailAdd3Right(committedWidth, wordWidth,
                                              glyph.advance);
            wordWidth = 0.0f;
            lastBreakByte = glyphStart + byteLength;
            lastBreakGlyph = i + 1;
        } else {
            wordWidth = static_cast<float>(static_cast<double>(wordWidth) + glyph.advance);
        }
        sourceByte += byteLength;
    }

    // Retail compares the last emitted codepoint position to UTF-8 byte
    // length here; preserve that quirk for multibyte strings and trailing
    // explicit separators.
    if (lastEmittedGlyphEnd < a_text.size()) {
        ranges.push_back({lineStartByte, sourceByte - lineStartByte});
    }
    return ranges;
}

int GM_CDECL gmf_splitStringRetail(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    const gmVariable& leftArg = count > 0 ? a_thread->Param(0) : gmVariable();
    const gmVariable& rightArg = count > 1 ? a_thread->Param(1) : gmVariable();
    const gmVariable& textArg = count > 2 ? a_thread->Param(2) : gmVariable();
    const gmVariable& scaleArg = count > 3 ? a_thread->Param(3) : gmVariable();

    // Retail only consumes float tags for bounds/scale and only a string tag
    // for text; other provided types leave the corresponding zero/empty
    // default intact rather than coercing or rejecting the call.
    const float left = leftArg.m_type == GM_FLOAT ? leftArg.m_value.m_float : 0.0f;
    const float right = rightArg.m_type == GM_FLOAT ? rightArg.m_value.m_float : 0.0f;
    const float scale = scaleArg.m_type == GM_FLOAT ? scaleArg.m_value.m_float : 0.0f;
    std::string text;
    if (textArg.m_type == GM_STRING) {
        gmStringObject* object = static_cast<gmStringObject*>(
            a_thread->GetMachine()->GetObject(textArg.m_value.m_ref));
        if (object) {
            // Both retail wrappers copy into a 0xa000-byte temporary buffer.
            // The copy helper reserves the final byte for its terminator.
            text = object->GetString();
            if (text.size() > 0x9fff) text.resize(0x9fff);
        }
    }

    const auto ranges = SplitTextLikeRetailImpl(GetEngineContext().currentFont,
                                                 text, right - left, scale);
    gmMachine* machine = a_thread->GetMachine();
    gmTableObject* result = machine->AllocTableObject();
    for (size_t i = 0; i < ranges.size(); ++i) {
        gmTableObject* range = machine->AllocTableObject();
        range->Set(machine, "startIndex", gmVariable(static_cast<gmint>(ranges[i].start)));
        range->Set(machine, "length", gmVariable(static_cast<gmint>(ranges[i].length)));
        result->Set(machine, static_cast<int>(i), gmVariable(range));
    }
    a_thread->PushTable(result);
    return GM_OK;
}

gmFunctionEntry s_drawListLib[] = {
    {"reset", gmf_reset, nullptr},
    {"releaseReference", gmf_releaseReference, nullptr},
    {"nop", gmf_nop, nullptr},
    {"setDebugID", gmf_setDebugID, nullptr},
    {"callDrawList", gmf_callDrawList, nullptr},
    {"drawStaticSurface", gmf_drawStaticSurface, nullptr},
    {"drawShape", DC_gmf_drawShape, nullptr},
    {"setVertexShaderParam", gmf_setVertexShaderParam, nullptr},
    {"setFragmentShaderParam", gmf_setFragmentShaderParam, nullptr},
    {"hack_setFragmentShaderParam", gmf_hackSetFragmentShaderParam, nullptr},
    {"drawShapeWithTexture", DC_gmf_drawShapeWithTexture, nullptr},
    {"beginShape", gmf_Shape_beginShape, nullptr},
    {"plotVertex", gmf_Shape_plotVertexCurrent, nullptr},
    {"endShape", gmf_Shape_endShapeCurrent, nullptr},
    {"setupWorldView", DC_gmf_setupWorldView, nullptr},
    {"setupOrthoView", DC_gmf_setupOrthoView, nullptr},
    {"setupAspectRatioOrthoView", DC_gmf_setupAspectRatioOrthoView, nullptr},
    {"pushAttributes", DC_gmf_pushAttributes, nullptr},
    {"popAttributes", DC_gmf_popAttributes, nullptr},
    {"setAttrDepthTest", DC_gmf_setAttrDepthTest, nullptr},
    {"setAttrDepthWrite", DC_gmf_setAttrDepthWrite, nullptr},
    {"setAttrAlphaBlend", gmf_setAttrAlphaBlend, nullptr},
    {"setStencil", gmf_invalidStencilSetter, nullptr},
    {"setDefaultStencil", gmf_invalidStencilSetter, nullptr},
    {"setColourMask", DC_gmf_setColourMask, nullptr},
    {"setAttrStencil", DC_gmf_setAttrStencil, nullptr},
    {"setAttrDefaultStencil", DC_gmf_setAttrDefaultStencil, nullptr},
    {"setAttrCulling", DC_gmf_setAttrCulling, nullptr},
    {"setOrderTransparent", DC_gmf_setOrderTransparent, nullptr},
    {"setOrderAlphaTest", DC_gmf_setOrderAlphaTest, nullptr},
    {"setOrderLast", DC_gmf_setOrderLast, nullptr},
    {"setDistanceTextureRenderAttributes", DC_gmf_setDistanceTextureRenderAttributes, nullptr},
    {"setColour", gmf_DC_setColour_drawList, nullptr},
    {"setColourHSL", DrawList_SetColourHSL, nullptr},
    {"setColourWithLightnessShift", DrawList_SetColourWithLightnessShift, nullptr},
    {"setInterpolatedColour", DrawList_SetInterpolatedColour, nullptr},
    {"setColourRef", gmf_DC_setColourRef, nullptr},
    {"drawModTexture", DC_gmf_drawModTexture, nullptr},
    {"drawTextureByHandle", DC_gmf_drawTextureByHandle, nullptr},
    {"setTexture", DC_gmf_setTexture, nullptr},
    {"setTextureByHandle", DC_gmf_setTextureByHandle, nullptr},
    {"clearTexture", DC_gmf_clearTexture, nullptr},
    {"setTextureSubImg", DC_gmf_setTextureSubImg, nullptr},
    {"drawTexture", DC_gmf_drawTexture, nullptr},
    {"drawAnimation", DC_gmf_drawAnimation, nullptr},
    {"setFontRenderAttributes", DC_gmf_setFontRenderAttributes, nullptr},
    {"resetFontRenderAttributes", DC_gmf_resetFontRenderAttributes, nullptr},
    {"print", DC_gmf_print, nullptr},
    {"printTranslated", DC_gmf_printTranslated, nullptr},
    {"printUntranslated", DC_gmf_printUntranslated, nullptr},
    {"printArray", DC_gmf_printArray, nullptr},
    {"splitString", gmf_splitStringRetail, nullptr},
    {"splitStringMidWord", gmf_splitStringRetail, nullptr},
    {"pushMatrix", gmf_DC_pushMatrix, nullptr},
    {"popMatrix", gmf_DC_popMatrix, nullptr},
    {"translate", gmf_DC_translate, nullptr},
    {"rotate", gmf_DC_rotate, nullptr},
    {"rotateZ", gmf_DC_rotate, nullptr}, // 2D renderer -- rotateZ is the only rotation axis that means anything
    {"scale", gmf_DC_scale, nullptr},
    {"multMatrix", gmf_DC_multMatrix, nullptr},
    {"clear", DC_gmf_clear, nullptr},
};

void GM_CDECL DrawListGCDestruct(gmMachine* a_machine, gmUserObject* a_object) {
    delete (DrawListData*)a_object->m_user;
}

#if GM_USE_INCGC
bool GM_CDECL DrawListGCTrace(gmMachine* a_machine, gmUserObject* a_object,
                              gmGarbageCollector* a_gc, const int a_workLeftToGo,
                              int& a_workDone) {
    auto* data = static_cast<DrawListData*>(a_object->m_user);
    if (data && data->commandBuffer) {
        for (gmObject* object : data->commandBuffer->retainedObjects) {
            if (!object) continue;
            a_gc->GetNextObject(object);
            ++a_workDone;
        }
    }
    ++a_workDone;
    return true;
}
#else
void GM_CDECL DrawListGCMark(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    auto* data = static_cast<DrawListData*>(a_object->m_user);
    if (!data || !data->commandBuffer) return;
    for (gmObject* object : data->commandBuffer->retainedObjects) {
        if (object && object->NeedsMark(a_mark)) object->Mark(a_machine, a_mark);
    }
}
#endif

} // namespace

std::vector<RetailTextRange> SplitTextLikeRetail(const BitmapFont* a_font,
                                                  const std::string& a_text,
                                                  float a_width, float a_scale) {
    return SplitTextLikeRetailImpl(a_font, a_text, a_width, a_scale);
}

gmType RegisterDrawListType(gmMachine& a_machine) {
    g_drawListType = a_machine.CreateUserType("VMDRAWLIST");
    a_machine.RegisterTypeLibrary(g_drawListType, s_drawListLib,
                                   sizeof(s_drawListLib) / sizeof(s_drawListLib[0]));
#if GM_USE_INCGC
    a_machine.RegisterUserCallbacks(g_drawListType, DrawListGCTrace, DrawListGCDestruct, nullptr);
#else
    a_machine.RegisterUserCallbacks(g_drawListType, DrawListGCMark, DrawListGCDestruct, nullptr);
#endif
    return g_drawListType;
}

gmType GetDrawListType() { return g_drawListType; }

void PushNewDrawList(gmThread* a_thread, int a_width, int a_height) {
    DrawListData* data = new DrawListData();
    data->width = a_width;
    data->height = a_height;
    a_thread->PushNewUser(data, g_drawListType);
}

bool SetDrawListFontRenderAttributes(gmUserObject* a_drawListObj, float a_edge, float a_width) {
    if (!a_drawListObj || a_drawListObj->m_userType != g_drawListType) return false;
    GetDrawContext().fontEdge = a_edge < 0.0f ? 0.25f : 0.5f;
    // The native helper adds widened doubles, rounds the sum to float, then
    // multiplies by its single-precision 0.5 constant.
    GetDrawContext().fontWidth = static_cast<float>(
        static_cast<double>(a_width) + std::fabs(static_cast<double>(a_edge))) * 0.5f;
    GetDrawContext().distanceTextureDiscardLevel = GetDrawContext().fontEdge;
    GetDrawContext().distanceTextureSmoothLevel = GetDrawContext().fontWidth;
    return true;
}

void DrawAllPhysicsBodies(const std::vector<int>& a_nativeDrawnUids) {
    DrawPhysicsBodiesImmediate(a_nativeDrawnUids);
}
