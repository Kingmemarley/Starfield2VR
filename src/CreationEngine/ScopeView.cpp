#include "ScopeView.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <format>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>

#include <glm/glm.hpp>
#include <spdlog/spdlog.h>

#include <ModSettings.h>
#include <RE/M/Main.h>
#include <RE/N/NiAVObject.h>
#include <RE/N/NiCamera.h>
#include <RE/P/PlayerCamera.h>
#include <mods/VR.hpp>
#include <mods/vr/ScopeSight.hpp>

#include "CreationEngineCameraManager.h"
#include "CreationEngineConstants.h"
#include "CreationEngineSettings.h"
#include "CreationEngineSingletonManager.h"
#include "HandGrab.h"
#include "MuzzleFire.h"
#include "body/BodyIK.h"
#include "body/SceneGraph.h"
#include "models/GameFlow.h"
#include "models/ModSettingsStore.h"
#include "vr/TrackingSpace.h"

namespace ScopeView
{
    namespace
    {
        constexpr float kRelief        = 0.45f; // the eye up to this far behind your hand along the sight line (m)
        constexpr float kAhead         = 0.05f; // ...and not past it by more
        // (fix217) A steadier eye box (the test's eye went in and out within 30 ms, 1.4 -> 4.4 -> 2.9 cm off the line): at least 5 cm
        // across whatever the setting, an eye behind the scope stays until 1.6 times that, and the eye counts as in only after 100 ms
        // inside, as out only after 250 ms outside.
        constexpr float   kStay        = 1.6f;
        constexpr float   kMinBox      = 0.05f;
        constexpr int64_t kEnterMs     = 100;
        constexpr int64_t kLeaveMs     = 250;
        // Your head turned at most about 45 degrees from the gun's line (the review: the scope's camera is turned toward the shots' point,
        // so its lens stays centred; a turn further than this would still leave it far off its middle).
        constexpr float kFacing        = 0.7f;
        constexpr float kMinScopeZoom  = 1.7f;  // the game's zoom counted as a scope's (iron sights and dots zoom about 1.1-1.5x)
        constexpr float kMinM          = 1.5f;
        constexpr float kMaxM          = 12.0f;
        // (fix217) The scope's camera on the shots' own line (the barrel's, from the muzzle, as MuzzleFire fires them), this far in front of
        // the muzzle: clear of the gun. Whatever lies on the shots' line is then at the middle of its view at every distance, under the
        // crosshair (fix213's camera, on the sight line 10 cm above it, put the crosshair that much above where the shots land: 0.6 degrees
        // at 10 m). (The review: only 8 cm, not 20: with the muzzle against a wall a camera further out could be behind it, and nothing
        // safe sees that near: the laser's depth leaves out the nearest 0.3 m and is not read with the gun sight off; the mod has no ray of
        // its own to test with. A muzzle flash may show in the scope as you fire.)
        constexpr float kCameraAhead   = 0.08f;
        constexpr float kMaxFront      = 0.15f; // the scope's part counted as reaching at most this far past the muzzle (m)
        constexpr float kWallMargin    = 0.25f; // something drawn nearer than the camera and this: the camera is not moved there (m)
        constexpr float kNearestPoint  = 1.0f;  // a laser point nearer than this (m) is not looked at (the line's way instead)
        constexpr int   kLogCap        = 20;    // (each kind of line)

        // Under g_mtx: the planned scoped eye by frame, the log's counts (StereoView's NotePlaced may come on another thread).
        std::mutex                g_mtx{};
        std::array<ScopedEye, 8>  g_scoped{};

        int64_t NowMs()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        bool Finite(const glm::vec3& v)
        {
            return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
        }

        // For the log: what the scope did since the last line (under g_mtx).
        struct Stats
        {
            int64_t  at{ 0 };
            uint32_t scoped{ 0 }, crop{ 0 }, out_of_box{ 0 }, placed{ 0 }, not_placed{ 0 }, near_wall{ 0 };
            float    worst_perp{ 0.0f };
        };
        Stats                 g_stats{};
        bool                  g_placed_was{ false };
        int                   g_place_logs{ 0 };
        // (The game's thread only.)
        bool                  g_up_was{ false };
        int                   g_where_was{ -1 }; // (the reason it is not used, or 100 while used)
        int                   g_where_logs{ 0 };
        int                   g_mode_was{ -1 };  // (0 none, 1 the scoped eye, 2 the crop)
        int                   g_mode_logs{ 0 };
        bool                  g_in_box_was{ false };
        int64_t               g_box_since_ms{ 0 }; // (fix217)
        int64_t               g_box_tested_ms{ 0 }; // (fix217, the review: the eye box last tested; a gap restarts its timing)
        std::string           g_zoom_part{};        // (fix217) the scope part's name last found on the gun (the settled zoom's key)
        int                   g_box_logs{ 0 };
        int                   g_line_logs{ 0 };
        float                 g_last_m{ 1.0f };
        const char*           g_last_m_source{ "" };
        const char*           g_last_line{ "" };
        bool                  g_aer_told{ false };
        bool                  g_hud_told{ false };
        std::atomic<uint32_t> g_overlay_hidden{ 0 };
        std::atomic<int64_t>  g_eyepiece_ms{ 0 }; // (the eyepiece last planned: the gun sight's dot hidden meanwhile)

        // ---- The game's fade to black as a scope is raised and lowered ----
        // Its settings made nearly instant with scopes on (in full stereo or mono with the controllers), as the overlay it hides the change
        // to is not drawn; put back otherwise. (Never 0: a fade's length may be divided by.) The values are read again each time a scope
        // comes up and every few seconds while shortened: one the game (or a mod) set meanwhile is taken as the new original. Put back
        // only where the value is still the one written.
        struct Fade
        {
            const char* name;
            bool        have{ false };
            float       original{ 0.0f };
            bool        written{ false };
            float       written_value{ 0.0f };
        };
        std::array<Fade, 4> g_fades{ Fade{ "fScopeEnteringFadeOutSec" }, Fade{ "fScopeEnteringFadeInSec" }, Fade{ "fScopeExitingFadeOutSec" },
            Fade{ "fScopeExitingFadeInSec" } };
        int                 g_fade_state{ -1 }; // (-1 not settled yet, 0 the game's, 1 shortened: all four found)
        int                 g_fade_tried{ -1 }; // (what the last look tried for)
        int64_t             g_fade_checked_ms{ 0 };
        int                 g_fade_logs{ 0 };
        constexpr float     kShortFade = 0.01f;

