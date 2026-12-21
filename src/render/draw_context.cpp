#include "draw_context.h"
#include "draw_list.h"
#include "print_array_buffer.h"
#include "distance_attributes.h"
#include "../core/engine_context.h"
#include "../core/system_config.h"
#include "../core/retail_math.h"
#include "renderer.h"
#include "plural_format.h"
#include "../core/save_data.h"
#include "../core/strict_calls.h"
#include "../bindings/colour_bindings.h"
#include "../bindings/texture_bindings.h"
#include "../bindings/video_bindings.h"
#include "../bindings/vector2d_bindings.h"
#include "../bindings/matrix4_bindings.h"
#include "../bindings/shape_bindings.h"
#include "gmTableObject.h"
#include "gmStringObject.h"
#include <functional>
#include <algorithm>
#include <cmath>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>

DrawContext& GetDrawContext() {
    static DrawContext ctx;
    return ctx;
}

int DC_RecordOrRun(gmThread* a_thread, std::function<void()> a_apply) {
    if (DrawListData* rec = RecordingTarget(a_thread)) { rec->commandBuffer->commands.push_back(std::move(a_apply)); return GM_OK; }
    a_apply();
    return GM_OK;
}

static std::optional<std::string> ResolveDrawTexturePath(const char* a_path, int a_area) {
    EngineContext& ctx = GetEngineContext();
    if (a_area == 1 && ctx.fileHelper) return ResolveTextureAssetPath(a_path, a_area);
    std::string fullPath;
    if (a_area == 0) fullPath = SaveData::Dir() + "/" + a_path;
    else if (a_area == 2) fullPath = a_path;
    else return std::nullopt;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(std::filesystem::u8path(fullPath), ec) || ec) return std::nullopt;
    return fullPath;
}

static float RetailFloatOrInt(gmThread* a_thread, int a_index) {
    const gmVariable& value = a_thread->Param(a_index);
    return value.m_type == GM_FLOAT
        ? value.m_value.m_float : static_cast<float>(value.m_value.m_int);
}

int GM_CDECL DC_gmf_pushAttributes(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        DrawContext& ctx = GetDrawContext();
        ctx.attrStack.push_back({ctx.depthTest, ctx.depthWrite, ctx.colourMask, ctx.depthCompareIndex,
                                  ctx.stencilFunc, ctx.stencilRef,
                                  ctx.stencilSfail, ctx.stencilDpfail, ctx.stencilDppass,
                                  ctx.culling});
    });
}

int GM_CDECL DC_gmf_popAttributes(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        DrawContext& ctx = GetDrawContext();
        if (ctx.attrStack.empty()) return; // unbalanced pop -- leniently ignored, matches this codebase's convention
        DrawContext::Attrs a = ctx.attrStack.back();
        ctx.attrStack.pop_back();

        ctx.depthTest = a.depthTest;
        ctx.depthCompareIndex = a.depthCompareIndex;
        ctx.depthWrite = a.depthWrite;
        ctx.colourMask = a.colourMask;
        ctx.stencilFunc = a.stencilFunc;
        ctx.stencilRef = a.stencilRef;
        ctx.stencilSfail = a.stencilSfail;
        ctx.stencilDpfail = a.stencilDpfail;
        ctx.stencilDppass = a.stencilDppass;
        ctx.culling = a.culling;

        Renderer* renderer = GetEngineContext().renderer;
        renderer->SetDepthTestCompareIndex(ctx.depthCompareIndex);
        renderer->SetDepthWrite(ctx.depthWrite);
        renderer->SetColourMask(ctx.colourMask);
        renderer->SetStencilFunc(ctx.stencilFunc, ctx.stencilRef);
        renderer->SetStencilOp(ctx.stencilSfail, ctx.stencilDpfail, ctx.stencilDppass);
        renderer->SetCulling(ctx.culling);
    });
}

int GM_CDECL DC_gmf_setAttrDepthTest(gmThread* a_thread) {
    const int enabled = a_thread->GetNumParams() ? a_thread->Param(0).m_value.m_int : 0;
    return DC_RecordOrRun(a_thread, [enabled] {
        DrawContext& ctx = GetDrawContext();
        ctx.depthTest = (enabled != 0);
        ctx.depthCompareIndex = ctx.depthTest ? 2 : 7;
        Renderer* renderer = GetEngineContext().renderer;
        renderer->SetDepthTestCompareIndex(ctx.depthCompareIndex);
        renderer->SetDepthWrite(ctx.depthWrite);
    });
}

int GM_CDECL DC_gmf_setAttrDepthWrite(gmThread* a_thread) {
    const int enabled = a_thread->GetNumParams() ? a_thread->Param(0).m_value.m_int : 1;
    return DC_RecordOrRun(a_thread, [enabled] {
        DrawContext& ctx = GetDrawContext();
        ctx.depthWrite = (enabled != 0);
        Renderer* renderer = GetEngineContext().renderer;
        renderer->SetDepthTestCompareIndex(ctx.depthCompareIndex);
        renderer->SetDepthWrite(ctx.depthWrite);
    });
}

int GM_CDECL DC_gmf_setAttrCulling(gmThread* a_thread) {
    const int mode = a_thread->GetNumParams() ? a_thread->Param(0).m_value.m_int : 0;
    return DC_RecordOrRun(a_thread, [mode] {
        DrawContext& ctx = GetDrawContext();
        ctx.culling = mode;
        GetEngineContext().renderer->SetCulling(ctx.culling);
    });
}

unsigned int RetailDrawOrderKey(const gmVariable& value, bool transparent) {
    float z;
    static_assert(sizeof(z) == sizeof(value.m_value.m_int));
    std::memcpy(&z, &value.m_value.m_int, sizeof(z));
    const int32_t converted = RetailMath::Fctiwz(z * 33.333335876464844f);
    const uint32_t bits = transparent ? static_cast<uint32_t>(converted) + 0xff00u
                                      : 0xffu - static_cast<uint32_t>(converted);
    int32_t signedValue;
    std::memcpy(&signedValue, &bits, sizeof(signedValue));
    const uint32_t clamped = static_cast<uint32_t>(std::clamp(signedValue, 0, 0xffff));
    return (transparent ? 0x30000000u : 0x20000000u) | (clamped & 0xfffu);
}

int GM_CDECL DC_gmf_setOrderTransparent(gmThread* a_thread) {
    DrawListData* list = RecordingTarget(a_thread);
    if (!list) return GM_EXCEPTION;
    if (a_thread->GetNumParams() < 1) return GM_EXCEPTION;
    list->orderKey = RetailDrawOrderKey(a_thread->Param(0), true);
    return GM_OK;
}

int GM_CDECL DC_gmf_setOrderAlphaTest(gmThread* a_thread) {
    DrawListData* list = RecordingTarget(a_thread);
    if (!list) return GM_EXCEPTION;
    if (a_thread->GetNumParams() < 1) return GM_EXCEPTION;
    list->orderKey = RetailDrawOrderKey(a_thread->Param(0), false);
    return GM_OK;
}

int GM_CDECL DC_gmf_setOrderLast(gmThread* a_thread) {
    DrawListData* list = RecordingTarget(a_thread);
    if (!list) return GM_EXCEPTION;
    list->orderKey = (list->orderKey & 0xcfffffffu) | 0x30000000u;
    return GM_OK;
}

int GM_CDECL DC_gmf_setDistanceTextureRenderAttributes(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    const float nearValue = RetailFloatOrInt(a_thread, 0);
    const float farValue = RetailFloatOrInt(a_thread, 1);
    const auto attributes = RetailDistanceRenderAttributes(-nearValue, farValue);
    const float discardLevel = attributes.discardLevel;
    const float smoothLevel = attributes.smoothLevel;
    return DC_RecordOrRun(a_thread, [discardLevel, smoothLevel] {
        DrawContext& ctx = GetDrawContext();
        ctx.distanceTextureEnabled = true;
        ctx.distanceTextureDiscardLevel = discardLevel;
        ctx.distanceTextureSmoothLevel = smoothLevel;
        ctx.fontEdge = discardLevel;
        ctx.fontWidth = smoothLevel;
    });
}

int GM_CDECL DC_gmf_setColourMask(gmThread* a_thread) {
    const int enabled = a_thread->GetNumParams() ? a_thread->Param(0).m_value.m_int : 1;
    return DC_RecordOrRun(a_thread, [enabled] {
        DrawContext& ctx = GetDrawContext();
        ctx.colourMask = (enabled != 0);
        GetEngineContext().renderer->SetColourMask(ctx.colourMask);
    });
}

