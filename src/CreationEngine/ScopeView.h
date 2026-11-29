#pragma once

#include <cstdint>

#include <glm/glm.hpp>

// (fix213) Scopes on guns, looked through with your eye.
//
// The game aims a scoped gun by zooming its whole view and laying a flat overlay over it (Interface/ScopeMenu.swf: black round a
// reticle). In the headset neither works: the zoom is left out (the gun is in your hand), and the overlay would float in front of your
// eyes. Instead, while the game is aiming down a scope (its overlay up, or its zoom asked for) and your dominant eye is behind the
// gun's sight line (at least 5 cm across, up to 45 cm behind your hand; in after 0.1 s, out after 0.25 s), that eye sees through the
// scope:
// - Full stereo, right eye dominant (the scoped eye): the right eye's view of the world is drawn from the scope itself that frame:
//   its camera put on the shots' own line just in front of the muzzle, looking along it toward where the shots land (level with your
//   head), its lens the eye's own narrowed by the magnification about that point (StereoView): the crosshair is on the shots at every
//   distance. Not with the laser finding something nearer than that camera: then the magnified crop from the right eye's own picture. Its picture gets the eyepiece: black round it, a crosshair on the shots' point
//   (vrcore's ScopeSight). The left eye keeps its own view. Nothing more is drawn: the right eye was drawn anyway.
// - Mono, or full stereo with the left eye dominant (the magnified crop): the eye's picture gets the same eyepiece, filled with a
//   magnified crop of a picture around the shots' point (the right eye's in full stereo: it sees past the scope; mono's one picture,
//   the gun's scope part hidden meanwhile so it does not fill the crop).
// - The eyes taking turns: not in this build (logged); the game's own overlay then, as before.
// In full stereo and mono the game's overlay is drawn nowhere, and its fade to black as a scope is raised made nearly instant.
namespace ScopeView
{
    // Each frame on the game's thread, after the tracked poses are taken (tracking::Snapshot) and before the camera is placed.
    void Update();

    // The scoped eye planned for this frame (full stereo, the right eye): its camera's pose in the tracked room (the headset's own room,
    // as the head pose is: columns right, up, back, place; turned from your head toward where the shots land, never rolled), where the
    // shots land as the right eye sees it (tangents of the head's axes), how the eye's view stretches there (the lens's scale across
    // and up), the magnification and the eyepiece (tangents in the right eye's view). Its lens is the right eye's narrowed by the
    // magnification about that point: what the eye sees there is the scope's view of it, magnified. False: no scoped eye this frame.
    struct ScopedEye
    {
        bool      valid{ false };
        uint32_t  frame{ 0 };
        glm::mat4 camera{ 1.0f };
        float     point[2]{};       // the shots' point as the right eye sees it (the crosshair)
        float     lens_scale[2]{ 1.0f, 1.0f };
        float     centre[2]{};      // the eyepiece's middle (the sight line's way)
        float     radius{ 0.0f };
        float     magnification{ 1.0f };
        bool      reticle{ true };
    };
    bool ScopedEyeFor(uint32_t frame, ScopedEye& out);

    // (StereoView, as it places the right eye's camera.) Placed as the scope for that frame, or not (for the log and the camera cut).
    void NotePlaced(uint32_t frame, bool placed, const char* why_not);

    // The game's scope overlay is not drawn (the setting on, in the headset with the controllers, full stereo or mono).
    bool HidesGameOverlay();
    // The scope's eyepiece was shown in the last moments (the gun sight's dot and beam are hidden meanwhile: GunSight).
    bool EyepieceShown();
    // (The interface's thread, each time the overlay is put off the layer; for the log.)
    void NoteOverlayHidden();
}