        void ApplyFade(bool shorten, bool recheck)
        {
            const int     wanted = shorten ? 1 : 0;
            const int64_t now    = NowMs();
            if (wanted == g_fade_state && !(shorten && (recheck || now - g_fade_checked_ms >= 5000))) {
                return;
            }
            const bool any_written = std::any_of(g_fades.begin(), g_fades.end(), [](const Fade& f) { return f.written; });
            if (!shorten && !any_written) {
                g_fade_state = 0; // (nothing of ours to put back)
                return;
            }
            // (Tried for this and not settled (a setting not found): looked at again every 5 s at most, not every frame.)
            if (g_fade_state != wanted && g_fade_tried == wanted && now - g_fade_checked_ms < 5000 && !recheck) {
                return;
            }
            g_fade_checked_ms = now;
            g_fade_tried      = wanted;
            std::string text{};
            int         found = 0;
            for (auto& f : g_fades) {
                RE::Setting* setting = CreationEngineSettings::get_setting(f.name, CreationEngineSettings::SettingType::kGameSetting);
                if (setting == nullptr) {
                    continue;
                }
                ++found;
                const float current = setting->GetValue<float>(-1.0f);
                if (!std::isfinite(current) || current < 0.0f) {
                    continue;
                }
                if (shorten) {
                    // (Not the value written: the game's own now, its original.)
                    if (!f.written || std::abs(current - f.written_value) > 1e-6f) {
                        if (!f.have || std::abs(current - f.original) > 1e-6f) {
                            text += std::format("{}{} {:.3f} (the game's)", text.empty() ? "" : ", ", f.name, current);
                        }
                        f.original = current;
                        f.have     = true;
                        f.written  = false;
                    }
                    if (f.original > kShortFade && !f.written) {
                        const bool ok   = setting->SetValue<float>(kShortFade);
                        f.written       = ok;
                        f.written_value = kShortFade;
                        text += std::format("{}{} -> {:.3f}{}", text.empty() ? "" : ", ", f.name, kShortFade, ok ? "" : " (not set)");
                    }
                } else if (f.written) {
                    if (std::abs(current - f.written_value) <= 1e-6f) {
                        const bool ok = setting->SetValue<float>(f.original);
                        text += std::format("{}{} -> {:.3f} (put back){}", text.empty() ? "" : ", ", f.name, f.original, ok ? "" : " (not set)");
                    } else {
                        text += std::format("{}{} left at {:.3f} (changed since)", text.empty() ? "" : ", ", f.name, current);
                    }
                    f.written = false;
                }
            }
            // (Settled only with all four found; else looked at again in a few seconds.)
            if (found == (int)g_fades.size() || !shorten) {
                g_fade_state = wanted;
            }
            if (!text.empty() && g_fade_logs < kLogCap) {
                ++g_fade_logs;
                spdlog::info("[Scope] (fix213) the game's fade to black as a scope is raised and lowered: {} ({}; {} of {} settings found)",
                    shorten ? "made nearly instant (its overlay is not drawn in the headset)" : "the game's own again", text, found, g_fades.size());
            }
        }

        // Why the scope is not used now (the log, when it changes; capped).
        void TellWhere(int where, const char* text)
        {
            if (where == g_where_was) {
                return;
            }
            g_where_was = where;
            if (g_where_logs < 40) {
                ++g_where_logs;
                spdlog::info("[Scope] (fix213) {}", text);
            }
        }

        // ---- The gun's scope part ----
        // A node with "scope" in its name below the gun's model (found from its muzzle; the game's own nodes, searched again each frame
        // the scope is up: never kept but to put a hidden one back, below). Its middle against the muzzle (both as last drawn): how high
        // the sight line is above the barrel, and how far in front of the muzzle the scope reaches (room metres).
        struct ScopePart
        {
            bool            found{ false };
            float           height{ 0.0f };
            float           front{ 0.0f };
            std::string     name{};
            RE::NiAVObject* node{ nullptr };
        };

        // A node's name copied (at most 127 characters; empty when it cannot be read). Guarded: no objects to unwind here.
        bool CopyName(const RE::NiAVObject* node, char* out, size_t capacity)
        {
            out[0] = '\0';
            __try {
                const char* name = node->name.c_str();
                if (name == nullptr) {
                    return false;
                }
                size_t i = 0;
                for (; i + 1 < capacity && name[i] != '\0'; ++i) {
                    out[i] = name[i];
                }
                out[i] = '\0';
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                out[0] = '\0';
                return false;
            }
        }