int GM_CDECL DC_gmf_setAttrStencil(gmThread* a_thread) {
    int n = a_thread->GetNumParams();
    GM_CHECK_NUM_PARAMS(3);
    // Retail copies each GM argument's payload word directly into opcode
    // 0x22; it does not validate the type tag or convert floats to ints.
    // Read the union payload so malformed-but-accepted script calls retain
    // the same native behavior.
    const int func = a_thread->Param(0).m_value.m_int;
    int sfail = 1, dpfail = 1, dppass, ref;
    if (n == 5) {
        sfail = a_thread->Param(1).m_value.m_int;
        dpfail = a_thread->Param(2).m_value.m_int;
        dppass = a_thread->Param(3).m_value.m_int;
        ref = a_thread->Param(4).m_value.m_int;
    } else if (n == 3) {
        // One op value is copied into all three operation fields.
        sfail = dpfail = dppass = a_thread->Param(1).m_value.m_int;
        ref = a_thread->Param(2).m_value.m_int;
    } else {
        // Retail returns -1 for any count other than 3 or 5.
        return GM_EXCEPTION;
    }
    AccountKnownDrawListWork(a_thread, 24);
    return DC_RecordOrRun(a_thread, [func, sfail, dpfail, dppass, ref] {
        DrawContext& ctx = GetDrawContext();
        ctx.stencilFunc = func; ctx.stencilRef = ref;
        ctx.stencilSfail = sfail; ctx.stencilDpfail = dpfail; ctx.stencilDppass = dppass;
        Renderer* renderer = GetEngineContext().renderer;
        renderer->SetStencilFunc(ctx.stencilFunc, ctx.stencilRef);
        renderer->SetStencilOp(ctx.stencilSfail, ctx.stencilDpfail, ctx.stencilDppass);
    });
}

int GM_CDECL DC_gmf_setAttrDefaultStencil(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        // Retail opcode 0x23 resets the GPU stencil state without changing
        // the descriptor saved by a later pushAttributes call.
        GetEngineContext().renderer->SetDefaultStencil();
    });
}

static float RetailSetColourScalar(gmThread* a_thread, int a_index) {
    const gmVariable& value = a_thread->Param(a_index);
    return value.m_type == GM_FLOAT
        ? value.m_value.m_float
        : static_cast<float>(value.m_value.m_int);
}

int GM_CDECL gmf_DC_setColour_drawList(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    float r, g, b, alpha = 1.0f;
    if (count == 1 || count == 2) {
        if (!ResolveColourRGB(a_thread, a_thread->Param(0), r, g, b)) {
            if (a_thread->ParamType(0) != GM_STRING) return GM_EXCEPTION;
            r = g = b = 0.0f;
        }
        if (count == 2) alpha = RetailSetColourScalar(a_thread, 1);
    } else if (count == 3 || count == 4) {
        r = RetailSetColourScalar(a_thread, 0);
        g = RetailSetColourScalar(a_thread, 1);
        b = RetailSetColourScalar(a_thread, 2);
        if (count == 4) alpha = RetailSetColourScalar(a_thread, 3);
    } else {
        return GM_EXCEPTION;
    }
    AccountKnownDrawListWork(a_thread, 16);
    return DC_RecordOrRun(a_thread, [r, g, b, alpha] {
        GetEngineContext().renderer->SetColour(r, g, b, alpha);
    });
}
// Verification: DrawList.setColourRef wrapper 0x7ebac accepts exactly 1/2
// args. Arg 0 resolves a live int-ID, string-name, or COLOUR reference; arg 1
// when present becomes alpha (float payload, otherwise signed integer payload).
// Each valid call appends opcode 0x0c with {RGB pointer, alpha}; replay reads
// the referenced RGB then. COLOUR references are rooted on the drawList until
// reset/destruction so their data remains live for every replay.
int GM_CDECL gmf_DC_setColourRef(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    if (count != 1 && count != 2) return GM_EXCEPTION;

    const gmVariable& colourRef = a_thread->Param(0);
    const float alpha = count == 2 ? RetailSetColourScalar(a_thread, 1) : 1.0f;
    DrawListData* target = RecordingTarget(a_thread);
    if (!target) return GM_EXCEPTION;

    if (colourRef.m_type == GM_INT) {
        const int id = colourRef.m_value.m_int;
        const void* reference = GetColourManagerReferenceByID(id);
        if (!reference) return GM_EXCEPTION;
        target->commandBuffer->commands.emplace_back([reference, alpha] {
            float r, g, b;
            if (ReadColourManagerReference(reference, r, g, b))
                GetEngineContext().renderer->SetColour(r, g, b, alpha);
        });
        return GM_OK;
    }

    if (colourRef.m_type == GM_STRING) {
        auto* stringObject = static_cast<gmStringObject*>(
            a_thread->GetMachine()->GetObject(colourRef.m_value.m_ref));
        if (!stringObject) return GM_EXCEPTION;
        const std::string name = stringObject->GetString();
        const void* reference = GetColourManagerReferenceByName(name);
        if (!reference) return GM_EXCEPTION;
        target->commandBuffer->commands.emplace_back([reference, alpha] {
            float r, g, b;
            if (ReadColourManagerReference(reference, r, g, b))
                GetEngineContext().renderer->SetColour(r, g, b, alpha);
        });
        return GM_OK;
    }

    if (colourRef.m_type == g_colourType) {
        gmObject* object = a_thread->GetMachine()->GetObject(colourRef.m_value.m_ref);
        float r, g, b;
        if (!GetColourObjectRGB(object, r, g, b)) return GM_EXCEPTION;
        target->commandBuffer->commands.emplace_back([object, alpha] {
            float r, g, b;
            if (GetColourObjectRGB(object, r, g, b))
                GetEngineContext().renderer->SetColour(r, g, b, alpha);
        });
        target->commandBuffer->retainedObjects.push_back(object);
        return GM_OK;
    }

    return GM_EXCEPTION;
}

int GM_CDECL DC_gmf_setFontRenderAttributes(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    const float edge = RetailFloatOrInt(a_thread, 0);
    const float width = RetailFloatOrInt(a_thread, 1);
    const auto attributes = RetailDistanceRenderAttributes(edge, width);
    const float storedEdge = attributes.discardLevel;
    const float storedWidth = attributes.smoothLevel;
    return DC_RecordOrRun(a_thread, [storedEdge, storedWidth] {
        DrawContext& ctx = GetDrawContext();
        ctx.fontEdge = storedEdge;
        ctx.fontWidth = storedWidth;
        ctx.distanceTextureDiscardLevel = storedEdge;
        ctx.distanceTextureSmoothLevel = storedWidth;
    });
}

int GM_CDECL DC_gmf_resetFontRenderAttributes(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        DrawContext& ctx = GetDrawContext();
        ctx.fontEdge = 0.5f;
        ctx.fontWidth = 0.45f;
        ctx.distanceTextureEnabled = false;
        ctx.distanceTextureDiscardLevel = 0.5f;
        ctx.distanceTextureSmoothLevel = 0.45f;
    });
}

