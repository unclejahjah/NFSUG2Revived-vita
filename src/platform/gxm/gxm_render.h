#ifndef PLATFORM_GXM_RENDER_H_
#define PLATFORM_GXM_RENDER_H_

// Direct3D frames on SceGxm (platform/render.h): GPU memory, resources, frame slots (game thread) and the
// drawing of a frame's scenes (render thread). Used by gxm_device.cpp.

#include "draw_sort.h"
#include <platform/gxm.h>
#include <platform/switches.h>
#include <platform/render.h>
#include <platform/sync.h>
#include <psp2/gxm.h>
#include <psp2/kernel/sysmem.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <unordered_map>
#include <vector>

namespace pf { namespace gxm {

// Sub-allocates GPU-mapped memory blocks (first fit, coalescing free list); callers serialise calls.
class GpuHeap
{
public:
    GpuHeap(const char* name, SceKernelMemBlockType type, uint32_t chunkSize, uint32_t attributes);
    ~GpuHeap();
    // Null when no block can be added; quiet: no failure counted or logged.
    void* allocate(uint32_t size, uint32_t alignment, bool quiet = false);
    // Counts and logs a failed allocation.
    void failed(uint32_t size);
    void free(void* pointer);
    uint32_t usedBytes() const { return m_usedBytes; }
    uint32_t totalBytes() const { return m_totalBytes; }
    uint32_t largestHole() const;
    uint32_t sizeOf(void* pointer) const;
    // Most bytes of chunks (0: no limit); the last chunk takes what is left.
    void setLimit(uint32_t bytes) { m_limit = bytes; }
    // Empty chunks beyond one spare go back to the system.
    void setShrink(bool on) { m_shrink = on; }
    // Every empty chunk goes back, the spare too.
    void trimEmpty();

private:
    struct Chunk
    {
        SceUID                          uid;
        uint8_t*                        base;
        uint32_t                        size;
        std::map<uint32_t, uint32_t>    holes;      // offset -> size
    };
    bool addChunk(uint32_t minimum);
    void trim(Chunk* chunk);

    const char*                         m_name;
    SceKernelMemBlockType               m_type;
    uint32_t                            m_chunkSize;
    uint32_t                            m_attributes;
    std::vector<Chunk*>                 m_chunks;
    std::unordered_map<void*, std::pair<Chunk*, uint32_t>> m_used;   // pointer -> chunk, size
    uint32_t                            m_usedBytes = 0;
    uint32_t                            m_totalBytes = 0;
    uint32_t                            m_limit = 0;
    uint32_t                            m_failures = 0;
    bool                                m_full = false;     // the last chunk asked for could not be had
    bool                                m_shrink = false;
};

// GPU-read memory (MAIN_NC) for what frames in flight read: chunks are reused once every frame that used them is
// finished. One thread uses a pool.
class FramePool
{
public:
    typedef bool (*Finished)(void* context, uint32_t frameIndex);

    FramePool(const char* name, uint32_t chunkSize) : m_name(name), m_chunkSize(chunkSize) {}
    ~FramePool();
    // The frame the next allocations belong to; the current chunk is read by it too.
    void begin(uint32_t frameIndex, Finished finished, void* context);
    void* allocate(uint32_t size, uint32_t alignment);
    // A whole free chunk of at least minimum bytes, which becomes the current one.
    void* take(uint32_t minimum, uint32_t* size);

private:
    struct Chunk
    {
        SceUID      uid;
        uint8_t*    base;
        uint32_t    size, used, lastUse;
    };
    int freeChunk(uint32_t minimum);

    const char*         m_name;
    uint32_t            m_chunkSize;
    std::vector<Chunk>  m_chunks;
    int                 m_current = -1;
    uint32_t            m_frame = 0;
    Finished            m_finished = nullptr;
    void*               m_context = nullptr;
};

// Cached host memory for the CPU-side words of precomputed objects; valid until reset (the next frame).
class HostArena
{
public:
    ~HostArena();
    void reset() { m_block = 0; m_used = 0; }
    void* allocate(uint32_t size);

private:
    enum { BlockSize = 64 * 1024 };
    std::vector<uint8_t*>   m_blocks;
    size_t                  m_block = 0;
    uint32_t                m_used = 0;
};

struct Texture : render::TextureStorage
{
    void*               data;
    uint32_t            bytes;
    uint32_t            faceStride;
    uint32_t            stride;         // targets: row bytes of a 2D target
    SceGxmTexture       texture;
    SceGxmColorSurface  surfaces[6];    // targets: per face
    uint32_t            lastTicket = 0; // game thread: the last queued upload that writes or reads it
};

struct Depth : render::DepthStorage
{
    void*                       data;
    void*                       stencil;
    SceGxmDepthStencilSurface   surface;
    SceGxmDepthStencilSurface   msaaSurface;    // the same memory as samples of the msaa mode (samples > 1)
    uint8_t                     samples = 1;    // values per pixel in data: 1, 2 or 4 (msaa)
};

struct Buffer : render::BufferStorage
{
};

class FrameRenderer
{
public:
    enum
    {
        Slots = 3
    };

