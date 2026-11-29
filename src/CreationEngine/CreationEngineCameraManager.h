#pragma once
#include <RE/N/NiCamera.h>
#include <RE/N/NiMatrix3.h>
#include <glm/vec3.hpp>
#include <memory/FunctionHook.h>
#include <RE/F/FirstPersonState.h>
#include <RE/N/NiQuaternion.h>

#include "math/Math.hpp"

struct Matrix6x4f
{
    float m[6][4];
};

namespace RE
{
    struct NiUpdateData;
}

namespace CreationEngine
{
    struct Viewport
    {
        float left;
        float right;
        float bottom;
        float top;
    };
} // namespace CreationEngine

namespace Scaleform::Gfx
{
    struct alignas(4) Viewport
    {
    public:
        enum class Flag : std::uint32_t
        {
            kIsRenderTexture = 1 << 0,

            kAlphaComposite = 1 << 1,
            kUseScissorRect = 1 << 2,

            kNoSetState = 1 << 3,

            kOrientation_Normal = 0,
            kOrientation_R90    = 1 << 4,
            kOrientation_180    = 1 << 5,
            kOrientation_L90    = kOrientation_R90 | kOrientation_180,
            kOrientation_Mask   = kOrientation_Normal | kOrientation_R90 | kOrientation_180 | kOrientation_L90,

            kStereo_SplitV   = 1 << 6,
            kStereo_SplitH   = 1 << 7,
            kStereo_AnySplit = kStereo_SplitV | kStereo_SplitH,

            kRenderTextureAlpha = kIsRenderTexture | kAlphaComposite,

            kFirstHalFlag = 1 << 8
        };
        std::int32_t bufferWidth;         // 00
        std::int32_t bufferHeight;        // 04
        std::int32_t left;                // 08
        std::int32_t top;                 // 0C
        std::int32_t width;               // 10
        std::int32_t height;              // 14
        std::int32_t scissorLeft;         // 18
        std::int32_t scissorTop;          // 1C
        std::int32_t scissorWidth;        // 20
        std::int32_t scissorHeight;       // 24
                                          //        stl::enumeration<Flag, std::uint32_t> flags;              // 28
        std::uint32_t flags;              // 28
        float         scale       = 1.0f; // 0x2C
        float         aspectRatio = 1.0f; // 0x30
    };

    static_assert(offsetof(Viewport, scale) == 0x2C);
    static_assert(sizeof(Viewport) == 0x34);
} // namespace Scaleform::Gfx

class CreationEngineCameraManager
{
public:
    void InstallHooks();

    inline static CreationEngineCameraManager* Get()
    {
        static auto instance(new CreationEngineCameraManager);
        return instance;
    }

    void                          UpdateWorldCamera();
    // For the log, with the world kept drawn behind a full-screen menu: does the game update the camera itself, and does the view
    // drawn turn with your head (said when the menu closes). tracking: head tracking applied this frame.
    static void                   WatchCameraBehindMenu(RE::NiCamera* worldCamera, bool tracking);
    // Make the current headset position the centre (the view sits exactly at the character's eyes).
    static void                   recenter_head(const char* why);
    // The game's '1st Person Camera - World Reference' camera (null until the game sets its frustum).
    static RE::NiCamera*          first_person_reference_camera();
    // Centre of the head (between the eyes) in game world space, from this frame's camera.
    // False outside first person or before the headset has placed the camera.
    static bool                   head_center_world(glm::vec3& out);
    void                          UpdateFirstPersonCamera();
    // Give the game's first-person camera (which draws the gun and arms) the eye's lens.
    void                          ApplyFirstPersonLens();
    static bool                   first_person_lens_wanted();
    void                          TraceCameras(const char* where);
    void                          ApplyEyeFrustum(RE::NiCamera* pCamera);
    [[nodiscard]] Matrix4x4f      get_camera_eye_transform() const;
    [[nodiscard]] bool            is_aiming() const;
    void                          apply_eye_frustum_values(RE::NiFrustum* pFrustum);
    static void onNiAVObjectUpdateWorld(RE::NiAVObject* obj, RE::NiUpdateData* a_data);
    void onScaleformSetViewPort(uintptr_t* thisMovie, Scaleform::Gfx::Viewport* viewport);

    CreationEngineCameraManager(const CreationEngineCameraManager&)            = delete;
    CreationEngineCameraManager& operator=(const CreationEngineCameraManager&) = delete;

    void onSetNimFrustum(RE::NiCamera* pCamera, RE::NiFrustum* pFrustum);