namespace {

std::string ResolveFormatArg(gmMachine* a_machine, const gmVariable& a_arg) {
    char buf[256];
    if (a_arg.m_type == GM_STRING) {
        gmStringObject* object = static_cast<gmStringObject*>(
            a_machine->GetObject(a_arg.m_value.m_ref));
        return object ? object->GetString() : std::string();
    }
    if (a_arg.m_type == GM_INT || a_arg.m_type == GM_FLOAT) {
        return a_arg.AsString(a_machine, buf, sizeof(buf));
    }
    if (a_arg.m_type == GM_TABLE) {
        gmTableObject* t = (gmTableObject*)a_machine->GetObject(a_arg.m_value.m_ref);
        gmVariable inner = t->Get(a_machine, "untranslated");
        if (inner.m_type != GM_STRING) inner = t->Get((gmint)0);
        if (inner.m_type == GM_STRING) return inner.AsString(a_machine, buf, sizeof(buf));
        if (inner.m_type == GM_INT || inner.m_type == GM_FLOAT) return inner.AsString(a_machine, buf, sizeof(buf));
    }
    return std::string();
}

std::string SubstituteFormatArgs(const std::string& a_fmt, const std::vector<std::string>& a_args) {
    return FormatRetailArguments(a_fmt, a_args);
}

void AKindFix(std::string& a_text) {
	 // Fixing a "typo" in the credits...
    constexpr char kOldName[] = "Jonathan Mak";
    constexpr char kNewName[] = "Jessica Mak";
    size_t at = 0;
    while ((at = a_text.find(kOldName, at)) != std::string::npos) {
        a_text.replace(at, sizeof(kOldName) - 1, kNewName);
        at += sizeof(kNewName) - 1;
    }
}

bool ResolveChoiceFormatValue(gmMachine* machine, const gmVariable& value,
                              bool translate, std::string& output, int depth) {
    if (depth > 128) return false;
    if (value.m_type == GM_STRING) {
        auto* text = static_cast<gmStringObject*>(machine->GetObject(value.m_value.m_ref));
        if (!text) return false;
        output = text->GetString();
        if (translate && GetEngineContext().localization)
            output = GetEngineContext().localization->Translate(output);
        LimitRetailChoiceSource(output);
        return true;
    }
    if (value.m_type == GM_INT) {
        output = std::to_string(value.m_value.m_int);
        return true;
    }
    if (value.m_type != GM_TABLE) return false;
    auto* table = static_cast<gmTableObject*>(machine->GetObject(value.m_value.m_ref));
    if (!table) return false;
    const gmVariable untranslated = table->Get(machine, "untranslated");
    if (table->Count() == 1 && untranslated.m_type == GM_STRING)
        return ResolveChoiceFormatValue(machine, untranslated, false, output, depth + 1);
    const gmVariable first = table->Get((gmint)0);
    if (first.m_type == GM_INT) {
        std::string format;
        if (!ResolveChoiceFormatValue(machine, table->Get((gmint)1), translate, format, depth + 1))
            return false;
        output = FormatRetailIntegerChoice(first.m_value.m_int, format);
        return true;
    }
    std::string format;
    if (!ResolveChoiceFormatValue(machine, first, translate, format, depth + 1)) return false;
    std::vector<std::string> args;
    std::vector<bool> available;
    for (int i = 1; i < table->Count(); ++i) {
        std::string arg;
        const bool resolved = ResolveChoiceFormatValue(machine, table->Get((gmint)i),
                                                       translate, arg, depth + 1);
        args.push_back(std::move(arg));
        available.push_back(resolved);
    }
    bool unresolved = false;
    output = FormatRetailArguments(format, args, &available, &unresolved);
    return !unresolved;
}

// Retail's table resolver treats an integer at index zero as the selector
// for the range-formatted text at index one.
bool ResolveIntegerChoice(gmMachine* machine, gmTableObject* table,
                          bool translate, std::string& output) {
    const gmVariable value = table->Get((gmint)0);
    if (value.m_type != GM_INT) return false;
    std::string format;
    if (!ResolveChoiceFormatValue(machine, table->Get((gmint)1), translate, format, 0))
        return false;
    output = FormatRetailIntegerChoice(value.m_value.m_int, format);
    return true;
}

std::vector<std::string> WrapText(const BitmapFont& a_font, const std::string& a_text, float a_scale, float a_wrapWidth) {
    std::vector<std::string> lines;
    const std::vector<RetailTextRange> ranges =
        SplitTextLikeRetail(&a_font, a_text, a_wrapWidth, a_scale);
    lines.reserve(ranges.size());
    for (const RetailTextRange& range : ranges)
        lines.push_back(a_text.substr(range.start, range.length));
    return lines;
}

int PrintImpl(gmThread* a_thread, bool a_translate) {
    int n = a_thread->GetNumParams();
    GM_CHECK_NUM_PARAMS(4);

    auto isPosition = [](const gmVariable& v) { return v.m_type == GM_INT || v.m_type == GM_FLOAT; };
    int numLeading = 0;
    while (numLeading < n && isPosition(a_thread->Param(numLeading))) ++numLeading;
    if (numLeading < 2 || numLeading > 4 || numLeading >= n) {
        GM_EXCEPTION_MSG("print: expecting a string text argument");
        return GM_EXCEPTION;
    }

    int idx = 0;
    auto coordinate = [a_thread](int index) {
        const gmVariable value = a_thread->Param(index);
        return value.m_type == GM_FLOAT ? value.m_value.m_float : 0.0f;
    };
    float leftOrX = coordinate(idx++);
    bool hasBounds = (numLeading == 4);
    float rightBound = 0.0f;
    if (hasBounds) rightBound = coordinate(idx++);
    float y = coordinate(idx++);
    float localZ = 0.0f;
    if (numLeading >= 3) localZ = coordinate(idx++);

    int textIdx = idx++;
    std::string text;
    bool textAlreadyResolved = false;
    const gmVariable& textParam = a_thread->Param(textIdx);
    if (textParam.m_type == GM_STRING) {
        gmStringObject* object = static_cast<gmStringObject*>(
            a_thread->GetMachine()->GetObject(textParam.m_value.m_ref));
        if (object) text = object->GetString();
    } else if (textParam.m_type == GM_TABLE) {
        gmTableObject* textTable = (gmTableObject*)a_thread->GetMachine()->GetObject(textParam.m_value.m_ref);
        if (!textTable) {
            GM_EXCEPTION_MSG("print: invalid text table");
            return GM_EXCEPTION;
        }
        textAlreadyResolved = ResolveIntegerChoice(a_thread->GetMachine(), textTable,
                                                   a_translate, text);
        gmVariable inner = textTable->Get(a_thread->GetMachine(), "untranslated");
        bool isUntranslatedWrapper = (inner.m_type == GM_STRING);
        if (!isUntranslatedWrapper && !textAlreadyResolved) inner = textTable->Get((gmint)0);
        if (!textAlreadyResolved && inner.m_type == GM_STRING) {
            gmStringObject* object = static_cast<gmStringObject*>(
                a_thread->GetMachine()->GetObject(inner.m_value.m_ref));
            if (object) text = object->GetString();
        }
        // {fmt, arg1, arg2, ...} substitution table -- see
        // SubstituteFormatArgs's header comment. Only the bare-positional
        // form carries args this way (an {untranslated=str} wrapper is
        // always a single resolved value, never a format string), and
        // only when there's actually a %N in the text to fill.
        if (!textAlreadyResolved && !isUntranslatedWrapper && text.find('%') != std::string::npos) {
            std::vector<std::string> args;
            for (gmint i = 1; ; ++i) {
                gmVariable argVar = textTable->Get(i);
                if (argVar.m_type == GM_NULL) break;
                args.push_back(ResolveFormatArg(a_thread->GetMachine(), argVar));
            }
            if (!args.empty()) text = SubstituteFormatArgs(text, args);
        }
    } else {
        GM_EXCEPTION_MSG("print: expecting a string text argument");
        return GM_EXCEPTION;
    }
    float scale = (idx < n) ? a_thread->ParamFloatOrInt(idx++, 1.0f) : 1.0f;
    int align = (idx < n) ? a_thread->ParamInt(idx++, 0) : 0;
    gmVariable printInfo = (idx < n) ? a_thread->Param(idx++) : gmVariable::s_null;

    // PRINTINFO.shouldDraw=false is the script API's measurement-only mode
    // (e.g. DrawBubble measures its button caption before positioning it).
    // Keep text metrics and the PRINTINFO out-parameters below, but do not
    // enqueue glyphs for this pass. Without this check, the measuring print
    // leaks a duplicate button icon/text at the current matrix origin.
    bool shouldDrawText = true;
    if (printInfo.m_type == GM_TABLE) {
        gmTableObject* table = static_cast<gmTableObject*>(
            a_thread->GetMachine()->GetObject(printInfo.m_value.m_ref));
        const gmVariable drawFlag = table->Get(a_thread->GetMachine(), "shouldDraw");
        if (drawFlag.m_type == GM_INT && drawFlag.m_value.m_int == 0) {
            shouldDrawText = false;
        } else if (drawFlag.m_type == GM_FLOAT && drawFlag.m_value.m_float == 0.0f) {
            shouldDrawText = false;
        }
    }

    // Resolve the (left, right, y, z) bounds form into a single anchor x
    // now that align is known -- see this function's leading-numerics
    // comment above. The 2/3-numeric direct (x,[y],[z]) forms already hand
    // us the correct alignment-relative anchor as-is (the caller picked x
    // themselves), so only the 4-numeric bounds form needs this.
    float x = leftOrX;
    float wrapWidth = 0.0f;
    bool hasWrapWidth = hasBounds;
    if (hasBounds) {
        wrapWidth = rightBound - leftOrX;
        if (align == 2) x = std::fma(0.5f, wrapWidth, leftOrX); // TEXTALIGN_CENTER
        else if (align == 1) x = rightBound;                     // TEXTALIGN_RIGHT
        // TEXTALIGN_LEFT (0) or unrecognised: x stays leftOrX, already correct.
    }

    // x/y stay in LOCAL (pre-transform) space here -- BitmapFont::DrawText
    // now does the pushMatrix/translate/rotate/scale transform itself, per
    // glyph corner, so text drawn inside a rotateZ() block actually
    // rotates instead of only its anchor point moving (see DrawText's
    // header comment; this used to call DC_TransformPoint once here and
    // hand DrawText an already-world-space x,y, which is exactly the
    // "anchor moves, glyphs stay axis-aligned" bug). z is unaffected by
    // rotation -- still accumulated from the transform stack the same way
    // DC_gmf_translate does. Read at DRAW time (inside the deferred lambda
    // below), not here -- see this function's DC_RecordOrRun call for why:
    // a recorded print() must see whatever transform is ambient when it's
    // actually replayed, not whatever it was when the list was built.

    // Retail text helper 0x40650 advances wrapped lines by this constant.
    constexpr float kLineSpacing = 1.13f;
    float heightConsumed = 0.0f;

    EngineContext& engineCtx = GetEngineContext();
    if (engineCtx.currentFont) {
        std::string drawn = (a_translate && !textAlreadyResolved && engineCtx.localization)
            ? engineCtx.localization->Translate(text)
            : std::string(text);
        AKindFix(drawn);

        // A negative width disables soft wrapping while preserving explicit
        // CR/LF/caret breaks. Retail print handles those even without bounds.
        std::vector<std::string> lines = WrapText(
            *engineCtx.currentFont, drawn,
            scale, hasWrapWidth && wrapWidth > 0.0f ? wrapWidth : -1.0f);
        const bool explicitBreak = drawn.find('\n') != std::string::npos ||
            drawn.find('^') != std::string::npos ||
            drawn.find("<BR>") != std::string::npos ||
            drawn.find("<br>") != std::string::npos;
        const bool multiline = lines.size() > 1 || explicitBreak;
        heightConsumed = lines.size() > 1 || explicitBreak
            ? static_cast<float>(lines.size()) * scale * kLineSpacing : scale;

        // The actual glyph draws -- deferred if this print() was called on
        // a real drawList instance (see DC_RecordOrRun), so a cached
        // sub-list's text redraws every time it's replayed instead of only
        // once at build time.
        BitmapFont* font = engineCtx.currentFont;
        Renderer* renderer = engineCtx.renderer;
        if (shouldDrawText) {
            DC_RecordOrRun(a_thread, [font, renderer, lines, x, y, localZ, scale, align, multiline] {
                DrawContext& ctx2 = GetDrawContext();
                const DrawContext::Mat& top = ctx2.Top();
                float z = top.z + localZ;
                // GE3_TEXT_DIAG=1 -- report every glyph draw with the world
                // position it actually lands at. Diagnostic for "no text on
                // screen": distinguishes "print never runs" from "print runs
                // but draws off-camera" (e.g. an entity left at the world
                // origin), which look identical on a screenshot.
                if (getenv("GE3_TEXT_DIAG")) {
                    float wx, wy;
                    DC_TransformPoint(top, x, y, wx, wy);
                    Renderer* r = GetEngineContext().renderer;
                    std::fprintf(stderr, "[text] '%s' world(%.2f,%.2f) z=%.2f scale=%.3f cam(%.2f,%.2f)\n",
                                 lines.empty() ? "" : lines[0].c_str(), wx, wy, z, scale,
                                 r ? r->GetCameraX() : 0.0f, r ? r->GetCameraY() : 0.0f);
                }
                float lineY = y;
                for (size_t i = 0; i < lines.size(); ++i) {
                    const std::string& line = lines[i];
                    // The retail parser appends one space to the whole input.
                    const bool lastLine = i + 1 == lines.size();
                    const float lineWidth = font->MeasureRetailPrintWidth(line, scale, lastLine,
                                                                          lastLine && multiline);
                    float lineX = x;
                    if (align == 2) lineX = std::fma(-0.5f, lineWidth, lineX);
                    else if (align == 1) lineX -= lineWidth;
                    font->DrawText(*renderer, line, lineX, lineY, scale, 0, ctx2.fontEdge, ctx2.fontWidth,
                                    top.a, top.b, top.c, top.d, top.e, top.f, z);
                    lineY -= scale * kLineSpacing; // LOCAL space: each subsequent line sits lower before rotation is applied
                }
            });
        }

        float maxHalfWidth = 0.0f;
        for (size_t i = 0; i < lines.size(); ++i) {
            maxHalfWidth = std::max(maxHalfWidth,
                font->MeasureRetailPrintWidth(lines[i], scale, i + 1 == lines.size(),
                                              i + 1 == lines.size() && multiline) * 0.5f);
        }

        // Retail line helper 0x3f4b8 uses an ascent of one scale unit and
        // a descent of 0.1. Unwrapped width includes the parser's trailing space glyph.
        if (printInfo.m_type == GM_TABLE) {
            gmTableObject* table = (gmTableObject*)a_thread->GetMachine()->GetObject(printInfo.m_value.m_ref);
            float halfWidth = maxHalfWidth;
            float left = x, right = x;
            if (align == 2 /* TEXTALIGN_CENTER, see constants_bindings.cpp */) { left = x - halfWidth; right = x + halfWidth; }
            else if (align == 1 /* TEXTALIGN_RIGHT */) { left = x - halfWidth * 2.0f; right = x; }
            else { left = x; right = x + halfWidth * 2.0f; }
            float bottomOfLastLine = lines.empty() ? y :
                y - (float)(lines.size() - 1) * scale * kLineSpacing - scale * 0.1f;
            table->Set(a_thread->GetMachine(), "top", gmVariable(lines.empty() ? y : y + scale));
            table->Set(a_thread->GetMachine(), "bottom", gmVariable(bottomOfLastLine));
            table->Set(a_thread->GetMachine(), "left", gmVariable(left));
            table->Set(a_thread->GetMachine(), "right", gmVariable(right));
            table->Set(a_thread->GetMachine(), "numLines", gmVariable((gmint)lines.size()));
        }
    }
    a_thread->PushFloat(heightConsumed);
    return GM_OK;
}

int PrintArrayImpl(gmThread* a_thread) {
    int n = a_thread->GetNumParams();
    GM_CHECK_NUM_PARAMS(5);

    auto isPosition = [](const gmVariable& v) { return v.m_type == GM_INT || v.m_type == GM_FLOAT; };
    int numLeading = 0;
    while (numLeading < n && isPosition(a_thread->Param(numLeading))) ++numLeading;
    if (numLeading < 2 || numLeading > 4 || numLeading >= n) {
        GM_EXCEPTION_MSG("printArray: expecting a table argument after the leading position numbers");
        return GM_EXCEPTION;
    }

    int idx = 0;
    // Retail's shared text-argument parser defaults integer coordinates to 0.
    auto coordinate = [a_thread](int index) {
        const gmVariable value = a_thread->Param(index);
        return value.m_type == GM_FLOAT ? value.m_value.m_float : 0.0f;
    };
    float leftOrX = coordinate(idx++);
    bool hasBounds = (numLeading == 4);
    float rightBound = 0.0f;
    if (hasBounds) rightBound = coordinate(idx++);
    float y = coordinate(idx++);
    float localZ = 0.0f;
    if (numLeading >= 3) localZ = coordinate(idx++);

    gmVariable arrayParam = a_thread->Param(idx++);
    if (arrayParam.m_type != GM_TABLE) {
        GM_EXCEPTION_MSG("printArray: expecting a table argument after the leading position numbers");
        return GM_EXCEPTION;
    }
    gmTableObject* arrTable = static_cast<gmTableObject*>(
        a_thread->GetMachine()->GetObject(arrayParam.m_value.m_ref));
    if (!arrTable) return GM_EXCEPTION;
    float scale = (idx < n) ? a_thread->ParamFloatOrInt(idx++, 1.0f) : 1.0f;
    int align = (idx < n) ? a_thread->ParamInt(idx++, 0) : 0;
    gmVariable printInfo = (idx < n) ? a_thread->Param(idx++) : gmVariable::s_null;

    std::string text;
    EngineContext& engineCtx = GetEngineContext();
    // The retail wrapper walks the table's occupied nodes, including sparse
    // and non-integer keys, in GameMonkey's table iteration order.
    gmTableIterator iterator;
    std::string previousItem;
    bool havePreviousItem = false;
    for (gmTableNode* node = arrTable->GetFirst(iterator); node;
         node = arrTable->GetNext(iterator)) {
        const gmVariable& elem = node->m_value;
        std::string item;
        bool reusedPreviousItem = false;
        bool itemAlreadyResolved = false;
        if (elem.m_type == GM_STRING) {
            gmStringObject* object = static_cast<gmStringObject*>(
                a_thread->GetMachine()->GetObject(elem.m_value.m_ref));
            if (object) item = object->GetString();
        } else if (elem.m_type == GM_TABLE) {
            // printArray uses the same format-table convention as print.
            gmTableObject* itemTable = static_cast<gmTableObject*>(
                a_thread->GetMachine()->GetObject(elem.m_value.m_ref));
            if (itemTable) {
                itemAlreadyResolved = ResolveIntegerChoice(a_thread->GetMachine(), itemTable,
                                                           true, item);
                gmVariable value = itemTable->Get(a_thread->GetMachine(), "untranslated");
                const bool untranslated = value.m_type == GM_STRING;
                if (!untranslated && !itemAlreadyResolved) value = itemTable->Get((gmint)0);
                if (!itemAlreadyResolved && value.m_type == GM_STRING) {
                    gmStringObject* object = static_cast<gmStringObject*>(
                        a_thread->GetMachine()->GetObject(value.m_value.m_ref));
                    if (object) item = object->GetString();
                }
                if (!itemAlreadyResolved && !untranslated && item.find('%') != std::string::npos) {
                    std::vector<std::string> args;
                    for (gmint arg = 1; ; ++arg) {
                        gmVariable argValue = itemTable->Get(arg);
                        if (argValue.m_type == GM_NULL) break;
                        args.push_back(ResolveFormatArg(a_thread->GetMachine(), argValue));
                    }
                    if (!args.empty()) item = SubstituteFormatArgs(item, args);
                }
            }
        } else if (elem.m_type == GM_FLOAT && havePreviousItem) {
            // Retail's value-to-text helper leaves its scratch buffer untouched
            // for floats. Within this call, it still holds the previous item.
            item = previousItem;
            reusedPreviousItem = true;
        } else if (elem.m_type == GM_INT || elem.m_type == GM_FLOAT) {
            char buffer[64];
            item = elem.AsString(a_thread->GetMachine(), buffer, sizeof(buffer));
        }
        if (!reusedPreviousItem) {
            if (!itemAlreadyResolved && engineCtx.localization) item = engineCtx.localization->Translate(item);
            AKindFix(item);
        }
        previousItem = item;
        havePreviousItem = true;
        // Retail appends whole UTF-8 characters and a space within a fixed buffer.
        AppendPrintArrayItem(text, item);
    }

    std::vector<std::string> lines;
    if (engineCtx.currentFont && !text.empty()) {
        lines = WrapText(*engineCtx.currentFont, text, scale,
                         hasBounds && rightBound > leftOrX ? rightBound - leftOrX : -1.0f);
    }

    float x = leftOrX;
    if (hasBounds) {
        if (align == 2) x = std::fma(0.5f, rightBound - leftOrX, leftOrX);
        else if (align == 1) x = rightBound;
    }

    constexpr float kLineSpacing = 1.13f;
    const bool explicitBreak = text.find('\n') != std::string::npos ||
        text.find('^') != std::string::npos || text.find("<BR>") != std::string::npos ||
        text.find("<br>") != std::string::npos;
    const bool multiline = lines.size() > 1 || explicitBreak;
    // Both wrappers return the value from the same native layout helper.
    float heightConsumed = multiline
        ? static_cast<float>(lines.size()) * scale * kLineSpacing : scale;

    if (printInfo.m_type == GM_TABLE && lines.empty()) {
        gmTableObject* table = static_cast<gmTableObject*>(
            a_thread->GetMachine()->GetObject(printInfo.m_value.m_ref));
        table->Set(a_thread->GetMachine(), "top", gmVariable(y));
        table->Set(a_thread->GetMachine(), "bottom", gmVariable(y));
        // Retail initializes left from the right endpoint and right from
        // the left endpoint before any lines expand these bounds.
        table->Set(a_thread->GetMachine(), "left", gmVariable(hasBounds ? rightBound : leftOrX));
        table->Set(a_thread->GetMachine(), "right", gmVariable(leftOrX));
        table->Set(a_thread->GetMachine(), "numLines", gmVariable((gmint)0));
    }

    if (engineCtx.currentFont && !lines.empty()) {
        BitmapFont* font = engineCtx.currentFont;
        Renderer* renderer = engineCtx.renderer;
        bool shouldDrawText = true;
        if (printInfo.m_type == GM_TABLE) {
            gmTableObject* info = static_cast<gmTableObject*>(
                a_thread->GetMachine()->GetObject(printInfo.m_value.m_ref));
            const gmVariable drawFlag = info->Get(a_thread->GetMachine(), "shouldDraw");
            if (drawFlag.m_type == GM_INT && drawFlag.m_value.m_int == 0) shouldDrawText = false;
            if (drawFlag.m_type == GM_FLOAT && drawFlag.m_value.m_float == 0.0f) shouldDrawText = false;
        }
        if (shouldDrawText) DC_RecordOrRun(a_thread, [font, renderer, lines, x, y, localZ, scale, align, multiline] {
            DrawContext& ctx2 = GetDrawContext();
            const DrawContext::Mat& top = ctx2.Top();
            float z = top.z + localZ;
            // GE3_TEXT_DIAG=1 -- report every glyph draw with the world
            // position it actually lands at. Diagnostic for "no text on
            // screen": distinguishes "print never runs" from "print runs
            // but draws off-camera" (e.g. an entity left at the world
            // origin), which look identical on a screenshot.
            if (getenv("GE3_TEXT_DIAG")) {
                float wx, wy;
                DC_TransformPoint(top, x, y, wx, wy);
                Renderer* r = GetEngineContext().renderer;
                std::fprintf(stderr, "[text] '%s' world(%.2f,%.2f) z=%.2f scale=%.3f cam(%.2f,%.2f)\n",
                             lines.empty() ? "" : lines[0].c_str(), wx, wy, z, scale,
                             r ? r->GetCameraX() : 0.0f, r ? r->GetCameraY() : 0.0f);
            }
            float lineY = y;
            for (size_t i = 0; i < lines.size(); ++i) {
                const std::string& line = lines[i];
                float lineX = x;
                const bool lastLine = i + 1 == lines.size();
                const float lineWidth = font->MeasureRetailPrintWidth(line, scale, lastLine,
                                                                      lastLine && multiline);
                if (align == 2) lineX = std::fma(-0.5f, lineWidth, lineX);
                else if (align == 1) lineX -= lineWidth;
                font->DrawText(*renderer, line, lineX, lineY, scale, 0, ctx2.fontEdge, ctx2.fontWidth,
                                top.a, top.b, top.c, top.d, top.e, top.f, z);
                lineY -= scale * kLineSpacing;
            }
        });

        if (printInfo.m_type == GM_TABLE) {
            float maxHalfWidth = 0.0f;
            for (size_t i = 0; i < lines.size(); ++i) {
                maxHalfWidth = std::max(maxHalfWidth,
                    font->MeasureRetailPrintWidth(lines[i], scale, i + 1 == lines.size(),
                                                  i + 1 == lines.size() && multiline) * 0.5f);
            }
            gmTableObject* table = (gmTableObject*)a_thread->GetMachine()->GetObject(printInfo.m_value.m_ref);
            float left = x, right = x;
            if (align == 2) { left = x - maxHalfWidth; right = x + maxHalfWidth; }
            else if (align == 1) { left = x - maxHalfWidth * 2.0f; right = x; }
            else { left = x; right = x + maxHalfWidth * 2.0f; }
            // Both print wrappers use the same native line-layout helper.
            float bottomOfLastLine = y - (float)(lines.size() - 1) * scale * kLineSpacing - scale * 0.1f;
            table->Set(a_thread->GetMachine(), "top", gmVariable(y + scale));
            table->Set(a_thread->GetMachine(), "bottom", gmVariable(bottomOfLastLine));
            table->Set(a_thread->GetMachine(), "left", gmVariable(left));
            table->Set(a_thread->GetMachine(), "right", gmVariable(right));
            table->Set(a_thread->GetMachine(), "numLines", gmVariable((gmint)lines.size()));
        }
    }
    a_thread->PushFloat(heightConsumed);
    return GM_OK;
}

} // namespace