    bool init(SceGxmContext* context, SceGxmShaderPatcher* patcher, volatile unsigned int* notifications);
    void shutdown();

    // Game thread.
    render::Frame* beginFrame(uint32_t width, uint32_t height);
    // The slot of a frame begun; the device queues it for the render thread.
    void submitted(render::Frame* frame, uint32_t vblanks);
    uint32_t completedFrame();
    uint32_t lastIndex() const { return m_lastIndex; }
    uint32_t lastSubmitted() const { return m_lastSubmitted; }
    // Program list file: the vertex programs (with their layouts) and fragment programs created, so that a later run
    // creates them before the game draws. Load: before the first frame, while no other thread draws or registers
    // layouts; the number created. Save: after the render thread has stopped.
    uint32_t loadPrograms(const char* path);
    void savePrograms(const char* path) const;
    render::TextureStorage* createTexture(const render::TextureDesc& desc);
    void writeTexture(render::TextureStorage* texture, uint32_t face, uint32_t level, const void* data, uint32_t pitch);
    void readTexture(const render::TextureStorage* texture, uint32_t face, uint32_t level, void* data, uint32_t pitch);
    void copyTexture(render::TextureStorage* to, const render::TextureStorage* from);
    // The same write and copy on a job worker; the result is the upload's ticket. Uploads that touch one texture
    // run in the order they were queued; data must stay unchanged until uploadDone(ticket).
    uint32_t writeTextureAsync(render::TextureStorage* texture, uint32_t face, uint32_t level, const void* data,
                               uint32_t pitch);
    uint32_t copyTextureAsync(render::TextureStorage* to, const render::TextureStorage* from);
    // Game thread: uploads queued in between run as one task.
    void beginUploads();
    void endUploads();
    // samples: 1, or 2 or 4 for a depth that msaa scenes of that mode can use.
    render::DepthStorage* createDepth(uint32_t width, uint32_t height, uint32_t samples);
    render::BufferStorage* createBuffer(uint32_t size);
    void release(render::TextureStorage* texture);
    void release(render::DepthStorage* depth);
    void release(render::BufferStorage* buffer);

    // Any thread. Ticket 0 is always done.
    bool uploadDone(uint32_t ticket);
    uint32_t textureBytesInUse() const { return m_textureHeap ? m_textureHeap->usedBytes() : 0; }
    TextureMemory textureMemory();
    void collectTextures();
    void waitUpload(uint32_t ticket);
    // Until the queued writes into the texture are finished.
    void waitWrites(const render::TextureStorage* texture);