        // A node's world bound (centre, radius), guarded.
        bool ReadBound(const RE::NiAVObject* node, float out[4])
        {
            __try {
                out[0] = node->worldBound.center.x;
                out[1] = node->worldBound.center.y;
                out[2] = node->worldBound.center.z;
                out[3] = node->worldBound.radius;
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
        }

        // A float of the game's, guarded (-1 when it cannot be read).
        float ReadFloat(uintptr_t at)
        {
            __try {
                return *reinterpret_cast<const float*>(at);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return -1.0f;
            }
        }

        // What a scope part is measured against: the muzzle and the barrel's way as last drawn (game world), the game's units a metre.
        struct GunFrame
        {
            glm::vec3 muzzle{ 0.0f };
            glm::vec3 way{ 0.0f, 1.0f, 0.0f };
            float     scale{ 0.0f };
        };

        // A node's part as a scope's: false when it is not a sensible one (a few centimetres above the barrel, not longer than a rifle).
        bool MeasurePart(RE::NiAVObject* node, const GunFrame& gun, ScopePart& out)
        {
            float bound[4]{};
            char  name[128];
            if (!ReadBound(node, bound) || !CopyName(node, name, sizeof(name))) {
                return false;
            }
            const glm::vec3 centre{ bound[0], bound[1], bound[2] };
            if (!Finite(centre) || !std::isfinite(bound[3])) {
                return false;
            }
            const glm::vec3 rel   = (centre - gun.muzzle) / gun.scale;
            const float     along = glm::dot(rel, gun.way);
            const float     up    = glm::length(rel - gun.way * along);
            const float     r     = bound[3] / gun.scale;
            if (!(up > 0.01f && up < 0.2f && r > 0.01f && r < 0.6f && along > -1.5f && along < 0.6f)) {
                return false;
            }
            out.found  = true;
            out.height = up;
            out.front  = along + r;
            out.name   = name;
            out.node   = node;
            return true;
        }

        // The first node with "scope" in its name (not a "P-" placement node) that measures as a scope; past one that does not (the review).
        bool FindScopeNode(RE::NiAVObject* node, int depth, int& visited, const GunFrame& gun, ScopePart& out)
        {
            if (node == nullptr || depth > 12 || visited > 600) {
                return false;
            }
            ++visited;
            RE::NiAVObject* children[64]{};
            const auto      count = body::ReadChildren(node, children, 64);
            for (uint16_t i = 0; i < count; ++i) {
                char name[128];
                if (!CopyName(children[i], name, sizeof(name))) {
                    continue;
                }
                const std::string_view n{ name };
                if (body::Contains(n, "scope") && !n.starts_with("P-") && MeasurePart(children[i], gun, out)) {
                    return true;
                }
            }
            for (uint16_t i = 0; i < count; ++i) {
                if (FindScopeNode(children[i], depth + 1, visited, gun, out)) {
                    return true;
                }
            }
            return false;
        }

        // The gun's model in your hand: up from its muzzle to just below the skeleton's weapon bone (null: no gun placed lately).
        RE::NiAVObject* GunModel()
        {
            RE::NiAVObject* top = body::GetBodyMuzzle();
            if (top == nullptr) {
                return nullptr;
            }
            for (int i = 0; i < 8; ++i) {
                RE::NiAVObject* parent = body::ParentOf(top);
                if (parent == nullptr) {
                    break;
                }
                char name[128];
                if (CopyName(parent, name, sizeof(name)) && std::string_view{ name } == "Weapon") {
                    break;
                }
                top = parent;
            }
            return top;
        }

        ScopePart FindScopePart(float world_scale)
        {
            ScopePart       part{};
            RE::NiAVObject* top = GunModel();
            float           muzzle_world[3]{}, aim_world[3]{};
            if (top == nullptr || !body::GetBodyMuzzleWorld(muzzle_world) || !body::GetBodyAimForward(aim_world) || !(world_scale > 1e-4f)) {
                return part;
            }
            GunFrame gun{};
            gun.muzzle = glm::vec3{ muzzle_world[0], muzzle_world[1], muzzle_world[2] };
            gun.way    = glm::vec3{ aim_world[0], aim_world[1], aim_world[2] };
            gun.scale  = world_scale;
            if (glm::length(gun.way) < 0.5f) {
                return part;
            }
            gun.way     = glm::normalize(gun.way);
            int visited = 0;
            if (!FindScopeNode(top, 0, visited, gun, part)) {
                part = ScopePart{};
            }
            return part;
        }

        // ---- The scope part hidden while a crop is taken from a picture that would show its back (mono, or the right eye's own) ----
        // As the mod hides the first-person body: the node's own SetAppCulled (its type table's slot 61, which walks its subtree), guarded.
        // A reference held on it meanwhile (as StereoView holds its camera: its count at +8), so the node is never freed under us: shown again
        // directly as the crop ends, when no scope is up, the body is not shown (third person, a seat, the photo view) or scopes are turned
        // off; then the reference let go (only while others hold it too: were ours the last, the game has let go of the node, and it is left,
        // a rare small leak, rather than deleted by us). A loading screen lets it go the same way without showing it (its model made anew).
        constexpr int           kSetAppCulledSlot = 61;
        RE::NiAVObject*         g_hidden{ nullptr };
        uint32_t                g_hidden_weapon{ 0 };
        std::string             g_hidden_name{};
        float                   g_hidden_height{ 0.0f }; // (as measured when it was hidden: a hidden node's bound may no longer be kept up)
        float                   g_hidden_front{ 0.0f };
        int                     g_hide_logs{ 0 };

        // Its culled bit (flags bit 0, +0x118), guarded: -1 when it cannot be read.
        int CulledGuarded(const RE::NiAVObject* node)
        {
            __try {
                return (node->flags & 1u) != 0 ? 1 : 0;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return -1;
            }
        }

        bool SetCulledGuarded(RE::NiAVObject* node, bool culled)
        {
            using fn_t = void (*)(RE::NiAVObject*, bool);
            __try {
                (*reinterpret_cast<fn_t**>(node))[kSetAppCulledSlot](node, culled);
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
        }

        // Its reference count (+8): one more, guarded.
        bool HoldGuarded(RE::NiAVObject* node)
        {
            __try {
                InterlockedIncrement(reinterpret_cast<volatile LONG*>(reinterpret_cast<uintptr_t>(node) + 8));
                return true;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return false;
            }
        }

        // Ours let go, only while others hold it too (never the last: the game's delete is not ours to call). 1: let go, 0: left (ours
        // was the last), -1: not readable.
        int ReleaseGuarded(RE::NiAVObject* node)
        {
            __try {
                volatile LONG* count = reinterpret_cast<volatile LONG*>(reinterpret_cast<uintptr_t>(node) + 8);
                for (;;) {
                    const LONG now = *count;
                    if (now <= 1) {
                        return 0;
                    }
                    if (InterlockedCompareExchange(count, now - 1, now) == now) {
                        return 1;
                    }
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                return -1;
            }
        }

        void HidePart(const ScopePart& part)
        {
            if (part.node == nullptr || g_hidden != nullptr) {
                return;
            }
            if (CulledGuarded(part.node) != 0) {
                return; // (already hidden by the game: left to it)
            }
            if (!HoldGuarded(part.node)) {
                return;
            }
            if (!SetCulledGuarded(part.node, true)) {
                ReleaseGuarded(part.node);
                return;
            }
            g_hidden        = part.node;
            g_hidden_weapon = HandGrab::WeaponInHandsId();
            g_hidden_name   = part.name;
            g_hidden_height = part.height;
            g_hidden_front  = part.front;
            if (g_hide_logs < kLogCap) {
                ++g_hide_logs;
                spdlog::info("[Scope] (fix213) the gun's scope part '{}' hidden while the magnified crop is shown (its picture would show the scope's "
                             "back; a reference held on it meanwhile)",
                    part.name);
            }
        }

        // `loading`: let go without showing it (a place loading: the gun's model is made anew).
        void RestorePart(bool loading)
        {
            if (g_hidden == nullptr) {
                return;
            }
            const char* shown = "left as it was (a place loading)";
            if (!loading) {
                shown = CulledGuarded(g_hidden) == 1 ? (SetCulledGuarded(g_hidden, false) ? "shown again" : "could not be shown again")
                                                     : "shown already";
            }
            const int   released = ReleaseGuarded(g_hidden);
            const char* ref      = released == 1 ? "our reference let go" : (released == 0 ? "ours the last reference: left" : "its count not readable");
            if (g_hide_logs < kLogCap) {
                ++g_hide_logs;
                spdlog::info("[Scope] (fix213) the gun's scope part '{}' {} ({})", g_hidden_name, shown, ref);
            }
            g_hidden = nullptr;
            g_hidden_name.clear();
        }

        // A point's (or a way's) tangents in a view from `eye` with the head's axes (x right, y up; per unit ahead).
        bool Tangents(const glm::vec3& eye, const glm::vec3& right, const glm::vec3& up, const glm::vec3& ahead, const glm::vec3& point, float out[2])
        {
            const glm::vec3 v = point - eye;
            const float     z = glm::dot(v, ahead);
            if (!(z > 0.05f)) {
                return false;
            }
            out[0] = glm::dot(v, right) / z;
            out[1] = glm::dot(v, up) / z;
            return std::isfinite(out[0]) && std::isfinite(out[1]);
        }

        bool WayTangents(const glm::vec3& right, const glm::vec3& up, const glm::vec3& ahead, const glm::vec3& way, float out[2])
        {
            const float z = glm::dot(way, ahead);
            if (!(z > 0.2f)) {
                return false;
            }
            out[0] = glm::dot(way, right) / z;
            out[1] = glm::dot(way, up) / z;
            return std::isfinite(out[0]) && std::isfinite(out[1]);
        }

        void Summary(const char* mode)
        {
            const int64_t now = NowMs();
            Stats         s{};
            {
                std::scoped_lock _{ g_mtx };
                if (g_stats.at == 0) {
                    g_stats.at = now;
                    return;
                }
                if (now - g_stats.at < 10000) {
                    return;
                }
                s          = g_stats;
                g_stats    = Stats{};
                g_stats.at = now;
            }
            spdlog::info("[Scope] (fix213) the last 10 s while a scope was up: {} frames through the scope ({}: {:.1f}x, {}), placed as the right "
                         "eye's view {} times (not {}), magnified crops {}, something nearer than the scope's camera {} frames, the eye out of the box {} "
                         "frames (at most {:.1f} cm off the line); the sight line {}; the game's overlay put out of view {} times",
                s.scoped + s.crop, mode, g_last_m, g_last_m_source, s.placed, s.not_placed, s.crop, s.near_wall, s.out_of_box, s.worst_perp * 100.0f,
                g_last_line, g_overlay_hidden.exchange(0));
        }

        // Scopes can be used in this eye mode (full stereo or mono, with the controllers): the overlay and the fade are changed only then.
        bool ModeUsable()
        {
            static auto vr = VR::get();
            return vr->is_hmd_active() && vr->is_using_controllers() && (vr->is_native() || vr->is_mono());
        }
    }

    bool HidesGameOverlay()
    {
        return GameFlow::gStore.internalSettings.scopes && ModeUsable() && !ModSettings::showFlatScreenDisplay();
    }

    bool EyepieceShown()
    {
        const int64_t at = g_eyepiece_ms.load(std::memory_order_relaxed);
        return at != 0 && NowMs() - at < 150;
    }

    void NoteOverlayHidden()
    {
        if (g_overlay_hidden.fetch_add(1) == 0) {
            static std::atomic<int> told{ 0 };
            if (told.fetch_add(1) < 5) {
                spdlog::info("[Scope] (fix213) the game's scope overlay (ScopeMenu) is drawn nowhere in the headset (put off the interface layer)");
            }
        }
    }

    void NotePlaced(uint32_t frame, bool placed, const char* why_not)
    {
        (void)frame;
        bool tell = false;
        {
            std::scoped_lock _{ g_mtx };
            if (placed) {
                ++g_stats.placed;
            } else {
                ++g_stats.not_placed;
            }
            if (placed != g_placed_was && g_place_logs < 30) {
                ++g_place_logs;
                tell = true;
            }
            g_placed_was = placed;
        }
        if (placed) {
            g_eyepiece_ms.store(NowMs(), std::memory_order_relaxed);
        }
        if (tell) {
            spdlog::info("[Scope] (fix213) the right eye's view {}", placed ? "is drawn from the scope (the scoped eye)" : std::format("is not drawn from the scope: {}", why_not ? why_not : "?"));
        }
    }

    bool ScopedEyeFor(uint32_t frame, ScopedEye& out)
    {
        std::scoped_lock _{ g_mtx };
        const auto& s = g_scoped[frame % g_scoped.size()];
        if (!s.valid || s.frame != frame || !(s.magnification >= 1.0f)) {
            return false;
        }
        out = s;
        return true;
    }

    void Update()
    {
        static auto vr       = VR::get();
        const auto& settings = GameFlow::gStore.internalSettings;
        const bool  on       = settings.scopes && vr->is_hmd_active();
        auto&       sight    = vrmod::ScopeSight::get();
        sight.set_enabled(on);
        const uint32_t frame = vr->m_engine_frame_count.load();
        {
            std::scoped_lock _{ g_mtx };
            g_scoped[frame % g_scoped.size()] = ScopedEye{};
        }
        // (A place loading: a scope part hidden let go without showing it, the gun's model made anew. The body not shown (third person, a
        // seat, the photo view) or another gun in your hand: shown again at once.)
        if (GameFlow::isLoadingScreenShown()) {
            RestorePart(true);
        } else if (g_hidden != nullptr && (!body::IsActive() || HandGrab::WeaponInHandsId() != g_hidden_weapon)) {
            RestorePart(false);
        }
        if (!on) {
            ApplyFade(false, false);
            RestorePart(false);
            g_up_was       = false;
            g_mode_was     = -1;
            g_in_box_was   = false;
            g_box_since_ms = 0;
            return;
        }

        // The game aiming down a scope: its overlay up, or its zoom asked for while aiming (a scope's: more than iron sights zoom).
        const bool overlay = GameFlow::isScopeMenuShown(300);
        const bool ads     = GameFlow::isAimingDownSights();
        float      zoom_m  = 1.0f;
        {
            auto*       camera = CreationEngineSingletonManager::GetPlayerCameraSingleton();
            const float base   = camera != nullptr ? camera->fov : 0.0f;
            const float adjust = CreationEngineCameraManager::Get()->game_zoom_degrees();
            const float asked  = base + adjust;
            if (std::isfinite(base) && std::isfinite(adjust) && base > 10.0f && base < 170.0f && adjust < -0.5f && asked > 0.5f) {
                const float m = std::tan(glm::radians(base) * 0.5f) / std::tan(glm::radians(asked) * 0.5f);
                if (std::isfinite(m) && m > 1.0f) {
                    zoom_m = m;
                }
            }
        }
        const bool up = overlay || (ads && zoom_m >= kMinScopeZoom);
        // The fade: only where scopes can be used (full stereo or mono with the controllers), its values looked at again as a scope comes up.
        ApplyFade(ModeUsable(), up && !g_up_was);
        // (fix217) The magnification: the game's zoom once it has settled (it eases in over a fraction of a second after the scope comes up,
        // so fix213 used the fallback for its first frames), the whole aim long; from the start of an aim the zoom this gun with this scope
        // settled at last time (kept for each gun and scope part: a scope changed at a workbench is learned anew). Before that, the game's
        // zoom as it is (once it is a scope's), else the fallback setting.
        float       m        = 0.0f;
        const char* m_source = "";
        {
            static std::unordered_map<std::string, float> zoom_known{}; // (gun's form | scope part's name -> its settled zoom)
            static float                                  zoom_last     = 0.0f;
            static int64_t                                zoom_still_ms = 0; // (since when the game's zoom has stayed put this aim)
            static int                                    zoom_logs     = 0;
            const std::string key = std::format("{:08X}|{}", HandGrab::WeaponInHandsId(), g_zoom_part);
            const int64_t     now = NowMs();
            const bool        zoom_ok = up && zoom_m >= 1.2f;
            if (!zoom_ok) {
                zoom_still_ms = 0;
            } else if (zoom_still_ms == 0 || std::abs(zoom_m - zoom_last) > 0.01f * std::max(zoom_last, 1.0f)) {
                zoom_still_ms = now;
            }
            zoom_last = zoom_m;
            const auto found = zoom_known.find(key);
            float      known = found != zoom_known.end() ? found->second : 0.0f;
            // (Settled: the same for 150 ms while aiming down a scope. Learned only then, never from iron sights' smaller zoom.)
            if (ads && zoom_m >= kMinScopeZoom && zoom_still_ms != 0 && now - zoom_still_ms >= 150 && std::abs(zoom_m - known) > 0.02f * std::max(known, 1.0f) &&
                zoom_known.size() < 256) {
                zoom_known[key] = zoom_m;
                known           = zoom_m;
                if (zoom_logs++ < kLogCap) {
                    spdlog::info("[Scope] (fix217) the game's zoom for this gun and scope ({}) settled at {:.2f}x (used for its aims from now on)", key, zoom_m);
                }
            }
            if (known >= 1.2f) {
                m        = std::clamp(known, kMinM, kMaxM);
                m_source = "the game's settled zoom";
            } else if (zoom_m >= kMinScopeZoom) {
                m        = std::clamp(zoom_m, kMinM, kMaxM);
                m_source = "the game's zoom (not settled yet)";
            } else {
                m        = std::clamp(settings.scopeMagnification, kMinM, kMaxM);
                m_source = "the fallback setting (the game's zoom not known yet)";
            }
        }
        if (up != g_up_was) {
            g_up_was = up;
            static int up_logs = 0;
            if (up_logs++ < 60) {
                // (The world camera's level-of-detail value (NiCamera +0x204, in the lens block StereoView copies to the right eye's camera):
                // whether the game changes it as it zooms.)
                auto*       root         = CreationEngineSingletonManager::GetSceneGraphRoot();
                auto*       world_camera = root != nullptr ? root->worldCamera : nullptr;
                const float lod          = world_camera != nullptr ? ReadFloat(reinterpret_cast<uintptr_t>(world_camera) + 0x204) : -1.0f;
                if (up) {
                    spdlog::info("[Scope] (fix213) a scope is up: the game's overlay {}, aiming down sights {}, its zoom {:.2f}x; {:.1f}x from {}; the world "
                                 "camera's detail value {:.3f}; the movies this second: {}",
                        overlay ? "shown" : "not shown", ads, zoom_m, m, m_source, lod, GameFlow::moviesDrawnNow());
                } else {
                    spdlog::info("[Scope] (fix213) the scope is down (the game's overlay {}, aiming down sights {}, its zoom {:.2f}x); the movies this "
                                 "second: {}",
                        overlay ? "shown" : "not shown", ads, zoom_m, GameFlow::moviesDrawnNow());
                }
            }
            if (!up) {
                std::scoped_lock _{ g_mtx };
                g_stats = Stats{};
            }
            if (!up) {
                g_mode_was     = -1;
                g_in_box_was   = false; // (fix217: each aim starts outside, timed afresh)
                g_box_since_ms = 0;
            }
        }
        // (A crop that hid the scope part not taken this frame: the part shown again; set again below when it is.)
        bool crop_hides = false;
        const auto finish = [&]() {
            if (!crop_hides) {
                RestorePart(false);
            }
        };
        if (!up) {
            TellWhere(0, "no scope up");
            finish();
            return;
        }
        g_last_m        = m;
        g_last_m_source = m_source;

        // Where it can be used: in play in first person, the gun in your hand (the body shown, aiming with the hand).
        if (!vr->is_using_controllers() || !GameFlow::isInFirstPerson() || GameFlow::isShowingMenu() || GameFlow::isWorkshopShown() ||
            GameFlow::isInDialogue() || GameFlow::isPilotingShip() || ModSettings::showFlatScreenDisplay()) {
            TellWhere(1, "a scope is up, not used here (not in play in first person with the controllers: a menu, a conversation, the pilot's "
                         "seat, build mode or the flat screen)");
            finish();
            return;
        }
        if (!body::IsActive() || !GameFlow::isWeaponDrawn() || !HandGrab::GunOut() || !tracking::AimingWithHand()) {
            TellWhere(2, "a scope is up, not used: no gun in your hand (the body not shown, the weapon put away, or not aiming with your hand)");
            finish();
            return;
        }
        const bool native = vr->is_native();
        const bool mono   = vr->is_mono();
        if (!native && !mono) {
            if (!g_aer_told) {
                g_aer_told = true;
                spdlog::info("[Scope] (fix213) a scope is up with the eyes taking turns (or plain stereo): not in this build (full stereo or mono); the "
                             "game's own overlay then");
            }
            TellWhere(3, "a scope is up, not used: the eyes take turns (full stereo or mono only, in this build)");
            finish();
            return;
        }

        // The shots' line: the gun's muzzle as drawn in your hand this frame, along its barrel (as the gun sight's), in the room.
        float in_aim[3]{}, way_in_aim[3]{};
        if (!body::GetMuzzleInAim(in_aim, way_in_aim)) {
            TellWhere(4, "a scope is up, not used: the gun's muzzle not known yet");
            finish();
            return;
        }
        const glm::mat4 aim   = tracking::AimPose(false);
        const glm::vec3 fwd   = -glm::normalize(glm::vec3{ aim[2] });
        const glm::vec3 aimup = glm::normalize(glm::vec3{ aim[1] });
        glm::vec3       side  = glm::cross(fwd, aimup);
        if (glm::length(side) < 1e-4f) {
            TellWhere(5, "a scope is up, not used: the hand's axes not known");
            finish();
            return;
        }
        side                   = glm::normalize(side);
        const glm::vec3 top    = glm::cross(side, fwd);
        const glm::vec3 muzzle = glm::vec3{ aim[3] } + side * in_aim[0] + fwd * in_aim[1] + top * in_aim[2];
        glm::vec3       barrel = side * way_in_aim[0] + fwd * way_in_aim[1] + top * way_in_aim[2];
        if (glm::length(barrel) < 0.5f || !Finite(muzzle) || !Finite(barrel)) {
            TellWhere(5, "a scope is up, not used: the gun's barrel not known");
            finish();
            return;
        }
        barrel = glm::normalize(barrel);
        // The gun's up, square to its barrel.
        glm::vec3 gun_up = top - barrel * glm::dot(top, barrel);
        if (glm::length(gun_up) < 1e-3f) {
            TellWhere(5, "a scope is up, not used: the gun's up not known");
            finish();
            return;
        }
        gun_up = glm::normalize(gun_up);
        // The game's units for a metre of the room (for the scope's part and the laser's distance).
        glm::vec3 world_point{}, world_way{};
        float     world_scale = 0.0f;
        if (!tracking::StageToWorld(muzzle, barrel, world_point, world_way, &world_scale) || !std::isfinite(world_scale) || world_scale < 0.1f ||
            world_scale > 10.0f) {
            world_scale = 0.0f;
        }
        // The sight line: above the barrel by the scope's height (its part on the gun, or the setting). (The review: the part counted as
        // reaching at most 15 cm past the muzzle.) While its part is hidden (the crop) it is not searched for: a hidden node's bound may
        // no longer be kept up; its numbers as measured when it was hidden.
        const bool      held   = g_hidden != nullptr && HandGrab::WeaponInHandsId() == g_hidden_weapon;
        const ScopePart part   = held ? ScopePart{} : FindScopePart(world_scale);
        const bool      known  = part.found || held;
        const float     height = part.found ? part.height : (held ? g_hidden_height : std::clamp(settings.scopeHeightCm, 2.0f, 12.0f) / 100.0f);
        const float     front  = part.found ? std::clamp(part.front, 0.0f, kMaxFront) : (held ? std::clamp(g_hidden_front, 0.0f, kMaxFront) : 0.0f);
        if (!held) {
            static std::string last_part{};
            static bool        told_none = false;
            if (part.found && part.name != last_part) {
                last_part = part.name;
                told_none = false;
                if (g_line_logs < kLogCap) {
                    ++g_line_logs;
                    spdlog::info("[Scope] (fix213) the sight line from the gun's scope part '{}': {:.1f} cm above the barrel, reaching {:.1f} cm past "
                                 "the muzzle",
                        part.name, part.height * 100.0f, part.front * 100.0f);
                }
            } else if (!part.found && !told_none) {
                told_none = true;
                last_part.clear();
                if (g_line_logs < kLogCap) {
                    ++g_line_logs;
                    spdlog::info("[Scope] (fix213) no scope part found on the gun (no node with \"scope\" in its name that measures as one): the sight "
                                 "line {:.1f} cm above the barrel (setting)",
                        height * 100.0f);
                }
            }
        }
        g_last_line                = known ? "from the gun's scope part" : "the barrel's raised by the setting";
        g_zoom_part                = part.found ? part.name : (held ? g_hidden_name : std::string{});
        const glm::vec3 line_point = muzzle + gun_up * height;

        // The dominant eye behind it: within the eye box of the line, up to 45 cm behind your hand, your head turned along it.
        const glm::mat4 head   = tracking::HeadPose();
        const glm::vec3 right  = glm::normalize(glm::vec3{ head[0] });
        const glm::vec3 upv    = glm::normalize(glm::vec3{ head[1] });
        const glm::vec3 ahead  = -glm::normalize(glm::vec3{ head[2] });
        const auto      eye_at = [&](VRRuntime::Eye e) {
            const auto t = vr->get_eye_transform(e);
            return glm::vec3{ head * glm::vec4{ glm::vec3{ t[3] }, 1.0f } };
        };
        const glm::vec3 left_eye  = eye_at(VRRuntime::Eye::LEFT);
        const glm::vec3 right_eye = eye_at(VRRuntime::Eye::RIGHT);
        const glm::vec3 middle    = glm::vec3{ head[3] };
        const bool      left_dom  = ModConstants::dominantEye == 1;
        const glm::vec3 eye       = left_dom ? left_eye : right_eye;
        const glm::vec3 hand      = glm::vec3{ aim[3] };
        const float     box       = std::max(std::clamp(settings.scopeEyeBoxCm, 1.5f, 10.0f) / 100.0f, kMinBox);
        const glm::vec3 v         = eye - line_point;
        const float     along     = glm::dot(v, barrel);
        const float     perp      = glm::length(v - barrel * along);
        const float     behind    = glm::dot(eye - hand, barrel);
        const float     facing    = glm::dot(ahead, barrel);
        const float     stay      = g_in_box_was ? kStay : 1.0f;
        const bool      inside    = Finite(eye) && perp <= box * stay && behind <= kAhead * stay && behind >= -kRelief * stay && facing >= kFacing;
        // (fix217) In only after 100 ms inside, out only after 250 ms outside (the view no longer snaps between the scope and the eye). Out at
        // once with your head turned away from the gun's line or the eye far off it (twice the stay). A gap in the tests (a menu, the gun
        // put away) restarts the timing.
        bool in_box = g_in_box_was;
        {
            int64_t&      since_ms = g_box_since_ms; // (since when `inside` has differed from the state)
            const int64_t now_ms   = NowMs();
            if (now_ms - g_box_tested_ms > 50) {
                since_ms = 0;
            }
            g_box_tested_ms = now_ms;
            if (g_in_box_was && (!Finite(eye) || facing < kFacing || perp > 2.0f * box * kStay)) {
                in_box   = false;
                since_ms = 0;
            } else if (inside == g_in_box_was) {
                since_ms = 0;
            } else if (since_ms == 0) {
                since_ms = now_ms;
            } else if (now_ms - since_ms >= (inside ? kEnterMs : kLeaveMs)) {
                in_box   = inside;
                since_ms = 0;
            }
        }
        if (in_box != g_in_box_was) {
            g_in_box_was = in_box;
            if (g_box_logs < 60) {
                ++g_box_logs;
                spdlog::info("[Scope] (fix213) your {} eye {} the scope: {:.1f} cm off its sight line (the box {:.1f} cm), {:.1f} cm behind your hand, your "
                             "head {:.0f} deg from the gun's line (at most {:.0f})",
                    left_dom ? "left" : "right", in_box ? "is behind" : "left", perp * 100.0f, box * 100.0f, -behind * 100.0f,
                    glm::degrees(std::acos(std::clamp(facing, -1.0f, 1.0f))), glm::degrees(std::acos(kFacing)));
            }
        }
        Summary(native ? (left_dom ? "full stereo, the left eye: the magnified crop" : "full stereo, the right eye: the scoped eye") : "mono: the magnified crop");
        if (!in_box) {
            {
                std::scoped_lock _{ g_mtx };
                ++g_stats.out_of_box;
                g_stats.worst_perp = std::max(g_stats.worst_perp, perp);
            }
            TellWhere(6, "a scope is up: your dominant eye is not behind it (bring the gun's sight line to your eye)");
            finish();
            return;
        }
        if (!sight.ready()) {
            TellWhere(7, "a scope is up, your eye behind it: not used, the eyepiece cannot be drawn yet (ScopeSight not ready)");
            finish();
            return;
        }

        // (fix217) The shots' line as the game fires them: from the gun's muzzle along its barrel while shots leave from the muzzle (MuzzleFire),
        // else from your head along your right controller's aim (the game's own shots; the gun sight's line the same way). The scope's
        // camera, its crosshair and the crop are all on it.
        const bool      by_barrel  = ModConstants::shootFromMuzzle && MuzzleFire::ShotsFollowBarrel();
        const glm::vec3 shot_from  = by_barrel ? muzzle : middle;
        const glm::vec3 shot_way   = by_barrel ? barrel : fwd;
        // Where the shots land: the laser's point (where the shots' line meets what is drawn), else far along the line. Read first: a hit
        // nearer than the scope's camera and a margin (a wall the muzzle is at) keeps the camera where it is (it would be inside the wall).
        // No reading (the gun sight off, or the hit too near for it) is not taken for a wall.
        glm::vec3 point{};
        bool      have_point = false;
        float     hit_at     = -1.0f;
        {
            bool  hit       = false;
            float along_hit = 0.0f;
            if (vr->laser_hit(hit, along_hit) && hit && world_scale > 0.0f && std::isfinite(along_hit)) {
                hit_at = along_hit / world_scale;
                if (hit_at > kNearestPoint && hit_at < 5000.0f) {
                    point      = shot_from + shot_way * hit_at;
                    have_point = true;
                }
            }
        }
        // (The camera's distance along the shots' line: just past the muzzle (from the head, past the muzzle's place along that line).)
        const float camera_along = by_barrel ? kCameraAhead : std::max(glm::dot(muzzle - shot_from, shot_way), 0.0f) + kCameraAhead;
        const bool  near_wall    = hit_at >= 0.0f && hit_at < camera_along + kWallMargin;
        (void)front; // (fix217: the scope's reach past the muzzle no longer places the camera: it is on the shots' line, below the scope)
        const auto point_for = [&](const glm::vec3& from, float out[2]) {
            return have_point ? Tangents(from, right, upv, ahead, point, out) : WayTangents(right, upv, ahead, shot_way, out);
        };
        vrmod::ScopeSight::Eyepiece eyepiece{};
        if (!WayTangents(right, upv, ahead, shot_way, eyepiece.centre)) {
            TellWhere(8, "a scope is up: the gun's line is not ahead of your eye");
            finish();
            return;
        }
        const float off   = std::min(perp / box, 1.0f);
        const float pupil = std::max(0.3f, 1.0f - 0.6f * off * off); // (smaller as the eye leaves the line: a scope's exit pupil)
        eyepiece.radius   = std::tan(glm::radians(std::clamp(settings.scopeEyepieceDeg, 10.0f, 60.0f)) * 0.5f) * pupil;
        eyepiece.reticle  = true;

        if (native && !left_dom && !near_wall) {
            // The scoped eye: the right eye's view drawn from the scope's camera, on the shots' own line just in front of the muzzle
            // (nothing of the gun before it; your eye's place behind the scope makes no difference far off), looking along that line, level
            // with your head (never rolled): its lens is then centred on where the shots land, at every distance, and narrowed about it.
            // (fix217: was on the sight line above the barrel, so the crosshair sat above the shots by the scope's height.)
            const glm::vec3 camera_at = shot_from + shot_way * camera_along;
            // (A laser point lies on the same line, at least 1 m out and never nearer than the camera and a margin here: looked at, the
            // same way.)
            glm::vec3 look = shot_way;
            if (have_point && glm::length(point - camera_at) > 1e-3f) {
                look = glm::normalize(point - camera_at);
            }
            glm::vec3 cam_up = upv - look * glm::dot(upv, look);
            if (!Finite(camera_at) || !Finite(look) || glm::length(cam_up) < 1e-3f) {
                TellWhere(10, "a scope is up: the gun points straight up or down from your head (not used)");
                finish();
                return;
            }
            cam_up                    = glm::normalize(cam_up);
            const glm::vec3 back      = -look;
            const glm::vec3 cam_right = glm::normalize(glm::cross(cam_up, back));
            cam_up                    = glm::cross(back, cam_right);
            ScopedEye s{};
            s.valid         = true;
            s.frame         = frame;
            s.camera        = glm::mat4{ glm::vec4{ cam_right, 0.0f }, glm::vec4{ cam_up, 0.0f }, glm::vec4{ back, 0.0f }, glm::vec4{ camera_at, 1.0f } };
            s.magnification = m;
            s.radius        = eyepiece.radius;
            s.centre[0]     = eyepiece.centre[0];
            s.centre[1]     = eyepiece.centre[1];
            s.reticle       = true;
            if (!point_for(right_eye, s.point)) {
                TellWhere(8, "a scope is up: the shots' point is not ahead of your eye");
                finish();
                return;
            }
            // How the right eye's view stretches about that point against the scope's (the camera's right and up seen in the eye's axes,
            // times how far ahead its look is): the narrowed lens scaled by these magnifies the same across and up and down.
            const float ahead_z = glm::dot(look, ahead);
            s.lens_scale[0]     = std::clamp(glm::dot(cam_right, right) * ahead_z, 0.3f, 1.0f);
            s.lens_scale[1]     = std::clamp(glm::dot(cam_up, upv) * ahead_z, 0.3f, 1.0f);
            {
                std::scoped_lock _{ g_mtx };
                g_scoped[frame % g_scoped.size()] = s;
                ++g_stats.scoped;
            }
            if (g_mode_was != 1) {
                g_mode_was = 1;
                // (For a test: how far the scope's camera is turned from your head's forward. The right eye's sun shadows are the left eye's
                // (ShadowShare), fitted around the left eye's view; a large turn may show missing or blocky far shadows in the scope.)
                static int turn_logs = 0;
                if (turn_logs++ < 60) {
                    spdlog::info("[Scope] (fix213) the scope's camera turned {:.1f} deg from your head's forward (its sun shadows the left eye's)",
                        glm::degrees(std::acos(std::clamp(glm::dot(look, ahead), -1.0f, 1.0f))));
                }
                if (g_mode_logs < kLogCap) {
                    ++g_mode_logs;
                    spdlog::info("[Scope] (fix213) the scoped eye (full stereo, the right eye): {:.1f}x ({}), the eyepiece {:.0f} deg, the camera {:.1f} cm "
                                 "in front of the muzzle on the shots' line (fix217: {}), looking at {} (its lens centred on it; scaled {:.2f} across, {:.2f} up)",
                        m, m_source, std::clamp(settings.scopeEyepieceDeg, 10.0f, 60.0f), kCameraAhead * 100.0f,
                        by_barrel ? "from the muzzle along the barrel" : "from your head along your controller's aim",
                        have_point ? std::format("the laser's point {:.1f} m out", glm::length(point - shot_from)) : std::string{ "the shots' way (no laser point)" },
                        s.lens_scale[0], s.lens_scale[1]);
                }
            }
            finish();
            TellWhere(100, "the scope is in use");
            return;
        }
        // The magnified crop: mono's one picture (drawn from your head's middle); full stereo's left eye from the right eye's picture; or
        // (the laser finding something nearer than the scope's camera and a margin, the right eye dominant) the right eye's own picture.
        const bool      own_right  = native && !left_dom;
        const int       target     = left_dom ? 0 : 1;
        const bool      from_other = native && !own_right;
        const glm::vec3 target_eye = native ? (own_right ? right_eye : left_eye) : middle;
        const glm::vec3 source_eye = native ? right_eye : middle;
        float           target_point[2]{}, source_point[2]{};
        if (near_wall) {
            std::scoped_lock _{ g_mtx };
            ++g_stats.near_wall;
        }
        if (!point_for(target_eye, target_point) || !point_for(source_eye, source_point)) {
            TellWhere(8, "a scope is up: the shots' point is not ahead of your eye");
            finish();
            return;
        }
        eyepiece.point[0] = target_point[0];
        eyepiece.point[1] = target_point[1];
        sight.set_crop(frame, target, from_other, eyepiece, source_point, m);
        // (The crop not being drawn lately (no picture for it): neither the scope part nor the gun sight's dot hidden for it; it is still
        // asked for, so it shows once it can.)
        const bool crop_failing = sight.crop_failing();
        if (!crop_failing) {
            g_eyepiece_ms.store(NowMs(), std::memory_order_relaxed);
        }
        {
            std::scoped_lock _{ g_mtx };
            ++g_stats.crop;
        }
        // (A crop from the picture behind the scope (mono's, or the right eye's own): the scope part hidden, else its back fills the crop.)
        if (!from_other && !crop_failing && (part.found || g_hidden != nullptr)) {
            HidePart(part);
            crop_hides = g_hidden != nullptr;
        }
        if (!g_hud_told) {
            g_hud_told = true;
            spdlog::info("[Scope] (fix213) the magnified crop is taken from the picture the game laid its interface on: any HUD there is magnified "
                         "with it (left as it is)");
        }
        if (g_mode_was != 2) {
            g_mode_was = 2;
            if (g_mode_logs < kLogCap) {
                ++g_mode_logs;
                spdlog::info("[Scope] (fix213) the magnified crop into the {} eye ({}): {:.1f}x ({}), the eyepiece {:.0f} deg", target == 0 ? "left" : "right",
                    !native ? "mono, from its one picture" : (own_right ? "full stereo, from its own picture" : "full stereo, from the right eye's picture"),
                    m, m_source, std::clamp(settings.scopeEyepieceDeg, 10.0f, 60.0f));
            }
        }
        finish();
        if (own_right) {
            TellWhere(9, "a scope is up: the laser finds something nearer than the scope's camera and a margin (the camera not moved into it): "
                         "the magnified crop from the right eye's own picture");
        } else {
            TellWhere(100, "the scope is in use");
        }
    }
}