int GM_CDECL DC_gmf_print(gmThread* a_thread) { return PrintImpl(a_thread, true); }
int GM_CDECL DC_gmf_printTranslated(gmThread* a_thread) { return PrintImpl(a_thread, true); }
int GM_CDECL DC_gmf_printUntranslated(gmThread* a_thread) { return PrintImpl(a_thread, false); }
int GM_CDECL DC_gmf_printArray(gmThread* a_thread) { return PrintArrayImpl(a_thread); }

int GM_CDECL DC_gmf_setupWorldView(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    if (count < 0 || count > 1) return GM_EXCEPTION;
    AccountKnownDrawListWork(a_thread, 64, 16);
    AccountKnownDrawListWork(a_thread, 64, 16);
    const bool cameraRotationEnabled = count == 1 &&
        a_thread->Param(0).m_value.m_int != 0;
    return DC_RecordOrRun(a_thread, [cameraRotationEnabled] {
        GetDrawContext().Top() = DrawContext::Mat{};
        GetEngineContext().renderer->SetWorldView(cameraRotationEnabled);
    });
}

int GM_CDECL DC_gmf_setupWorldOrthoView(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        GetEngineContext().renderer->SetViewMode(Renderer::ViewMode::WorldOrtho);
    });
}

int GM_CDECL DC_gmf_setupOrthoView(gmThread* a_thread) {
    const int n = GM_NUM_PARAMS;
    if (n != 0 && n != 4) return GM_EXCEPTION;
    AccountKnownDrawListWork(a_thread, 64, 16);
    AccountKnownDrawListWork(a_thread, 64, 16);
    if (n == 0) {
        return DC_RecordOrRun(a_thread, [] {
            GetDrawContext().Top() = DrawContext::Mat{};
            GetEngineContext().renderer->SetViewMode(Renderer::ViewMode::UnitOrtho);
        });
    }
    // Retail reads these payloads as floats only for the float tag. Every
    // other tag is read through the integer payload and converted to float.
    auto retailBound = [a_thread](int index) {
        const gmVariable& value = a_thread->Param(index);
        return value.m_type == GM_FLOAT
            ? value.m_value.m_float : static_cast<float>(value.m_value.m_int);
    };
    const float l = retailBound(0);
    const float r = retailBound(1);
    const float b = retailBound(2);
    const float t = retailBound(3);
    return DC_RecordOrRun(a_thread, [l, r, b, t] {
        GetDrawContext().Top() = DrawContext::Mat{};
        GetEngineContext().renderer->SetCustomOrtho(l, r, b, t);
    });
}
int GM_CDECL DC_gmf_setupAspectRatioOrthoView(gmThread* a_thread) {
    // Retail records two 16-byte-aligned matrices for this view.
    AccountKnownDrawListWork(a_thread, 64, 16);
    AccountKnownDrawListWork(a_thread, 64, 16);
    const auto& engine = GetEngineContext();
    const float aspect = !SystemConfig::Get().letterbox && engine.renderer
        ? engine.renderer->GetAspect() : engine.video.aspectRatio;
    return DC_RecordOrRun(a_thread, [aspect] {
        GetDrawContext().Top() = DrawContext::Mat{};
        GetEngineContext().renderer->SetAspectRatioOrtho(aspect);
    });
}