    void onScaleformMovieSetProjectionMatrix3D(uintptr_t* pInt, Matrix4x4f& mat);
    void onCalcNiFrustum(RE::NiCamera* pCamera, float fov, float aspectRatio, float nearz, float farz, char lodAdjust);

    // (fix214) The HUD's size and depth the same on every headset. The HUD size and HUD depth settings keep their meaning as on the
    // reference picture (a Quest 3's over Virtual Desktop: 1996 pixels across a view 2.752 tangents wide, 2.856 high, the eyes 63.5 mm
    // apart): HUDScale is the share of that picture's view the HUD's box takes, HUDPerspective the pixels one eye's HUD is moved there.
    // On any headset they are turned into the same angles in this picture (the same size, and for the same person the same depth).
    // The reference picture: its view's width and height (tangents), its pixels across, the eyes' distance apart (metres).
    static constexpr float kHudRefTanW   = 2.752f;
    static constexpr float kHudRefTanH   = 2.856f;
    static constexpr float kHudRefPixels = 1996.0f;
    static constexpr float kHudRefIpd    = 0.0635f;
    // The frustum of the picture the interface is drawn into now (full stereo: the right eye's; else this frame's eye's, or mono's).
    static Vector4f HudFrustum();
    // The HUD's box for a reference share: the share of this picture across and down.
    static void HudShares(float reference_share, float& across, float& down);
    // A reference shift in pixels as this picture's pixels (buffer_w pixels across).
    static float HudShiftPixels(float reference_px, int buffer_w);

    [[nodiscard]] float get_fov_adjustment() const;
    // (fix213) The game's own zoom as it last asked for the world camera's lens (degrees: the field of view it asked for less its usual
    // one; below 0 while it zooms, as aiming down sights does), whatever the mod shows. ScopeView takes a scope's magnification from it.
    [[nodiscard]] float game_zoom_degrees() const { return m_fov_adjust; }

private:
    CreationEngineCameraManager()  = default;
    ~CreationEngineCameraManager() = default;
    std::unique_ptr<FunctionHook> m_onNiAVObjectUpdateWorldHook{};
    std::unique_ptr<FunctionHook> m_onUpdateWorldHook{};
    std::unique_ptr<FunctionHook> m_onPerformInputProcessingHook{};
    std::unique_ptr<FunctionHook> m_onCameraCutProcessEventHook{};
    std::unique_ptr<FunctionHook> m_onSetNimFrustumHook{};
    std::unique_ptr<FunctionHook> m_onCalcNimFrustumHook{};
    std::unique_ptr<FunctionHook> m_onScaleformSetViewPortHook{};
    std::unique_ptr<FunctionHook> m_onScaleformMovieSetProjectionMatrix3DHook{};
    std::unique_ptr<FunctionHook> m_onUpdateWorldToCamHook{};
    std::unique_ptr<FunctionHook> m_onUpdateCollisionMatrixHook{};
    std::unique_ptr<FunctionHook> m_onSetViewportHook{};
    std::unique_ptr<FunctionHook> m_onSetCameraScissorHook{};
    std::unique_ptr<FunctionHook> m_onGetCameraRotationHook{};
    std::unique_ptr<FunctionHook> m_onFirstPersonStateUpdatePitchHook{};
//    std::unique_ptr<FunctionHook> m_onGetCameraLocationHook{};
//    void                          UpdateCamera(RE::NiCamera* a_camera, RE::NiUpdateData* a_data);
//    void                          rotateCamera(RE::NiCamera* a_camera, const RE::NiMatrix3* a_rot);
    void                          onSetNiFrustumInternal(RE::NiCamera* pCamera, RE::NiFrustum* pFrustum);
    void                          onScaleformSetViewPortInternal(uintptr_t* thisMovie, Scaleform::Gfx::Viewport* viewport);
    static void onFPSGetCameraRotation(RE::FirstPersonState* fps, RE::NiQuaternion* quat_out);
    unsigned int*                 m_globalFrameCount{};
    float*                        m_globalWorldFov{};

    //    glm::vec3                                    prev_euler{ 0.0f, 0.0f, 0.0f };
    glm::quat                                    prev_quat{ 1.0f, 0.0f, 0.0f, 0.0f };
    std::unordered_map<uintptr_t, RE::NiMatrix3> originalRotations{};
    float                                        m_fov_adjust{ 0.0f };
    [[nodiscard]] float                          get_head_tracking_multiplier() const;
};