    // Render thread. Back buffer scenes go to the display surface when the frame's back buffer has the display
    // size, or when stretchDirect (the back buffer fills the display, no gamma) and none of them uses depth;
    // else to the slot's offscreen target. Shown::presentScene: the caller must add a scene that shows the frame
    // (the offscreen target scaled, or black when nothing drew the display); that scene then writes Shown::done,
    // else the frame's last scene does. Shown is read before the frame's scenes are submitted: once the last one
    // writes the done notification, the game thread may reuse the slot and its frame.
    struct Shown
    {
        bool                presentScene;
        bool                offscreen;      // texture holds the offscreen back buffer
        SceGxmTexture       texture;
        SceGxmNotification* done;
        uint32_t            vblanks;
        uint32_t            firstEndUs;     // limiter_log: after the first sceGxmEndScene, 0 none
    };
    Shown drawFrame(const render::Frame& frame, const SceGxmColorSurface* display, SceGxmSyncObject* displaySync,
                    bool stretchDirect);
    // debug_plan_check: a pass that keeps the frame's slot.
    void setCheckPass(bool on) { m_checkPass = on; }

private:
    struct Slot
    {
        render::Frame                   frame;
        std::vector<render::Scene>      scenes;
        std::vector<render::DrawCall>   draws;
        std::vector<render::Viewport>   viewports;
        std::vector<float>              constants;
        void*                           vertices = nullptr;
        SceGxmNotification              done = {};
        bool                            inFlight = false;
        uint32_t                        vblanks = 2;
        Texture*                        offscreen = nullptr;    // back buffer when not the display size
        bool                            direct = false;         // back buffer scenes drawn to the display
    };
    // Per scene of the frame being drawn (render thread).
    struct ScenePlan
    {
        bool        depthUsed;      // cleared or tested by a draw
        bool        skipped;        // only colour clears: drawn at the start of scene carriedTo instead
        uint32_t    carriedTo;
        bool        msaa;           // multisampled (setting msaa): colour downscaled when stored, depth per sample
        bool        storesDepth;    // the next scene using its depth continues with it
        SceGxmColorSurface          msaaColor;      // the target's surface with the downscale mode
        // Where it draws.
        const SceGxmColorSurface*   color;
        SceGxmSyncObject*           sync;
        uint32_t                    width, height;
        float                       scaleX, scaleY;
        uint32_t                    firstOrder, orderCount;     // its draws in m_order
        uint32_t                    firstJob, jobCount;
    };
    void planFrame(const render::Frame& frame, bool stretchDirect);
    // After the rest of planFrame: ScenePlan::msaa and storesDepth.
    void planMsaa(const render::Frame& frame);
    // After planFrame.
    bool presentScene(const render::Frame& frame) const;
    const SceGxmTexture* offscreen(const render::Frame& frame) const;
    // Moves the alpha-tested draws of a scene's order after the opaque draws that follow them up to the next draw
    // that is not depth-tested LESS/LESSEQUAL with depth write, full colour mask and no blend (setting alpha_draw_order).
    void sortScene(const render::Frame& frame, uint32_t scene);
    void logScenes(const render::Frame& frame);
    // timing_log: HSR flush transitions (alpha-tested to opaque or blended draw) before and after sortScene.
    struct SortStats
    {
        uint32_t    frames = 0;
        uint64_t    draws = 0, discards = 0, before = 0, after = 0;     // largest scene of each frame
        uint64_t    allBefore = 0, allAfter = 0;                        // every scene
        uint32_t    largest = 0, largestDiscards = 0, largestBefore = 0, largestAfter = 0;  // this frame
    };
    struct Pending
    {
        int         kind;           // 0 texture, 1 depth, 2 buffer
        void*       object;
        uint32_t    after;          // freed once this frame is finished
        uint32_t    bytes;          // texture heap bytes
    };
    struct VertexProgram
    {
        SceGxmShaderPatcherId           id = nullptr;
        const SceGxmProgram*            program = nullptr;
        std::vector<const SceGxmProgramParameter*> fields;
        std::vector<int16_t>            direct;             // per field: float offset for memcpy, -1 uses the library
        uint32_t                        uniformBytes = 0;   // default uniform buffer
    };
    struct FragmentProgram
    {
        SceGxmShaderPatcherId           id = nullptr;
        const SceGxmProgram*            program = nullptr;
        std::vector<const SceGxmProgramParameter*> fields;
        std::vector<int16_t>            direct;             // as VertexProgram::direct
        uint32_t                        uniformBytes = 0;
        unsigned int                    units[render::MaxSamplers] = {};
        bool                            owned = false;      // registered here (not a copy of another entry)
    };
    enum
    {
        Variants = 1 + render::FactorCount      // plain, alpha test, the blend factor outputs
    };

    // A patched program and what its precomputed objects need.
    struct VertexEntry
    {
        SceGxmVertexProgram*    program = nullptr;
        uint8_t                 source = 0;         // render::VertexProgram
        uint32_t                drawSize = 0, stateSize = 0, uniformBytes = 0;
        uint32_t                reservedBytes = 0;  // sceGxmReserveVertexDefaultUniformBuffer's size
    };
    struct FragmentEntry
    {
        SceGxmFragmentProgram*  program = nullptr;
        uint32_t                stateSize = 0, uniformBytes = 0;
        uint32_t                reservedBytes = 0;  // sceGxmReserveFragmentDefaultUniformBuffer's size
    };
    struct DrawPrograms
    {
        const VertexEntry*      vertex;
        const FragmentEntry*    fragment;
    };
    // What a context was last given within a scene or command list.
    struct ContextState
    {
        render::DrawState       last;
        bool                    valid = false;
        uint32_t                vertexConstants = 0, fragmentConstants = 0;
        uint16_t                viewport = 0xffff;
        const VertexEntry*      vertex = nullptr;
        const FragmentEntry*    fragment = nullptr;
        float                   scaleX = 1.0f, scaleY = 1.0f;   // back buffer to display, this scene