int GM_CDECL gmf_DC_pushMatrix(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        DrawContext& ctx = GetDrawContext();
        if (ctx.stack.size() < 100) ctx.stack.push_back(ctx.Top());
    });
}

int GM_CDECL gmf_DC_popMatrix(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        DrawContext& ctx = GetDrawContext();
        if (ctx.stack.size() > 1) ctx.stack.pop_back();
    });
}

int GM_CDECL gmf_DC_translate(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->GetNumParams() > 3) return GM_EXCEPTION;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    gmVariable p0 = a_thread->Param(0);
    if (a_thread->GetNumParams() == 3) {
        x = RetailFloatOrInt(a_thread, 0);
        y = RetailFloatOrInt(a_thread, 1);
        z = RetailFloatOrInt(a_thread, 2);
    } else if (p0.m_type == g_vector2DType) {
        GetVector2D(*a_thread->GetMachine(), p0, x, y);
        if (a_thread->GetNumParams() >= 2) z = RetailFloatOrInt(a_thread, 1);
        // GE3_TEXT_DIAG=1 -- RECORD-time translate values. Compare against
        // the [text] lines' replay-time world positions: if a translate is
        // recorded as (0,0) the body really was at the origin when draw()
        // ran, which means draw() ran before configure() positioned it and
        // the cached draw list has been replaying that stale transform
        // ever since. If it records real values but [text] still reports
        // world(0,0), the transform is being lost between record and
        // replay instead.
        if (getenv("GE3_TEXT_DIAG")) {
            std::fprintf(stderr, "[xlate-rec] (%.2f,%.2f) z=%.2f\n", x, y, z);
        }
    } else if (p0.m_type == GM_NULL && a_thread->GetNumParams() == 1) {
        // The native one-argument path dereferences a vector payload. Keep
        // the desktop safe when that payload is null.
        if (getenv("GE3_TEXT_DIAG")) {
            std::fprintf(stderr, "[xlate-null] null vector\n");
        }
    } else {
        GM_CHECK_NUM_PARAMS(2);
        x = RetailFloatOrInt(a_thread, 0);
        y = RetailFloatOrInt(a_thread, 1);
    }
    AccountKnownDrawListWork(a_thread, 16, 16);
    return DC_RecordOrRun(a_thread, [x, y, z] {
        DrawContext& ctx = GetDrawContext();
        DrawContext::Mat t;
        t.e = x; t.f = y; t.z = z;
        ctx.Top() = DC_Multiply(ctx.Top(), t);
        // GE3_TEXT_DIAG=1 -- REPLAY-time translate. This is the one that
        // can be compared against the [text] lines (also replay-time); the
        // [xlate-rec] line above fires at RECORD time and interleaves
        // differently, so the two must not be read against each other.
        if (getenv("GE3_TEXT_DIAG")) {
            std::fprintf(stderr, "[xlate-run] (%.2f,%.2f) z=%.2f -> top(%.2f,%.2f)\n",
                         x, y, z, ctx.Top().e, ctx.Top().f);
        }
    });
}

