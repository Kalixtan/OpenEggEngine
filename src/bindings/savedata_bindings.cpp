#include "gmThread.h"
#include "savedata_bindings.h"
#include "../core/save_data.h"
#include "../core/engine_context.h"
#include "../render/renderer.h"
#include "gmStringObject.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <system_error>
#include <vector>

namespace {

constexpr int kSaveQuota = 100 * 1024 * 1024;
std::mutex g_requestMutex;
std::uint32_t g_mediaBytes = 0;

int GM_CDECL gmf_SAVEDATA_getSystemFreeSpaceQuota(gmThread* a_thread) {
    a_thread->PushInt(kSaveQuota);
    return GM_OK;
}
std::uint32_t AvailableSaveBytes() {
    std::error_code error;
    const auto space = std::filesystem::space(std::filesystem::u8path(SaveData::Dir()), error);
    if (error) return 0;
    return static_cast<std::uint32_t>(std::min<std::uintmax_t>(space.available / 1024, kSaveQuota / 1024) * 1024);
}

int GM_CDECL gmf_SAVEDATA_getSystemFreeSpaceMedia(gmThread* a_thread) {
    std::lock_guard<std::mutex> lock(g_requestMutex);
    a_thread->PushInt((g_mediaBytes & 0x40000000u) ? std::numeric_limits<gmint>::max()
                                                 : static_cast<gmint>(g_mediaBytes));
    return GM_OK;
}

bool g_saveSystemSafe = true;
enum class BatchState { Idle, Submitted, Finished };
enum class RequestType { Write, Load, FileSize, Delete, OSFreeSpace };
enum TicketFlag : unsigned { Done = 1, Error = 2, Missing = 8, TooLarge = 16, Visited = 32 };

struct SaveTicket {
    RequestType type;
    std::string path;
    gmint size;
    std::string bytes;
    bool filled = false;
    unsigned flags = 0;
};
using TicketRef = std::shared_ptr<SaveTicket>;

void GM_CDECL DestroyTicket(gmMachine*, gmUserObject* object) {
    delete static_cast<TicketRef*>(object->m_user);
}

gmType g_saveRequestType = GM_INVALID_TYPE;

TicketRef GetTicket(const gmVariable& value) {
    auto* ref = static_cast<TicketRef*>(value.GetUserSafe(g_saveRequestType));
    return ref ? *ref : TicketRef{};
}

bool GetTicketSize(const gmVariable& value, gmint& size) {
    const auto ticket = GetTicket(value);
    if (!ticket) return false;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    size = ticket->size;
    return true;
}

struct QueueEntry {
    TicketRef ticket;
    std::string deleteTarget;
};

std::vector<QueueEntry> g_queue;
BatchState g_batch = BatchState::Idle;
int g_managerStatus = 0;
std::thread g_requestWorker;
struct WorkerResult {
    std::vector<QueueEntry> queue;
    std::uint32_t mediaBytes = 0;
    int managerStatus = 0;
    std::uint64_t generation = 0;
};
std::optional<WorkerResult> g_workerResult;
bool g_workerComplete = false;
bool g_workerActive = false;
std::uint64_t g_batchGeneration = 0;
bool g_noSpaceDialogPending = false;
bool g_noSpaceDialogShown = false;
gmint g_noSpaceRequestedBytes = 0;
std::atomic<bool> g_abortRequested{false};

void Enqueue(const TicketRef& ticket) {
    ticket->flags = 0;
    const QueueEntry entry{ticket, {}};
    if (ticket->type == RequestType::OSFreeSpace) g_queue.insert(g_queue.begin(), entry);
    else g_queue.push_back(entry);
}

void ClearTickets(bool discardUnfinished) {
    const auto removed = std::remove_if(g_queue.begin(), g_queue.end(), [discardUnfinished](const QueueEntry& entry) {
        return discardUnfinished || (entry.ticket->flags & Done);
    });
    g_queue.erase(removed, g_queue.end());
}

std::uint32_t NeededSaveBytes(const std::vector<QueueEntry>& queue) {
    std::uint32_t bytes = 0;
    for (const auto& entry : queue) {
        if (entry.ticket->type == RequestType::Write) bytes += entry.ticket->size;
    }
    return bytes;
}

void JoinRequestWorker() {
    if (g_requestWorker.joinable()) g_requestWorker.join();
}

void MergeCompletedRequestLocked() {
    if (g_batch != BatchState::Submitted || !g_workerComplete || !g_workerResult ||
        g_workerResult->generation != g_batchGeneration) return;
    const auto& result = *g_workerResult;
    const auto count = std::min(g_queue.size(), result.queue.size());
    for (size_t i = 0; i < count; ++i) {
        *g_queue[i].ticket = *result.queue[i].ticket;
        g_queue[i].deleteTarget = result.queue[i].deleteTarget;
    }
    g_mediaBytes = result.mediaBytes;
    g_managerStatus = g_abortRequested.load() ? 0x40 : result.managerStatus;
    g_workerResult.reset();
    g_workerComplete = false;
    g_batch = BatchState::Finished;
}

WorkerResult ExecuteSaveDataBatch(std::vector<QueueEntry> queue,
                                  bool stopOnError, bool skipSpaceCheck,
                                  std::uint64_t generation);

bool NumericFlag(gmThread* thread, int index) {
    if (index >= thread->GetNumParams()) return false;
    const auto& value = thread->Param(index);
    if (value.m_type == GM_FLOAT)
        return value.m_value.m_float >= 1.0f || value.m_value.m_float <= -1.0f;
    return value.m_type == GM_INT && value.m_value.m_int != 0;
}

int GM_CDECL gmf_SAVEDATA_setSaveSystemSafe(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(safe, 0, 0);
    g_saveSystemSafe = (safe != 0);
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_doRequest(gmThread* a_thread) {
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        if (g_batch != BatchState::Idle) {
            a_thread->PushInt(0);
            return GM_OK;
        }
    }
    JoinRequestWorker();

    std::lock_guard<std::mutex> lock(g_requestMutex);
    if (g_batch != BatchState::Idle) {
        a_thread->PushInt(0);
        return GM_OK;
    }
    if (g_queue.empty()) {
        a_thread->PushInt(1);
        return GM_OK;
    }

    const bool stopOnError = !NumericFlag(a_thread, 0);
    const bool skipSpaceCheck = NumericFlag(a_thread, 1);
    const bool invalid = std::any_of(g_queue.begin(), g_queue.end(), [](const QueueEntry& entry) {
        return entry.ticket->type == RequestType::Write && entry.ticket->bytes.empty();
    });
    if (invalid) {
        for (const auto& entry : g_queue) {
            entry.ticket->flags |= Done | Error;
        }
        g_managerStatus = 130;
        g_batch = BatchState::Finished;
    } else {
        g_batch = BatchState::Submitted;
        g_abortRequested.store(false);
        g_workerResult.reset();
        g_workerComplete = false;
        const auto generation = ++g_batchGeneration;
        try {
            std::vector<QueueEntry> snapshot;
            snapshot.reserve(g_queue.size());
            for (const auto& entry : g_queue) {
                snapshot.push_back({std::make_shared<SaveTicket>(*entry.ticket), entry.deleteTarget});
            }
            g_requestWorker = std::thread([snapshot = std::move(snapshot), stopOnError,
                                           skipSpaceCheck, generation]() mutable {
                {
                    std::lock_guard<std::mutex> workerLock(g_requestMutex);
                    g_workerActive = true;
                }
                WorkerResult result = ExecuteSaveDataBatch(std::move(snapshot), stopOnError,
                                                           skipSpaceCheck, generation);
                std::lock_guard<std::mutex> workerLock(g_requestMutex);
                g_workerActive = false;
                if (g_batch == BatchState::Submitted && generation == g_batchGeneration) {
                    g_workerResult.emplace(std::move(result));
                    g_workerComplete = true;
                }
            });
        } catch (...) {
            for (const auto& entry : g_queue) entry.ticket->flags |= Done | Error;
            g_managerStatus = 130;
            g_batch = BatchState::Finished;
        }
    }
    a_thread->PushInt(1);
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_isRequestDone(gmThread* a_thread) {
    bool done;
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        MergeCompletedRequestLocked();
        done = g_batch != BatchState::Submitted;
    }
    if (done) JoinRequestWorker();
    a_thread->PushInt(done);
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_processRequest(gmThread* a_thread) {
    bool finished;
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        MergeCompletedRequestLocked();
        finished = g_batch == BatchState::Finished;
    }
    if (finished) JoinRequestWorker();
    std::lock_guard<std::mutex> lock(g_requestMutex);
    if (g_batch != BatchState::Finished) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    if (g_managerStatus) {
        a_thread->PushInt(g_managerStatus);
    } else {
        const bool error = std::any_of(g_queue.begin(), g_queue.end(), [](const QueueEntry& entry) {
            return (entry.ticket->flags & Error) != 0;
        });
        ClearTickets(NumericFlag(a_thread, 0));
        a_thread->PushInt(error ? 2 : 0);
    }
    g_managerStatus = 0;
    g_batch = BatchState::Idle;
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_clearRequest(gmThread* a_thread) {
    const bool all = NumericFlag(a_thread, 0);
    std::lock_guard<std::mutex> lock(g_requestMutex);
    ClearTickets(all);
    if (all) {
        ++g_batchGeneration;
        g_workerResult.reset();
        g_workerComplete = false;
        g_batch = BatchState::Idle;
        g_managerStatus = 0;
    }
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_abortLoad(gmThread* a_thread) {
    (void)a_thread;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    if (g_batch == BatchState::Submitted && g_workerActive) g_abortRequested.store(true);
    return GM_OK;
}


int GM_CDECL gmf_ticket_getSize(gmThread* a_thread) {
    const auto ticket = GetTicket(*a_thread->GetThis());
    if (!ticket) return GM_EXCEPTION;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    a_thread->PushInt(ticket->size);
    return GM_OK;
}

int GM_CDECL gmf_ticket_getFilename(gmThread* a_thread) {
    const auto ticket = GetTicket(*a_thread->GetThis());
    if (!ticket) return GM_EXCEPTION;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    a_thread->PushNewString(ticket->path.c_str());
    return GM_OK;
}

int GM_CDECL gmf_ticket_getIfDone(gmThread* a_thread) {
    const auto ticket = GetTicket(*a_thread->GetThis());
    if (!ticket) return GM_EXCEPTION;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    a_thread->PushInt((ticket->flags & Done) != 0);
    return GM_OK;
}

int GM_CDECL gmf_ticket_getIfError(gmThread* a_thread) {
    const auto ticket = GetTicket(*a_thread->GetThis());
    if (!ticket) return GM_EXCEPTION;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    a_thread->PushInt((ticket->flags & Error) != 0);
    return GM_OK;
}

gmFunctionEntry s_SAVEREQUESTLib[] = {
    {"getSize", gmf_ticket_getSize},
    {"getIfError", gmf_ticket_getIfError},
    {"getIfDone", gmf_ticket_getIfDone},
    {"getFilename", gmf_ticket_getFilename},
};

gmVariable MakeTicket(gmMachine& machine, const std::string& path, gmint size,
                      RequestType type, std::string bytes = {}) {
    std::lock_guard<std::mutex> lock(g_requestMutex);
    if (g_batch != BatchState::Idle) return gmVariable::s_null;
    const auto ticket = std::make_shared<SaveTicket>(SaveTicket{type, path, size, std::move(bytes)});
    Enqueue(ticket);
    return gmVariable(machine.AllocUserObject(new TicketRef(ticket), g_saveRequestType));
}

int GM_CDECL gmf_SAVEDATA_reqGetFileSize(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(path, 0, "");
    a_thread->Push(MakeTicket(*a_thread->GetMachine(), path, 0, RequestType::FileSize));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_reqLoadFile(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(path, 0, "");
    gmMachine* machine = a_thread->GetMachine();
    const gmVariable sizeArg = a_thread->Param(1);
    long long requestedSize = 0;
    if (sizeArg.m_type == GM_INT) {
        requestedSize = sizeArg.m_value.m_int;
    } else {
        gmint sourceSize = 0;
        if (!GetTicketSize(sizeArg, sourceSize)) return GM_EXCEPTION;
        requestedSize = sourceSize;
    }
    if (requestedSize < 0 || requestedSize > std::numeric_limits<gmint>::max())
        return GM_EXCEPTION;
    a_thread->Push(MakeTicket(*machine, path, static_cast<gmint>(requestedSize), RequestType::Load));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_reqDelete(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(path, 0, "");
    a_thread->Push(MakeTicket(*a_thread->GetMachine(), path, 0, RequestType::Delete));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_reqSaveFromLoadRequest(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(dstPath, 0, "");
    gmVariable srcVar = a_thread->Param(1);
    std::string content;
    if (!ReadSaveTicketBytes(srcVar, content)) return GM_EXCEPTION;
    a_thread->Push(SaveRequestBytes(*a_thread->GetMachine(), dstPath, content));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_reqSaveString(gmThread* a_thread) {
    const int count = a_thread->GetNumParams();
    if (count < 2) return GM_EXCEPTION;
    GM_STRING_PARAM(filename, 0, "");
    GM_STRING_PARAM(content, 1, "");
    const bool compressed = count > 2 && a_thread->Param(2).m_value.m_int != 0;
    a_thread->Push(SaveRequestBytes(*a_thread->GetMachine(), filename, content, compressed));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_SaveAll(gmThread* a_thread) {
    const bool legacySaved = SaveData::FlushLegacyRequests();
    const bool transientSaved = SaveData::FlushTransient();
    a_thread->PushInt(legacySaved && transientSaved ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_AddString(gmThread* a_thread) {
    if (a_thread->GetNumParams() < 2) return GM_EXCEPTION;
    GM_STRING_PARAM(filename, 0, "");
    GM_STRING_PARAM(content, 1, "");
    const int area = a_thread->GetNumParams() > 2
        ? a_thread->Param(2).m_value.m_int : 0;
    a_thread->PushInt(SaveData::QueueLegacyString(filename, content, false, area) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_SAVEDATA_AddCompressedString(gmThread* a_thread) {
    if (a_thread->GetNumParams() < 2) return GM_EXCEPTION;
    GM_STRING_PARAM(filename, 0, "");
    GM_STRING_PARAM(content, 1, "");
    const int area = a_thread->GetNumParams() > 2
        ? a_thread->Param(2).m_value.m_int : 0;
    a_thread->PushInt(SaveData::QueueLegacyString(filename, content, true, area) ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_AddScreenShot(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_STRING_PARAM(path, 0, "");
    GM_INT_PARAM(area, 1, 0);
    GM_INT_PARAM(divisor, 2, 1);
    auto* renderer = GetEngineContext().renderer;
    std::string png;
    if (renderer && SaveData::CanQueueLegacySave() && renderer->CaptureSaveScreenshot(divisor, png))
        SaveData::QueueLegacyScreenshot(path, std::move(png), area);
    return GM_OK;
}
int GM_CDECL gmf_SAVEDATA_reqSaveScreenShot(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(path, 0, "");
    GM_INT_PARAM(divisor, 1, 1);
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        if (g_batch != BatchState::Idle) {
            a_thread->PushNull();
            return GM_OK;
        }
    }
    std::string png;
    auto* renderer = GetEngineContext().renderer;
    if (renderer) renderer->CaptureSaveScreenshot(divisor, png);
    if (png.size() > static_cast<std::size_t>(std::numeric_limits<gmint>::max())) png.clear();
    const auto size = static_cast<gmint>(png.size());
    a_thread->Push(MakeTicket(*a_thread->GetMachine(), path, size, RequestType::Write, std::move(png)));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_reqCreateSave(gmThread* a_thread) {
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        if (g_batch != BatchState::Idle) {
            a_thread->PushNull();
            return GM_OK;
        }
    }
    std::string icon;
    if (auto* files = GetEngineContext().fileHelper)
        files->ReadTextFile("PS3_Platformer/SaveIcon/ICON0.PNG", icon);
    if (icon.size() > static_cast<std::size_t>(std::numeric_limits<gmint>::max())) icon.clear();
    const auto size = static_cast<gmint>(icon.size());
    a_thread->Push(MakeTicket(*a_thread->GetMachine(), "ICON0.PNG", size, RequestType::Write, std::move(icon)));
    return GM_OK;
}
int GM_CDECL gmf_SAVEDATA_reqOSFreeSpace(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_INT_PARAM(requested, 0, 0);
    a_thread->Push(MakeTicket(*a_thread->GetMachine(), "", requested, RequestType::OSFreeSpace));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_addTicket(gmThread* a_thread) {
    std::lock_guard<std::mutex> lock(g_requestMutex);
    if (g_batch != BatchState::Idle || !a_thread->GetNumParams()) return GM_OK;
    if (auto ticket = GetTicket(a_thread->Param(0))) Enqueue(ticket);
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_calcNeededSpace(gmThread* a_thread) {
    std::lock_guard<std::mutex> lock(g_requestMutex);
    a_thread->PushInt(static_cast<gmint>(NeededSaveBytes(g_queue)));
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_resetLastRequests(gmThread*) {
    std::lock_guard<std::mutex> lock(g_requestMutex);
    for (const auto& entry : g_queue) {
        entry.ticket->flags = 0;
    }
    return GM_OK;
}

int GM_CDECL gmf_SAVEDATA_showNoSpaceOnMediaDialog(gmThread* a_thread) {
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        if (!g_noSpaceDialogShown) {
            g_noSpaceDialogShown = true;
            g_noSpaceRequestedBytes = a_thread->GetNumParams() ? a_thread->Param(0).m_value.m_int : 0;
            g_noSpaceDialogPending = true;
        }
    }
    a_thread->PushInt(1);
    return GM_OK;
}
int GM_CDECL gmf_SAVEDATA_showOsMsgDialog(gmThread* a_thread) {
    (void)a_thread;
    return GM_OK;
}

int GM_CDECL gmf_Dialog_SaveDialogUsrMsg(gmThread* a_thread) {
    if (a_thread->GetNumParams() < 1) return GM_EXCEPTION;
    a_thread->PushInt(0);
    return GM_OK;
}

bool SubmitWrites(std::vector<QueueEntry>& queue, bool stopOnError,
                  std::uint32_t& mediaBytes) {
    for (const auto& entry : queue) {
        if (g_abortRequested.load()) break;
        auto& ticket = *entry.ticket;
        if (ticket.flags & Error) {
            if (stopOnError) break;
            continue;
        }
        if (ticket.type != RequestType::Write) continue;
        ticket.flags |= Visited;
        mediaBytes -= static_cast<std::uint32_t>(ticket.size);
        if (!SaveData::WriteFile(ticket.path, ticket.bytes)) {
            ticket.flags |= Error;
            return false;
        }
    }
    return true;
}

void SubmitReads(std::vector<QueueEntry>& queue) {
    // The PS3 stat callback seeds the transfer cursor at its first matching
    // file. A missing or oversized load before that cursor remains unfinished.
    auto first = queue.end();
    for (auto it = queue.begin(); it != queue.end(); ++it) {
        if (g_abortRequested.load()) break;
        auto& ticket = *it->ticket;
        if (ticket.type == RequestType::Write) continue;
        if (ticket.type == RequestType::OSFreeSpace) {
            // The script ticket completes in the load stat callback; its size stays as requested.
            ticket.flags |= Visited;
            continue;
        }
        if (ticket.type == RequestType::Delete)
            it->deleteTarget = SaveData::FindDeleteTarget(ticket.path);
        const auto& path = ticket.type == RequestType::Delete ? it->deleteTarget : ticket.path;
        const auto size = path.empty() ? -1 : SaveData::FileSize(path);
        if (size < 0) {
            if (ticket.type == RequestType::FileSize) {
                ticket.size = 0;
                ticket.flags |= Visited;
            } else {
                ticket.flags |= Error | Missing;
            }
        } else if (ticket.type == RequestType::Load &&
                   static_cast<std::uint64_t>(size) > static_cast<std::uint32_t>(ticket.size)) {
            ticket.size = 0;
            ticket.flags |= Error | TooLarge;
        } else {
            ticket.size = static_cast<gmint>(size);
            if (first == queue.end()) first = it;
        }
    }
    for (auto it = first; it != queue.end(); ++it) {
        if (g_abortRequested.load()) break;
        auto& ticket = *it->ticket;
        ticket.flags |= Visited;
        if (ticket.flags & Error) continue;
        if (ticket.type == RequestType::Delete) {
            // Bind the delete to the file matched at the stat callback. A sibling
            // delete must not make it fall through to an older desktop filename.
            const auto& path = it->deleteTarget;
            if (path.empty() || SaveData::FindDeleteTarget(ticket.path) != path || !SaveData::DeleteFile(path)) {
                ticket.flags |= Error;
                break;
            }
            continue;
        }
        if (ticket.type != RequestType::Load) continue;
        std::string bytes;
        if (!SaveData::ReadFile(ticket.path, bytes) || bytes.size() != static_cast<std::uint32_t>(ticket.size)) {
            ticket.flags |= Error;
            break;
        }
        ticket.bytes = std::move(bytes);
        ticket.filled = true;
    }
}

WorkerResult ExecuteSaveDataBatch(std::vector<QueueEntry> queue,
                                  bool stopOnError, bool skipSpaceCheck,
                                  std::uint64_t generation) {
    WorkerResult result;
    result.queue = std::move(queue);
    result.generation = generation;
    result.mediaBytes = AvailableSaveBytes();

    const auto writes = std::count_if(result.queue.begin(), result.queue.end(),
        [](const QueueEntry& entry) { return entry.ticket->type == RequestType::Write; });
    if (writes && !skipSpaceCheck &&
        NeededSaveBytes(result.queue) > result.mediaBytes) {
        result.managerStatus = 6;
    } else if ((!writes || SubmitWrites(result.queue, stopOnError, result.mediaBytes)) &&
               static_cast<std::size_t>(writes) != result.queue.size()) {
        if (writes) result.mediaBytes = AvailableSaveBytes();
        SubmitReads(result.queue);
    }
    if (g_abortRequested.load()) result.managerStatus = 0x40;
    for (const auto& entry : result.queue) {
        auto& flags = entry.ticket->flags;
        if (flags & Visited) flags = (flags & ~Visited) | Done;
    }
    return result;
}

} // namespace

void ServiceSaveDataRequests() {
    bool finished;
    bool showNoSpaceDialog;
    gmint requestedBytes;
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        MergeCompletedRequestLocked();
        finished = g_batch == BatchState::Finished;
        showNoSpaceDialog = g_noSpaceDialogPending;
        requestedBytes = g_noSpaceRequestedBytes;
        g_noSpaceDialogPending = false;
    }
    if (finished) JoinRequestWorker();
    if (showNoSpaceDialog) {
        auto& showMessage = GetEngineContext().showMessage;
        char message[160];
        if (requestedBytes > 0)
            std::snprintf(message, sizeof(message), "There is not enough free space to save the game.\nSpace needed: %d KiB.", requestedBytes / 1024);
        else
            std::snprintf(message, sizeof(message), "There is not enough free space to save the game.");
        if (showMessage) showMessage("Not enough space", message);
        else std::fprintf(stderr, "Save data: not enough free space. %s\n", message);
    }
}

void ShutdownSaveDataRequests() {
    JoinRequestWorker();
    std::lock_guard<std::mutex> lock(g_requestMutex);
    MergeCompletedRequestLocked();
}

bool GetSaveTicketInfo(const gmVariable& value, std::string& path, bool& error) {
    const auto ticket = GetTicket(value);
    if (!ticket) return false;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    path = ticket->path;
    error = (ticket->flags & Error) != 0;
    return true;
}

bool ReadSaveTicketBytes(const gmVariable& value, std::string& bytes) {
    const auto ticket = GetTicket(value);
    if (!ticket) return false;
    std::lock_guard<std::mutex> lock(g_requestMutex);
    if ((ticket->type != RequestType::Write && ticket->type != RequestType::Load) ||
        (ticket->flags & Error) || (ticket->type == RequestType::Load && !ticket->filled)) return false;
    bytes = ticket->bytes;
    return true;
}

gmVariable SaveRequestBytes(gmMachine& machine, const std::string& filename,
                            const std::string& bytes, bool compressed) {
    std::string payload;
    if (compressed) {
        SaveData::CompressString(bytes, payload);
    } else {
        payload = bytes;
    }
    if (payload.size() > static_cast<std::size_t>(std::numeric_limits<gmint>::max())) payload.clear();
    const auto size = static_cast<gmint>(payload.size());
    return MakeTicket(machine, filename, size, RequestType::Write, std::move(payload));
}

void RegisterSaveDataBindings(gmMachine& a_machine) {
    ShutdownSaveDataRequests();
    {
        std::lock_guard<std::mutex> lock(g_requestMutex);
        g_queue.clear();
        g_mediaBytes = AvailableSaveBytes();
        g_batch = BatchState::Idle;
        g_managerStatus = 0;
        g_workerResult.reset();
        g_workerComplete = false;
        ++g_batchGeneration;
    }
    a_machine.RegisterLibraryFunction("SAVEDATA_getSystemFreeSpaceQuota", gmf_SAVEDATA_getSystemFreeSpaceQuota);
    a_machine.RegisterLibraryFunction("SAVEDATA_getSystemFreeSpaceMedia", gmf_SAVEDATA_getSystemFreeSpaceMedia);
    a_machine.RegisterLibraryFunction("SAVEDATA_setSaveSystemSafe", gmf_SAVEDATA_setSaveSystemSafe);
    a_machine.RegisterLibraryFunction("SAVEDATA_doRequest", gmf_SAVEDATA_doRequest);
    a_machine.RegisterLibraryFunction("SAVEDATA_isRequestDone", gmf_SAVEDATA_isRequestDone);
    a_machine.RegisterLibraryFunction("SAVEDATA_processRequest", gmf_SAVEDATA_processRequest);
    a_machine.RegisterLibraryFunction("SAVEDATA_clearRequest", gmf_SAVEDATA_clearRequest);
    a_machine.RegisterLibraryFunction("SAVEDATA_abortLoad", gmf_SAVEDATA_abortLoad);

    g_saveRequestType = a_machine.CreateUserType("SAVEREQUEST");
    a_machine.RegisterTypeLibrary(g_saveRequestType, s_SAVEREQUESTLib,
                                  sizeof(s_SAVEREQUESTLib) / sizeof(s_SAVEREQUESTLib[0]));
    a_machine.RegisterUserCallbacks(g_saveRequestType, nullptr, DestroyTicket, nullptr);

    a_machine.RegisterLibraryFunction("SAVEDATA_reqGetFileSize", gmf_SAVEDATA_reqGetFileSize);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqLoadFile", gmf_SAVEDATA_reqLoadFile);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqDelete", gmf_SAVEDATA_reqDelete);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqSaveFromLoadRequest", gmf_SAVEDATA_reqSaveFromLoadRequest);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqSaveString", gmf_SAVEDATA_reqSaveString);
    a_machine.RegisterLibraryFunction("SAVEDATA_SaveAll", gmf_SAVEDATA_SaveAll);
    a_machine.RegisterLibraryFunction("SAVEDATA_AddString", gmf_SAVEDATA_AddString);
    a_machine.RegisterLibraryFunction("SAVEDATA_AddCompressedString", gmf_SAVEDATA_AddCompressedString);
    a_machine.RegisterLibraryFunction("SAVEDATA_AddScreenShot", gmf_SAVEDATA_AddScreenShot);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqSaveScreenShot", gmf_SAVEDATA_reqSaveScreenShot);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqCreateSave", gmf_SAVEDATA_reqCreateSave);
    a_machine.RegisterLibraryFunction("SAVEDATA_reqOSFreeSpace", gmf_SAVEDATA_reqOSFreeSpace);
    a_machine.RegisterLibraryFunction("SAVEDATA_addTicket", gmf_SAVEDATA_addTicket);
    a_machine.RegisterLibraryFunction("SAVEDATA_addTicketReq", gmf_SAVEDATA_addTicket);
    a_machine.RegisterLibraryFunction("SAVEDATA_calcNeededSpace", gmf_SAVEDATA_calcNeededSpace);
    a_machine.RegisterLibraryFunction("SAVEDATA_resetLastRequests", gmf_SAVEDATA_resetLastRequests);
    a_machine.RegisterLibraryFunction("SAVEDATA_showNoSpaceOnMediaDialog", gmf_SAVEDATA_showNoSpaceOnMediaDialog);
    a_machine.RegisterLibraryFunction("SAVEDATA_showOsMsgDialog", gmf_SAVEDATA_showOsMsgDialog);
    a_machine.RegisterLibraryFunction("DIALOG_SaveDialogUsrMsg", gmf_Dialog_SaveDialogUsrMsg);
}