        void reset(float x, float y) { valid = false; viewport = 0xffff; scaleX = x; scaleY = y; }
    };
    // A thread that records draws: its context and the memory of its precomputed objects.
    struct Recorder
    {
        SceGxmContext*          context = nullptr;
        ContextState            state;
        bool                    precomputed = false;    // m_precomputed at the start of the frame
        FramePool               data{"gxm_draws", 512 * 1024};
        HostArena               words;
        struct CachedTexture
        {
            const void*         key = nullptr;
            SceGxmTexture       base;
            render::Sampler     sampler;
            SceGxmTexture       result;
        };
        CachedTexture           textures[64];           // samplerTexture results (gxm_texture_cache)
    };
    // A thread recording command lists: a deferred context and the pools its memory callbacks draw from.
    struct Worker
    {
        FrameRenderer*          owner = nullptr;
        Recorder                recorder;
        FramePool               vdm{"gxm_list_vdm", 64 * 1024};
        FramePool               vertex{"gxm_list_vertex", 256 * 1024};
        FramePool               fragment{"gxm_list_fragment", 64 * 1024};
        void*                   hostMem = nullptr;
        uint32_t                frame = 0;      // frame its pools were begun for
        Thread*                 thread = nullptr;
        uint8_t                 index = 0;      // in m_workers
    };
    // A range of a scene's draws recorded into one command list, by the worker that claims it and perhaps by the
    // render thread too (recordings 0 and 1); the first recording finished is used.
    struct Job
    {
        uint32_t                scene, begin, end;  // m_order range
        SceGxmCommandList       lists[2];
        bool                    ok[2];
        std::atomic<int8_t>     used{-1};           // the recording used, -1 while none is finished
        std::atomic<bool>       abandon{false};     // a recording is finished: the other one stops
    };
    // m_claim: the next job to claim (bits 0-9), the job count (10-19) and the recordLists call (20-31).
    enum : uint32_t
    {
        MaxJobs = 511,
        ClaimCountShift = 10,
        ClaimGenerationShift = 20,
        ClaimIndexMask = (1u << ClaimCountShift) - 1
    };

    // A queued write (from null) or copy.
    struct Upload
    {
        FrameRenderer*      owner;
        uint32_t            ticket, after;      // after: the upload it waits for, 0 for none
        Texture*            to;
        const Texture*      from;
        uint32_t            face, level, pitch;
        const void*         data;
    };
    // Uploads posted together, run in order.
    struct UploadBatch
    {
        FrameRenderer*          owner;
        std::vector<Upload*>    uploads;
    };
    uint32_t queueUpload(Upload* upload);
    static void runUpload(void* upload);
    static void runUploadBatch(void* batch);
    void write(const Upload& upload);
    void flushUploads();
    // Game thread: before the CPU reads or writes a texture directly.
    void settle(const Texture* texture);
    // Render thread: before the frame's scenes are drawn.
    void waitFrameUploads(const render::Frame& frame);
    // Under m_heapLock.
    void freePending();
    void destroy(int kind, void* object);
    void queueRelease(int kind, void* object, uint32_t after, uint32_t bytes);
    // A texture heap block; on failure frees what is finished, then waits a little for submitted frames.
    void* allocateTexture(uint32_t bytes, uint32_t alignment);
    bool waitForPending();
    const VertexEntry* vertexProgram(uint8_t program, uint8_t layout);
    const FragmentEntry* fragmentProgram(const render::DrawState& state, bool msaa);
    // The draw runs world_f_half (particle_precision=half).
    bool halfPrecision(const render::DrawState& state) const;
    // Creates the fragment program of a cache key (fragmentKey) and adds it to the cache.
    const FragmentEntry* createFragment(uint64_t key);
    SceGxmRenderTarget* renderTarget(uint32_t width, uint32_t height, bool msaa);
    static bool finished(void* self, uint32_t frameIndex);
    // Patched programs of every draw (render thread; creates them on first use).
    void preparePrograms(const render::Frame& frame);
    void draw(Recorder& recorder, const render::Frame& frame, uint32_t index);
    void drawPrecomputed(Recorder& recorder, const render::Frame& frame, uint32_t index);
    void setFixedState(ContextState& c, SceGxmContext* context, const render::Frame& frame, const render::DrawCall& d,
                       bool first);
    SceGxmTexture samplerTexture(Recorder& r, const render::DrawState& s, uint32_t i) const;
    SceGxmTexture buildTexture(const render::DrawState& s, uint32_t i) const;
    void upload(void* buffer, const render::UniformField* fields, uint8_t count,
                const std::vector<const SceGxmProgramParameter*>& parameters, const std::vector<int16_t>& direct,
                const float* constants);
    // Command lists (setting gxm_lists): workers on the render core, core 3 (core3_tasks=helpers) and core 2 record the
    // frame's scenes in ranges; the immediate context executes the lists in order.
    void initLists();
    void shutdownLists();
    bool createWorker(Worker& worker);
    static int workerEntry(void* worker);
    static void* listMemory(FramePool& pool, SceSize requested, SceSize* size);
    static void* vdmMemory(void* worker, SceSize requested, SceSize* size);
    static void* vertexMemory(void* worker, SceSize requested, SceSize* size);
    static void* fragmentMemory(void* worker, SceSize requested, SceSize* size);
    bool recordLists(const render::Frame& frame);
    void runJobs(Worker& worker);
    // Records a job into list; stops early (the list is not used) when the job's abandon flag is set.
    bool recordJob(Worker& worker, const render::Frame& frame, const Job& job, SceGxmCommandList* list);
    void beginWorkerFrame(Worker& worker, const render::Frame& frame);
    // A recorder ended its recording of a job; true when it is the one used.
    static bool finishJob(Job& job, uint32_t recording, bool ok, const SceGxmCommandList& list);
    // Render thread: records the jobs the workers have not finished, until every job is done.
    void stealJobs(const render::Frame& frame);
    // A helper thread leaves runJobs; wakes waitRecorders when it was the last.
    void leaveRecording();
    // Waits until no helper thread reads a frame's draws any more.
    void waitRecorders();