int GM_CDECL gmf_DC_rotate(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const gmVariable& p0 = a_thread->Param(0);
    double angleValue;
    if (p0.m_type == GM_FLOAT) angleValue = p0.m_value.m_float;
    else if (p0.m_type == GM_INT) angleValue = p0.m_value.m_int;
    else if (p0.m_type == g_vector2DType) {
        float vx = 0.0f, vy = 0.0f;
        if (!GetVector2D(*a_thread->GetMachine(), p0, vx, vy)) return GM_EXCEPTION;
        angleValue = std::atan2(static_cast<double>(vy), static_cast<double>(vx));
        if (a_thread->GetNumParams() >= 2)
            angleValue = static_cast<float>(angleValue + RetailFloatOrInt(a_thread, 1));
    } else return GM_EXCEPTION;
    if (angleValue == 0.0) return GM_OK;
    const float angle = static_cast<float>(angleValue);
    return DC_RecordOrRun(a_thread, [angle] {
        DrawContext& ctx = GetDrawContext();
        float s = std::sin(angle), c = std::cos(angle);
        DrawContext::Mat r;
        r.a = c; r.b = s; r.c = -s; r.d = c;
        ctx.Top() = DC_Multiply(ctx.Top(), r);
    });
}

int GM_CDECL gmf_DC_scale(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const float sx = RetailFloatOrInt(a_thread, 0);
    float sy = sx;
    if (a_thread->GetNumParams() >= 2) sy = RetailFloatOrInt(a_thread, 1);
    // The retail one-argument wrapper omits opcode 0x15 when its value is
    // exactly 1.0f. Preserve that no-op instead of multiplying the live
    // matrix, which can change signed zero or propagate NaNs through 0*x.
    if (a_thread->GetNumParams() == 1 && sx == 1.0f) return GM_OK;
    if (a_thread->GetNumParams() >= 2)
        AccountKnownDrawListWork(a_thread, 8, 16);
    return DC_RecordOrRun(a_thread, [sx, sy] {
        DrawContext& ctx = GetDrawContext();
        DrawContext::Mat s;
        s.a = sx; s.d = sy;
        ctx.Top() = DC_Multiply(ctx.Top(), s);
    });
}

