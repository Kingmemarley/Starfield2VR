#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

#include <d3d12.h>
#include <wrl.h>

#include <DescriptorHeap.h>

namespace vrmod {
// (fix213) A gun's scope seen through in VR: its eyepiece drawn into an eye's picture as it is handed to the headset.
//
// Two ways, chosen by the game side for each frame:
// - The scoped eye (full stereo): the right eye's view of the world was itself drawn as the scope's view that frame (its camera
//   moved onto the gun's sight line, its lens narrowed by the magnification). Its picture gets the eyepiece: everything outside a
//   round window blacked out, a dark rim inside it and a crosshair on the point the shots land. Nothing else is drawn: the picture
//   was made by the game itself.
// - The magnified crop (mono, or full stereo with the left eye dominant): an eye's picture gets the same eyepiece, filled with the
//   part of a picture around the shots' point, magnified (the other eye's picture in full stereo, which sees past the scope rather
//   than into it; the one picture in mono). Cheap, softer than a real view.
// One small pipeline, made once for the headset images' format; one full-screen triangle a draw. No picture of its own.
class ScopeSight {
public:
    static ScopeSight& get();

    // The eyepiece as an eye sees it: tangents of its view (x right, y up, per unit ahead).
    struct Eyepiece {
        float centre[2]{};  // the eyepiece's middle (the sight line's way)
        float radius{0.0f}; // its radius (the tangent of half its size, smaller as the eye leaves the line)
        float point[2]{};   // where the shots land (the crosshair)
        bool reticle{true};
    };
    // (The game side, StereoView, as it places the right eye's camera as the scope for `frame`.) That frame's right view's picture is
    // the scope's view: it gets this eyepiece in whichever eye's image it is copied into.
    // False: refused (its numbers not sensible): the view must then not be narrowed.
    bool set_scope_picture(uint32_t frame, const Eyepiece& eyepiece, float magnification);
    // (The game side, ScopeView.) That frame's `eye` image (0 left, 1 right) gets the magnified crop: from the picture copied into it
    // (`from_other` false: mono's one picture) or from the other eye's picture (full stereo). `source_point`: the shots' point in the
    // source picture's view (tangents); the crop is magnified about it.
    void set_crop(uint32_t frame, int eye, bool from_other, const Eyepiece& eyepiece, const float source_point[2], float magnification);
    // The right view's picture of `frame` is the scope's view (the laser's beam is not drawn into it: it would be drawn with the eye's
    // lens).
    bool is_scope_picture(uint32_t frame) const;
    // The magnified crop is not being drawn lately: its last draw found no picture to take it from, or as many of its draws in the last
    // two seconds failed as were drawn (the game side then hides nothing for it).
    bool crop_failing() const;

    // The setting (Scopes): off, nothing is made or drawn.
    void set_enabled(bool on);
    bool enabled() const { return m_enabled.load(std::memory_order_relaxed); }
    // Its pipeline is made for the headset images (the game side uses the scoped eye only then: never a narrowed view without its
    // eyepiece).
    bool ready() const { return m_ready.load(std::memory_order_acquire); }

    // A picture an eye's image may be filled from.
    struct Source {
        ID3D12Resource* resource{nullptr};
        D3D12_RESOURCE_STATES state{D3D12_RESOURCE_STATE_PRESENT};
        float frustum[4]{}; // its view's tangents: left, right, up, down
    };
    // (The present thread, after a picture of `frame` was copied into the image `target` of eye `eye`, in the render target state.)
    // `picture`: what was copied: 0 the left view's, 1 the right view's (full stereo), 2 a picture of its own (mono). `frustum`: the
    // tangents the picture was drawn with (left, right, up, down). `same`: the picture copied (in its state); `other`: the other eye's
    // picture of the frame (full stereo; null resource: none). `images`: how many images the eye's swapchain has (each may have a list
    // in flight: the views' ring must outlast them). Also makes the pipeline the first time (the image's format). False: nothing drawn.
    bool draw(ID3D12GraphicsCommandList* list, ID3D12Resource* target, uint32_t eye, const float frustum[4], uint32_t frame, int picture,
        const Source& same, const Source& other, uint32_t images);

    std::string status() const;

private:
    ScopeSight() = default;

    struct Entry {
        uint32_t frame{0};
        bool scope{false};   // the right view's picture is the scope's
        Eyepiece scope_eyepiece{};
        float scope_m{1.0f};
        bool crop{false};    // an eye's image gets the crop
        int crop_eye{-1};
        bool crop_other{false};
        Eyepiece crop_eyepiece{};
        float crop_source_point[2]{};
        float crop_m{1.0f};
    };
    Entry& entry_for(uint32_t frame); // (under m_mtx) this frame's, made afresh if the slot held another frame's
    bool setup(DXGI_FORMAT target_format);
    void note_crop(bool drawn); // (the present thread) a crop's draw, for crop_failing
    void refuse_scope(const char* why); // (the present thread) no scoped eye for the session: a scoped picture could not get its eyepiece

    mutable std::mutex m_mtx{};
    std::array<Entry, 32> m_entries{};
    std::atomic<bool> m_enabled{false};
    std::atomic<bool> m_ready{false};
    std::atomic<bool> m_last_crop_failed{false};
    std::atomic<uint32_t> m_crop_ok{0}, m_crop_failed{0};    // (this window's)
    std::atomic<uint32_t> m_last_ok{0}, m_last_failed{0};    // (the last whole window's)
    std::atomic<int64_t> m_crop_window_ms{0};
    bool m_failed{false};
    DXGI_FORMAT m_format{DXGI_FORMAT_UNKNOWN};
    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_root{};
    Microsoft::WRL::ComPtr<ID3D12PipelineState> m_pso{};
    std::unique_ptr<DirectX::DescriptorHeap> m_views{};   // (a ring: a fresh view each draw, never one the GPU may still read)
    std::unique_ptr<DirectX::DescriptorHeap> m_targets{};
    uint32_t m_next{0};
    // For the log.
    uint32_t m_stat_scope{0}, m_stat_crop{0}, m_stat_no_source{0};
    int m_logs{0};
    std::chrono::steady_clock::time_point m_stats_at{};
    std::string m_status{"not used yet"};
};
} // namespace vrmod