    SceGxmContext*          m_context = nullptr;
    SceGxmShaderPatcher*    m_patcher = nullptr;
    GpuHeap*                m_textureHeap = nullptr;
    GpuHeap*                m_bufferHeap = nullptr;
    Slot                    m_slots[Slots];
    uint32_t                m_lastIndex = 0;
    uint32_t                m_lastSubmitted = 0;
    uint32_t                m_completed = 0;
    std::vector<Pending>    m_pending;
    LwMutex*                m_heapLock = nullptr;       // texture heap, m_pending and the counts below
    NFSU_DEV_FIELD(bool, m_instantFree, true);          // setting texture_instant_free
    uint32_t                m_pendingBytes = 0;
    uint32_t                m_textureFailures = 0, m_instantFrees = 0, m_queuedFrees = 0, m_rescued = 0;
    uint32_t                m_peakUsed = 0, m_peakPending = 0;
    SceUID                  m_sequenceUid = -1;
    uint16_t*               m_sequence = nullptr;       // 0..65535
    SceUID                  m_arenaUid = -1;
    Texture*                m_black = nullptr;          // read by samplers without a texture
    Texture                 m_backBuffer{};             // render::backBufferTexture() in the frame being drawn
    const render::TextureStorage* m_backSentinel = render::backBufferTexture();
    uint32_t                m_nextTicket = 1;
    Mutex*                  m_uploadLock = nullptr;
    CondVar*                m_uploadDone = nullptr;
    std::vector<uint32_t>   m_uploading;                // tickets queued and not finished, ascending (m_uploadLock)
    std::atomic<uint32_t>   m_firstUploading{0xffffffffu};  // m_uploading.front(), all ones when empty
    bool                    m_batching = false;
    std::vector<Upload*>    m_batch;                    // game thread: queued since beginUploads, not yet posted
    std::atomic<uint32_t>   m_batchFirst{0xffffffffu};  // first ticket of m_batch, all ones when empty

    VertexProgram           m_vertexPrograms[render::VpCount];
    FragmentProgram         m_fragmentPrograms[render::FpCount][Variants];
    SceGxmShaderPatcherId   m_worldHalf = nullptr;      // world_f_half for particle_precision=half
    bool                    m_particleHalf = false;
    std::unordered_map<uint32_t, VertexEntry>              m_vertexCache;
    std::unordered_map<uint64_t, FragmentEntry>            m_fragmentCache;
    bool                    m_loadingPrograms = false;  // loadPrograms runs: creations are not render thread work
    std::map<uint32_t, SceGxmRenderTarget*>                 m_targets;