int GM_CDECL gmf_DC_multMatrix(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Matrix4Handle matrix = GetMatrix4Handle(*a_thread->GetMachine(),
                                            a_thread->Param(0));
    if (!matrix) return GM_EXCEPTION;
    return DC_RecordOrRun(a_thread, [matrix] {
        DrawContext& ctx = GetDrawContext();
        ctx.Top() = DC_Multiply(ctx.Top(), *matrix);
    });
}

int GM_CDECL DC_gmf_clear(gmThread* a_thread) {
    int n = a_thread->GetNumParams();
    if (n > 1) return GM_EXCEPTION;
    // Retail copies the raw GM value word for the optional mode argument; it
    // does not interpret it as a colour or alpha value.
    const uint32_t mode = n == 0 ? 9u :
        static_cast<uint32_t>(a_thread->Param(0).m_value.m_int);
    return DC_RecordOrRun(a_thread, [mode] {
        if (Renderer* renderer = GetEngineContext().renderer)
            renderer->DrawFullscreenOverlay(GetDrawContext().Top().z, mode);
    });
}

int GM_CDECL DC_gmf_setTextureByHandle(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    unsigned int handle = ResolveTextureHandle(*a_thread->GetMachine(), a_thread->Param(0));
    auto resourceLease = ResolveTextureResourceLease(*a_thread->GetMachine(), a_thread->Param(0));
    return DC_RecordOrRun(a_thread, [handle, resourceLease] {
        GetDrawContext().currentTextureHandle = handle;
    });
}
int GM_CDECL DC_gmf_setTexture(gmThread* a_thread) {
    if (a_thread->GetNumParams() < 1) return GM_EXCEPTION;
    GM_STRING_PARAM(path, 0, "");
    EngineContext& ctx = GetEngineContext();
    unsigned int handle = 0;
    std::shared_ptr<void> resourceLease;
    // The retail setTexture helper always loads from area 1 through the
    // shared texture loader, including its PS3_ override selection.
    auto resolved = ResolveDrawTexturePath(path, 1);
    if (resolved && ctx.renderer) {
        handle = ctx.renderer->LoadTexture(*resolved, std::string("1:") + path);
        if (handle) resourceLease = MakeTextureResourceLease(handle, 1, path);
    }
    // The shared retail texture loader returns Video's fallback texture on
    // a lookup or decode failure, rather than an unbound texture.
    if (!handle) handle = ctx.video.badTextureFallbackHandle;
    return DC_RecordOrRun(a_thread, [handle, resourceLease = std::move(resourceLease)] {
        GetDrawContext().currentTextureHandle = handle;
    });
}
int GM_CDECL DC_gmf_clearTexture(gmThread* a_thread) {
    return DC_RecordOrRun(a_thread, [] {
        GetDrawContext().currentTextureHandle = 0;
    });
}

int GM_CDECL DC_gmf_drawModTexture(gmThread* a_thread) {
    DrawListData* target = RecordingTarget(a_thread);
    if (!target || a_thread->GetNumParams() < 1) return GM_EXCEPTION;

    const gmVariable& value = a_thread->Param(0);
    if (value.m_type != GM_NULL) {
        // The retail wrapper assumes a native user object and dereferences
        // its payload directly without checking the GM tag. Avoid treating a
        // string/table/value payload as that pointer on the desktop.
        if (value.m_type < GM_USER) return GM_EXCEPTION;
        gmObject* object = a_thread->GetMachine()->GetObject(value.m_value.m_ref);
        if (!object) return GM_EXCEPTION;
        target->commandBuffer->retainedObjects.push_back(object);
    }

    // Retail's command interpreter at 0x44d4c has no action for opcode 10.
    // The recorded command still retains its referenced object.
    target->commandBuffer->commands.emplace_back([] {});
    return GM_OK;
}

int GM_CDECL DC_gmf_setTextureSubImg(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    unsigned int handle = ResolveTextureHandle(*a_thread->GetMachine(), a_thread->Param(0));
    auto resourceLease = ResolveTextureResourceLease(*a_thread->GetMachine(), a_thread->Param(0));
    // Real signature takes (texture, palette). COLOURSCHEME_
    // SetGeneratedPaletteColour(palette,...) can stash pending fill/outline
    // colours on the palette-backed TEXTURE (which has no GL image handle);
    // this is where real usage pairs it with the image resource.
    std::shared_ptr<PaletteData> palette;
    if (handle != 0 && a_thread->GetNumParams() >= 2) {
        // Retail draw opcode 0xf retains the palette object and consumes its
        // current entries during replay. Hold shared palette storage rather
        // than snapshotting at record time: game scripts commonly set palette
        // entries after setTextureSubImg() but before drawing.
        palette = ResolvePaletteDataLease(*a_thread->GetMachine(), a_thread->Param(1));
    }
    return DC_RecordOrRun(a_thread, [handle, palette, resourceLease] {
        // Opcode 15 changes the texture's palette reference; it does not
        // change the draw list's currently bound texture.
        BindTextureSubTexture(handle, palette);
        const bool indexedPaletteApplied = handle != 0 && palette &&
            GetEngineContext().renderer->SetTexturePalette(handle, palette->rgba.data(), palette->rgba.size());
        if (handle != 0 && !palette)
            GetEngineContext().renderer->ResetTexturePalette(handle);
        if (handle != 0 && palette && palette->hasPendingTint && !indexedPaletteApplied) {
            GetEngineContext().renderer->SetTextureGeneratedTint(
                handle, palette->fillR, palette->fillG, palette->fillB,
                palette->outlineR, palette->outlineG, palette->outlineB);
        }
    });
}

