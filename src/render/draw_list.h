#pragma once
#include "gmThread.h"
#include "gmMachine.h"
#include "draw_context.h"
#include <vector>
#include <functional>
#include <memory>
#include <string>
#include <cstddef>

class BitmapFont;

struct RetailTextRange {
    size_t start;
    size_t length;
};

// Retail DrawList text layout helper. Ranges use UTF-8 byte offsets.
std::vector<RetailTextRange> SplitTextLikeRetail(const BitmapFont* a_font,
                                                  const std::string& a_text,
                                                  float a_width, float a_scale);

gmType RegisterDrawListType(gmMachine& a_machine);
gmType GetDrawListType();

struct DrawListData {
    int width = 0;
    int height = 0;
    // Lower bound until all native work-buffer allocations are accounted for.
    size_t knownWorkBytes = 0;
    bool workOverflowReported = false;
    // Retail draw-list constructor initializes native +0x30 to 0x200000ff.
    // Order setters replace its pass tier and quantized Z component.
    unsigned int orderKey = 0x200000ffu;
    struct CommandBuffer {
        // Native list +0x10, shared with any recorded callDrawList references.
        bool useSelectionFragmentProgram = false;
        std::vector<std::function<void()>> commands;
        // Strong GC roots for objects referenced by recorded native commands
        // whose retail payload stores a live raw pointer (e.g. opcode 0x0c).
        std::vector<gmObject*> retainedObjects;
    };
    std::shared_ptr<CommandBuffer> commandBuffer =
        std::make_shared<CommandBuffer>();
};

void AccountKnownDrawListWork(gmThread* a_thread, size_t a_bytes, size_t a_alignment = 1);

struct DrawListSubmission {
    std::shared_ptr<DrawListData::CommandBuffer> commandBuffer;
    unsigned int orderKey = 0x200000ffu;
    std::string debugLabel;
};

// Returns the drawList this native call's receiver is, if it was made
// through an explicit instance (`someList.pushMatrix()`) rather than the
// bare `Video.pushMatrix()` form -- the signal every function shared
// between Video and drawList (draw_context.cpp/shape_bindings.cpp) uses to
// decide whether to defer (push a replay closure onto the instance's own
// command list) or execute immediately.
DrawListData* RecordingTarget(gmThread* a_thread);

// Runs every command recorded on a_data, in order, against whatever the
// CURRENT DrawContext/transform state is right now -- this is the actual
// "draw" moment for anything built via a real drawList instance.
// Recursion-safe: a_data's own commands can themselves be a nested
// callDrawList() replay closure.
void ReplayDrawList(DrawListData* a_data);
void ReplayDrawList(const std::shared_ptr<DrawListData::CommandBuffer>& a_buffer);
DrawListSubmission CaptureDrawListSubmission(DrawListData* a_list,
                                               const char* a_debugLabel = nullptr);

// Retail's frame renderer sorts each queued set of native draw-list pointers
// by the unsigned order key at native DrawList+0x30 before replaying it.
void ReplayDrawListsInOrder(std::vector<DrawListSubmission>& a_lists, bool a_sort = true);
void BeginDrawListFrame();
void MarkDrawListEntityBegin();
void MarkDrawListEntityEnd();
void ReplayDrawListFrame();

void PushNewDrawList(gmThread* a_thread, int a_width, int a_height);

// Lets native FONTHELPER_* stand-ins (see video_bindings.cpp) drive a
// drawList's font-render attributes the same way the real
// drawList.setFontRenderAttributes(edge,width) binding does, without going
// through a GM call. Returns false if a_drawListObj isn't really a drawList.
bool SetDrawListFontRenderAttributes(gmUserObject* a_drawListObj, float a_edge, float a_width);

// Opt-in debug overlay (GE3_PHYSICS_DEBUG_DRAW=1) -- flat bounding-box
// fills for every live Box2D body/fixture plus diamond markers for
// entities with no body, an invented visual for verifying physics/
// position state, NOT real retail output. a_nativeDrawnUids is the list
// of entity uids that already drew themselves for real THIS frame (see
// main.cpp's unconditional DrawEntitiesWithNativeDrawHook() call), so the
// marker overlay only fills in entities that didn't.
void DrawAllPhysicsBodies(const std::vector<int>& a_nativeDrawnUids);