    // Render thread (and workers, read only while they record).
    std::atomic<bool>           m_precomputed{false};   // precomputed states and draws (setting gxm_precomputed)
    bool                        m_directUniforms = true;    // setting gxm_direct_uniforms
    bool                        m_textureCache = true;      // setting gxm_texture_cache
    NFSU_DEV_FIELD(bool, m_cullSwap, false);            // D3DCULL_CW drawn as SCE_GXM_CULL_CCW and back (cull_swap)
    Recorder                    m_main;                 // the immediate context
    std::vector<DrawPrograms>   m_programs;             // per draw of the frame being drawn
    std::vector<ScenePlan>      m_plan;
    std::vector<uint32_t>       m_order;                // draw indices of the scenes, carried clears first
    NFSU_DEV_FIELD(bool, m_drawSort, true);             // setting alpha_draw_order
    bool                        m_checkPass = false;
#ifdef DEV_TOOLS
    bool                        m_sceneLog = false;     // setting gpu_scene_log
    // debug_occlusion_frames: depth-writing draws replayed with depth EQUAL and the visibility test.
    struct OcclusionDraw
    {
        uint32_t    scene, draw;
    };
    static const uint32_t       OcclusionMax = 16384;   // visibility indices per GPU core
    std::vector<OcclusionDraw>  m_occlusionDraws;
    SceUID                      m_visibilityUid = -1;
    uint32_t*                   m_visibility = nullptr; // OcclusionMax words per GPU core
    bool                        m_occlusionPass = false;
    uint32_t                    m_occlusionIndex = 0;
    bool startOcclusion();
    void replayOcclusion(const render::Frame& frame, uint32_t scene, const ScenePlan& p);
    void finishOcclusion(const render::Frame& frame, int label);
    // debug_visibility_bake: appends the frame's objects, visible or not, to visibility_bake.bin.
    void bakeOcclusion(const render::Frame& frame);
    FILE*                       m_bake = nullptr;
    uint32_t                    m_bakeFrames = 0;
#endif
    NFSU_DEV_FIELD(uint32_t, m_skipVp, 0);              // debug_skip_vp: program bit mask not drawn
    NFSU_DEV_FIELD(uint32_t, m_skipFp, 0);              // debug_skip_fp
    NFSU_DEV_FIELD(uint32_t, m_maxDraws, 0);            // debug_max_draws: draws kept per frame, 0 all
    std::vector<HeldDraw>       m_held;                 // sortScene
    SortStats                   m_sortStats;
    NFSU_DEV_FIELD(float, m_sceneScale, 1.0f);          // debug_scene_scale: every scene's viewport scale
    uint32_t                    m_sceneSignature = 0, m_sceneLogs = 0, m_sceneLogFrame = 0;
    // The msaa mode of the frame being drawn (Frame::msaaSamples).
    SceGxmMultisampleMode       m_msaa = SCE_GXM_MULTISAMPLE_NONE;
    uint32_t                    m_msaaSamples = 1;
    uint32_t                    m_msaaModeShown = 1;    // samples of the last planned frame, for the log
    bool                        m_msaaFailed = false;   // the GPU refused a multisampled scene
    uint32_t                    m_msaaSignature = 0, m_msaaLogs = 0;    // msaa scene layout last logged
    uint32_t                    m_depthLogs = 0;        // game thread: createDepth
    std::vector<uint8_t>        m_drawMsaa;             // per draw of the frame being drawn: in an msaa scene

    // Command lists. m_workers[0] is the render thread's own deferred context.
    std::vector<Worker*>        m_workers;
    Mutex*                      m_jobLock = nullptr;
    CondVar*                    m_recordersDone = nullptr;    // waitRecorders sleeps on it with m_jobLock
    Semaphore*                  m_wake = nullptr;
    std::unique_ptr<Job[]>      m_jobs;                 // MaxJobs; written by the render thread while none is claimable
    uint32_t                    m_jobCount = 0;
    const render::Frame*        m_jobFrame = nullptr;
    std::atomic<uint32_t>       m_claim{0};
    uint32_t                    m_jobGeneration = 0;    // counts recordLists calls
    std::atomic<uint32_t>       m_recording{0};         // helper threads inside runJobs
    std::atomic<uint32_t>       m_recorderWaiters{0};   // threads inside waitRecorders
    std::atomic<bool>           m_stop{false};
};

}}

#endif