int GM_CDECL DC_gmf_drawTextureByHandle(gmThread* a_thread) {
    // RETAIL PPC: wrapper 0x7d510 dispatches only counts 9, 10, 11 and 13;
    // every other count returns -1. The 9-arg form is corners+texture, 10
    // adds Z, 11 adds a caller draw-buffer object, and 13 supplies Z plus UV
    // scales, texture, and a caller draw-buffer object.
    const int count = a_thread->GetNumParams();
    if (count != 9 && count != 10 && count != 11 && count != 13)
        return GM_EXCEPTION;
    const float x0 = RetailFloatOrInt(a_thread, 0);
    const float y0 = RetailFloatOrInt(a_thread, 1);
    const float x1 = RetailFloatOrInt(a_thread, 2);
    const float y1 = RetailFloatOrInt(a_thread, 3);
    const float x2 = RetailFloatOrInt(a_thread, 4);
    const float y2 = RetailFloatOrInt(a_thread, 5);
    const float x3 = RetailFloatOrInt(a_thread, 6);
    const float y3 = RetailFloatOrInt(a_thread, 7);
    float extraZ = 0.0f;
    float uvScaleU = 1.0f;
    float uvScaleV = 1.0f;
    int handleParamIdx = 8;
    int extraObjectParamIdx = -1;
    if (count == 10 || count == 11 || count == 13) {
        extraZ = RetailFloatOrInt(a_thread, 8);
        handleParamIdx = 9;
    }
    if (count == 11) {
        extraObjectParamIdx = 10;
    } else if (count == 13) {
        uvScaleU = RetailFloatOrInt(a_thread, 9);
        uvScaleV = RetailFloatOrInt(a_thread, 10);
        handleParamIdx = 11;
        extraObjectParamIdx = 12;
    }
    unsigned int handle = ResolveTextureHandle(*a_thread->GetMachine(), a_thread->Param(handleParamIdx));
    auto resourceLease = ResolveTextureResourceLease(*a_thread->GetMachine(), a_thread->Param(handleParamIdx));
    Renderer* renderer = GetEngineContext().renderer;
    const int textureShaderType = renderer ? renderer->GetTextureShaderType(handle) : 0;
    const unsigned int shapePrimitiveMode = extraObjectParamIdx >= 0
        ? GetShapePrimitiveMode(*a_thread->GetMachine(),
                                a_thread->Param(extraObjectParamIdx))
        : 0;

    // The retail wrapper retains this extra native object during recording.
    // Keep it alive through deferred desktop replay as well; its retained
    // primitive selects the native quad vertex/UV order below.
    if (extraObjectParamIdx >= 0) {
        const gmVariable& value = a_thread->Param(extraObjectParamIdx);
        if (value.m_type >= GM_USER) {
            gmObject* object = a_thread->GetMachine()->GetObject(value.m_value.m_ref);
            if (object) {
                if (DrawListData* target = RecordingTarget(a_thread))
                    target->commandBuffer->retainedObjects.push_back(object);
            }
        }
    }

    return DC_RecordOrRun(a_thread, [x0, y0, x1, y1, x2, y2, x3, y3, handle, extraZ,
                                     uvScaleU, uvScaleV,
                                     textureShaderType, shapePrimitiveMode,
                                     resourceLease] {
        if (handle == 0) return;
        DrawContext& drawContext = GetDrawContext();
        drawContext.currentTextureHandle = handle;
        const DrawContext::Mat& m = GetDrawContext().Top();
        Renderer* renderer = GetEngineContext().renderer;
        if (std::getenv("GE3_TRACE_UI_QUADS")) {
            const std::string& sourcePath = renderer
                ? renderer->GetTextureSourcePath(handle) : std::string{};
            std::string normalizedSourcePath = sourcePath;
            std::replace(normalizedSourcePath.begin(), normalizedSourcePath.end(), '\\', '/');
            if (normalizedSourcePath.find("/loadingScreens/") != std::string::npos) {
                std::fprintf(stderr,
                    "[ui-quad-source] path=%s tex=%u raw0=(%.5f,%.5f) raw1=(%.5f,%.5f) "
                    "mat=(%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f)\n",
                    sourcePath.c_str(), handle, x0, y0, x1, y1,
                    m.a, m.b, m.c, m.d, m.e, m.f, m.z);
            }
        }
        float tx0, ty0, tx1, ty1, tx2, ty2, tx3, ty3;
        DC_TransformPoint(m, x0, y0, tx0, ty0);
        DC_TransformPoint(m, x1, y1, tx1, ty1);
        DC_TransformPoint(m, x2, y2, tx2, ty2);
        DC_TransformPoint(m, x3, y3, tx3, ty3);
        const DrawContext& ctx = GetDrawContext();
        // Generated texture palettes and animation palettes already contain
        // their final RGB. drawAnimation applies white modulation for this
        // reason; without the same rule static generated sprites inherit a
        // preceding COLOURSCHEME_SetColour (SwayingTree sets bg_out while
        // drawing its stem immediately before its head).
        float pr, pg, pb, pa;
        const bool generatedPalette = renderer->UsesGeneratedTexturePalette(handle);
        if (generatedPalette) {
            renderer->GetColour(pr, pg, pb, pa);
            renderer->SetColour(1.0f, 1.0f, 1.0f, pa);
        }
        renderer->DrawTexturedQuad(
            tx0, ty0, tx1, ty1, tx2, ty2, tx3, ty3, handle, m.z + extraZ,
            ctx.distanceTextureEnabled, ctx.distanceTextureDiscardLevel,
            ctx.distanceTextureSmoothLevel, textureShaderType, uvScaleU, uvScaleV,
            shapePrimitiveMode);
        if (generatedPalette) {
            renderer->SetColour(pr, pg, pb, pa);
        }
        drawContext.currentTextureHandle = 0;
    });
}

int GM_CDECL DC_gmf_drawTexture(gmThread* a_thread) {
    const int paramCount = a_thread->GetNumParams();
    if (paramCount != 10 && paramCount != 11 &&
        paramCount != 12 && paramCount != 14)
        return GM_EXCEPTION;
    const float x0 = RetailFloatOrInt(a_thread, 0);
    const float y0 = RetailFloatOrInt(a_thread, 1);
    const float x1 = RetailFloatOrInt(a_thread, 2);
    const float y1 = RetailFloatOrInt(a_thread, 3);
    const float x2 = RetailFloatOrInt(a_thread, 4);
    const float y2 = RetailFloatOrInt(a_thread, 5);
    const float x3 = RetailFloatOrInt(a_thread, 6);
    const float y3 = RetailFloatOrInt(a_thread, 7);
    float extraZ = 0.0f;
    float uvScaleU = 1.0f;
    float uvScaleV = 1.0f;
    int pathParamIdx = 8;
    int areaParamIdx = -1;
    int extraObjectParamIdx = -1;
    if (paramCount == 10) {
        areaParamIdx = 9;
    } else if (paramCount == 11) {
        extraZ = RetailFloatOrInt(a_thread, 8);
        pathParamIdx = 9;
        areaParamIdx = 10;
    } else if (paramCount == 12) {
        extraZ = RetailFloatOrInt(a_thread, 8);
        pathParamIdx = 9;
        extraObjectParamIdx = 10;
        areaParamIdx = 11;
    } else if (paramCount == 14) {
        extraZ = RetailFloatOrInt(a_thread, 8);
        uvScaleU = RetailFloatOrInt(a_thread, 9);
        uvScaleV = RetailFloatOrInt(a_thread, 10);
        pathParamIdx = 11;
        extraObjectParamIdx = 12;
        areaParamIdx = 13;
    }
    if (std::getenv("GE3_TRACE_DRAWLISTS"))
        std::fprintf(stderr, "[drawtexture-record] argc=%d z=%.9g\n",
                     paramCount, static_cast<double>(extraZ));
    GM_STRING_PARAM(path, pathParamIdx, "");
    int area = a_thread->Param(areaParamIdx).m_value.m_int;

    unsigned int handle = 0;
    EngineContext& ctx = GetEngineContext();
    auto resolved = ResolveDrawTexturePath(path, area);
    if (resolved) {
        const std::string cacheKey = std::to_string(area) + ":" + path;
        handle = ctx.renderer->LoadTexture(*resolved, cacheKey);
    }
    // Video_submitTextureGeometry uses the shared retail texture cache,
    // whose failed load returns Video's fallback texture.
    if (!handle) handle = ctx.video.badTextureFallbackHandle;
    const int textureShaderType = ctx.renderer->GetTextureShaderType(handle);
    const unsigned int shapePrimitiveMode = extraObjectParamIdx >= 0
        ? GetShapePrimitiveMode(*a_thread->GetMachine(),
                                a_thread->Param(extraObjectParamIdx))
        : 0;

    // Retail retains the caller object across helper execution. The desktop
    // textured quad already uses its explicit four corners; root the object
    // through deferred playback while the exact custom-buffer behavior is
    // being carried forward.
    if (extraObjectParamIdx >= 0) {
        const gmVariable& value = a_thread->Param(extraObjectParamIdx);
        if (value.m_type >= GM_USER) {
            gmObject* object = a_thread->GetMachine()->GetObject(value.m_value.m_ref);
            if (object) {
                if (DrawListData* target = RecordingTarget(a_thread))
                    target->commandBuffer->retainedObjects.push_back(object);
            }
        }
    }

    return DC_RecordOrRun(a_thread, [x0, y0, x1, y1, x2, y2, x3, y3, handle,
                                     extraZ, uvScaleU, uvScaleV, textureShaderType,
                                     shapePrimitiveMode] {
        if (handle == 0) return;
        DrawContext& drawContext = GetDrawContext();
        drawContext.currentTextureHandle = handle;
        const DrawContext::Mat& m = GetDrawContext().Top();
        float tx0, ty0, tx1, ty1, tx2, ty2, tx3, ty3;
        DC_TransformPoint(m, x0, y0, tx0, ty0);
        DC_TransformPoint(m, x1, y1, tx1, ty1);
        DC_TransformPoint(m, x2, y2, tx2, ty2);
        DC_TransformPoint(m, x3, y3, tx3, ty3);
        GetEngineContext().renderer->DrawTexturedQuad(
            tx0, ty0, tx1, ty1, tx2, ty2, tx3, ty3, handle, m.z + extraZ,
            drawContext.distanceTextureEnabled,
            drawContext.distanceTextureDiscardLevel,
            drawContext.distanceTextureSmoothLevel,
            textureShaderType, uvScaleU, uvScaleV, shapePrimitiveMode);
        drawContext.currentTextureHandle = 0;
    });
}
