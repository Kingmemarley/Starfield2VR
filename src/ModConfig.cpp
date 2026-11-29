#include "ModConfig.h"
#include "Mods.hpp"
#include <mods/VR.hpp>
#include <mods/VRConfig.hpp>
#ifdef _DEBUG
#include <nvidia/ShaderDebugOverlay.h>
#endif
#include <nvidia/UpscalerAfrNvidiaModule.h>

#include "ModSettings.h"
#include "CreationEngine/CreationEngineEntry.h"
#include "CreationEngine/GameSettingsComponent.h"
#include "CreationEngine/models/ModSettingsStore.h"
#include "CreationEngine/models/GameFlow.h"
#include "CreationEngine/ImpactMelee.h"
#include "CreationEngine/HandActions.h"
#include "CreationEngine/TempleGestures.h"
#include "CreationEngine/HandGrab.h"
#include "CreationEngine/body/BodyIK.h"
#include "CreationEngine/LeftWeapon.h"
#include "CreationEngine/FavoritesWheel.h"
#include "CreationEngine/MeleeThrow.h"
#include "CreationEngine/MenuPointer.h"
#include "CreationEngine/LadderClimb.h"
#include "CreationEngine/Climbing.h"
#include "CreationEngine/Physical.h"
#include "CreationEngine/Haptics.h"

namespace ModSettings {
    // HudScale g_hudScale;
    // CrosshairTranslate g_crosshairTranslate;
    // AW2InternalSettings g_aw2_settings;
    // AW2GameFlow g_game_state;
    // DebugAndCalibration g_debugAndCalibration;
}

namespace {
    // (fix173) LB and RB from the thumbrests and from the grips' taps in the hand scanner and the star map. The game takes LB and RB down
    // together as your power (powers could fire while using the scanner: the right thumbrest's RB was sent whatever else was,
    // and a left thumb touching its rest then made LB + RB), a tap of LB as the scanner on or off, LB held over 0.4 s as the flashlight
    // (the left temple's now), RB in the scanner as its surface map (a star map opened 0.65 s after a scanner tap in a test's log: the
    // right thumb resting there, its RB back as the temple's LB ended). So: never both at once from these (the one that comes second waits
    // until the other is let go, and a moment more; at most a second, else dropped); the left thumbrest's LB only a tap (kThumbTap as the
    // thumb touches, let go then even if it rests on); the right thumbrest's RB never in the scanner, and once taken away (the scanner, a
    // temple's LB, a grenade's hold) not back until the thumb leaves its rest.
    struct Shoulders {
        using Clock = std::chrono::steady_clock;
        Clock::time_point lb_sent{}, rb_sent{}; // the last reports that handed LB / RB to the game
        bool              lb_in_last{ false }, rb_in_last{ false };
        // The left thumbrest's tap.
        bool              lb_touch_was{ false };
        bool              lb_pending{ false }; // touched, waiting for RB to be let go
        Clock::time_point lb_pending_at{};
        bool              lb_on{ false };
        Clock::time_point lb_until{};
        bool              lb_menu{ false }; // (fix192, the review) this tap was on while a menu was shown: it ends as the menu does
        // The right thumbrest's hold.
        bool              rb_touch_was{ false };
        bool              rb_pending{ false }; // touched, waiting for LB to be let go
        Clock::time_point rb_pending_at{};
        bool              rb_on{ false };
        bool              rb_cut{ false }; // taken away: not back until the thumb leaves
        bool              rb_menu{ false }; // (fix192) this RB was on while a menu was shown: it ends as the menu does
        Clock::time_point rb_touched_at{};  // (fix192, the review) when the thumb was last on the rest (a cut ends only once it has been off a while)
        // (fix194) The touches that start just after a menu closed (kAfterMenu): the thumb coming back from the button that closed it.
        // (The review: a "menu" here is any place the face buttons close: a menu, a conversation, build mode, the hand scanner, the mod's own.)
        bool              menu_was{ false };      // such a place was shown at the last poll
        Clock::time_point menu_closed_at{};       // when the last one closed
        bool              lb_after_menu{ false }; // the left thumb's touch began just after a menu closed: no LB until it leaves a while
        Clock::time_point lb_touched_at{};        // when the left thumb was last on its rest
        int               after_menu_logs{ 0 };
        bool              late_logged{ false };   // (the review) the first fresh RB touch 0.5-1.5 s after a close logged (for tuning kAfterMenu)
        int               late_logs{ 0 };
        // The grips' taps (0 the left grip's LB, 1 the right grip's RB).
        bool              grip_was[2]{ false, false };
        bool              grip_queued[2]{ false, false };
        Clock::time_point grip_queued_at[2]{};
        Clock::time_point grip_until[2]{};
        bool              left_waits{ false }; // (fix175) the left grip's LB queued in the star map or build mode: it waits for a combo first
        int               combo_logs{ 0 };
        int               tap_logs{ 0 };
        int               wait_logs{ 0 };
        int               guard_logs{ 0 };
        int               scanner_logs{ 0 };
        int               menu_cut_logs{ 0 };   // (fix192)
        int               filter_cut_logs{ 0 }; // (fix192)
        int               grip_cut_logs{ 0 };   // (fix192)
        int               lb_cut_logs{ 0 };     // (fix192, the review)
    };
    Shoulders g_shoulders{};

    // (fix179) The Y press held back while only the left hand's weapon is out (below): its state, reset while the mod's menu is drawn (the
    // review: a press held back as the menu opened gave a stray X tap, your weapon drawn, as it closed).
    // (fix194) Named for the old layout, where Touch Y was the reload button: it is whichever button sends the game's X (reload; held, your
    // weapons put away or drawn), Touch X with the face buttons as printed.
    struct YHold {
        bool                                  was_down{ false };
        bool                                  held_back{ false };
        bool                                  done{ false };
        std::chrono::steady_clock::time_point since{};
        std::chrono::steady_clock::time_point tap_until{};
    };
    YHold g_y_hold{};

    // (fix208) The shift: Touch X and Y held together (the left controller's two face buttons; on Index its left A and B, bound to the same
    // actions). Each of the two is followed on its own: Deciding as it goes down (not sent yet: the other may join it), Sending once the
    // chord's window has passed with it alone (sent while held, then for the window's length after it is let go, so the game sees the press as
    // long as it was, only later), Consumed while it is part of the shift or was down as the mod's menu closed (sent never, until let go).
    struct Shift {
        using Clock = std::chrono::steady_clock;
        enum class Lone { Up, Deciding, Sending, Consumed };
        Lone              lone[2]{ Lone::Up, Lone::Up }; // [0] Touch X, [1] Touch Y
        Clock::time_point down_at[2]{};
        Clock::time_point send_until[2]{};               // a short tap, or a press's tail, still sent after the button went up
        bool              tap_tail[2]{ false, false };   // (the review) send_until is a short tap's (a new press ends it), not a long press's tail
        bool              was[2]{ false, false };
        bool              active{ false };               // the shift is held: the chord, or (fix215) a button set to Shift
        bool              chord{ false };                // the two held together (the chord)
        bool              a_was{ false }, b_was{ false };
        bool              a_taken{ false }, b_taken{ false }; // Touch A pressed during the shift: Start; B down during it: nothing; until let go
        // (fix208) The triggers while the shift is held: the left one LB (a tap), the right one RB (held). Each is kept from everything else
        // (the game's fire and aim, the menu pointer's click, the mod's own trigger features) from the shift's start, or from a pull begun
        // during it, until it is let go (withheld).
        bool              trig_down[2]{ false, false };     // [0] the left controller's trigger, [1] the right's: pulled (0.6 on, 0.4 off)
        bool              trig_withheld[2]{ false, false };
        Clock::time_point trig_up_since[2]{};          // (the review) since when the trigger is let go by the game's action and under 0.4
        Clock::time_point lb_until{};
        bool              rb_by[2]{ false, false };      // (fix215, the review) RB held by this trigger (each its own: one let go does not end the other's)
        int               trig_logs{ 0 };
        bool              a_swallow{ false }, b_swallow{ false }; // (the review) A / B down while the mod's menu was drawn: nothing until let go
        Clock::time_point start_until{};
        bool              stick_taken{ false };          // the right stick is the shift's D-pad (until it comes back to the middle)
        bool              dpad_armed{ true };
        WORD              dpad_bit{ 0 };
        Clock::time_point dpad_until{};
        int               logs{ 0 };
        int               dpad_logs{ 0 };                // (the review: their own cap, so the shift's own lines are not used up)
        int               button_logs{ 0 };              // (fix215) the Shift button's on and off lines
    };
    Shift g_shift{};
    // (fix208) The right stick's jump and crouch (below): reset while the mod's menu is drawn (the review: a push held as it opened sent no Y on
    // after it closed).
    struct StickJump {
        bool                                  jump_held{ false };
        bool                                  jump_armed{ false };
        bool                                  crouch_armed{ false };
        std::chrono::steady_clock::time_point crouch_until{};
        int                                   logs{ 0 };
    };
    StickJump g_stick_jump{};
    // (fix209) B as the grenade (RB) and Y as the hand scanner (an LB tap) in play (below). b_cut: this B press gives nothing more (neither RB
    // nor B) until let go: begun just after a menu, a conversation, build mode or the scanner closed (the thumb that backed out with B), while
    // climbing, or its RB taken away once (its place ended, or the report lost it): a fresh press of RB later would ready a second grenade.
    struct FaceShoulders {
        bool                                  b_was{ false }, b_rb{ false }, b_cut{ false }, b_sent{ false };
        uint32_t                              serial{ 0 };          // (fix212) grenade presses counted (HandActions answers each)
        // (fix215) The power's press (a button set to Power): held, done (cut), and the presses asked of HandActions counted.
        bool                                  p_was{ false }, p_on{ false }, p_cut{ false };
        uint32_t                              power_serial{ 0 };
        // (fix215) Crouch's tap of B.
        bool                                  crouch_was{ false };
        bool                                  shift_cut{ false };   // (the review) the grenade's button taken by the shift: dropped, told until the shift lets it go
        std::chrono::steady_clock::time_point crouch_until{};
        bool                                  y_was{ false }, y_lb{ false };
        std::chrono::steady_clock::time_point lb_until{};
        int                                   logs{ 0 };
        bool                                  drop_logged{ false };
    };
    FaceShoulders g_face_shoulders{};
    constexpr auto kChordWindow = std::chrono::milliseconds(120); // (fix208) the second of X and Y this soon after the first: the shift
    constexpr auto kShiftTap    = std::chrono::milliseconds(90);  // (fix208) Start and a D-pad press from the shift, a tap this long
    constexpr auto kMinTap      = std::chrono::milliseconds(60);  // (fix208) a lone X or Y let go within the window: sent at least this long
    constexpr auto kShoulderGap = std::chrono::milliseconds(50);   // the other button out of the reports this long before a new press
    constexpr auto kRbAfterLb   = std::chrono::milliseconds(400);  // ...the right thumbrest's RB after an LB (the scanner shows by then)
    constexpr auto kThumbTap    = std::chrono::milliseconds(200);  // the left thumbrest's LB this long (a tap, never the flashlight's hold)
    constexpr auto kGripTap     = std::chrono::milliseconds(90);   // a grip's LB or RB tap in the scanner and the star map
    constexpr auto kLeftGripWait = std::chrono::milliseconds(150); // (fix175) the left grip's LB in the star map and build mode: a combo may join first
    constexpr auto kWaitAtMost  = std::chrono::milliseconds(1000); // a press held back longer than this is dropped
    constexpr auto kThumbLeft   = std::chrono::milliseconds(100);  // (fix192, the review) the right thumb off its rest this long: a cut RB ends
    constexpr int  kPlaceDrawnMs = 100; // (fix192, the review) the scanner or build mode drawn this lately: the right grip's RB tap may run
    constexpr auto kAfterMenu   = std::chrono::milliseconds(500);  // (fix194) a thumbrest touch begun this soon after a menu closed is no press

    // (fix189) The flat screen on or off (the headset's picture off: the game on the monitor), at most every half second, logged.
    void ToggleFlatScreen(const char* by)
    {
        static auto last = std::chrono::steady_clock::now() - std::chrono::seconds(1);
        const auto  now  = std::chrono::steady_clock::now();
        if (now - last <= std::chrono::milliseconds(500)) {
            return;
        }
        last             = now;
        auto& flatScreen = ModSettings::g_internalSettings.forceFlatScreen;
        flatScreen       = !flatScreen;
        spdlog::info("[VR] (fix189) the flat screen turned {} by {}", flatScreen ? "on (the headset's picture off)" : "off (the headset's picture back)", by);
    }

    // (fix189) F12: Steam's screenshot key too, and Windows reports it whatever window has the keyboard, so it counts only while the game's
    // window is in front. A press is the key found down when it was up at the last look (not Windows' "pressed since the last call" bit,
    // which kept a press made in another window, or while this mod's menu was open, for later). Looked at before the controllers' idle test
    // (the review: with the headset off, no buttons for 30 s, the mod stopped before it, and F12 is just what one presses then to play on
    // the monitor).
    void FlatScreenKey()
    {
        static bool was  = false;
        const bool  down = (GetAsyncKeyState(VK_F12) & 0x8000) != 0;
        const bool  hit  = down && !was;
        was              = down;
        if (!hit) {
            return;
        }
        const HWND window = g_framework != nullptr ? g_framework->get_window() : nullptr;
        const HWND front  = GetForegroundWindow();
        if (window != nullptr && front != nullptr && (front == window || GetAncestor(front, GA_ROOT) == GetAncestor(window, GA_ROOT))) {
            ToggleFlatScreen("F12 (the game's window in front)");
        }
    }
}

Mods::Mods() {
    m_mods.emplace_back(VRConfig::get());
    m_mods.emplace_back(VR::get());
    m_mods.emplace_back(UpscalerAfrNvidiaModule::Get());
#ifdef _DEBUG
    m_mods.emplace_back(ShaderDebugOverlay::Get());
#endif
    m_mods.emplace_back(CreationEngineEntry::Get());
    m_mods.emplace_back(GameSettingsComponent::Get());
}




void VR::on_xinput_get_state(uint32_t* retval, uint32_t user_index, XINPUT_STATE* state) {
//    ZoneScopedN(__FUNCTION__);
    auto pXinputGamepad = (XINPUT_GAMEPAD*)state;

    const auto now = std::chrono::steady_clock::now();

    if (now - m_last_xinput_update > std::chrono::seconds(2)) {
        m_lowest_xinput_user_index = user_index;
    }

    if (user_index < m_lowest_xinput_user_index) {
        m_lowest_xinput_user_index = user_index;
        spdlog::info("[VR] Changed lowest XInput user index to {}", user_index);
    }

    if (user_index != m_lowest_xinput_user_index) {
        if (!m_spoofed_gamepad_connection && is_using_controllers()) {
            spdlog::info("[VR] XInputGetState called, but user index is {}", user_index);
        }

        return;
    }

    if (!m_spoofed_gamepad_connection) {
        spdlog::info("[VR] Successfully spoofed gamepad connection @ {}", user_index);
    }

    m_last_xinput_update = now;
    m_spoofed_gamepad_connection = true;

    if (is_using_controllers_within(std::chrono::minutes(5)))
        if (is_using_controllers_within(std::chrono::minutes(5)))
        {
            *retval = ERROR_SUCCESS;

        }

    // The menu pointer (a game menu on its panel): the hand pointing at it clicks with its trigger, which is then not the
    // gamepad's (bit 0: the left controller's, bit 1: the right one's).
    // (fix208) A trigger the shift has (LB / RB, as last worked out below) clicks nothing.
    const int pointer_triggers = MenuPointer::Update(is_action_active(m_action_trigger, get_left_joystick()) && !g_shift.trig_withheld[0],
        is_action_active(m_action_trigger, get_right_joystick()) && !g_shift.trig_withheld[1], is_using_controllers() && !g_framework->is_drawing_ui());

    FlatScreenKey(); // (fix189: before the idle test)

    if (!is_using_controllers()) {
        return;
    }

//    // Clear button state for VR controllers
//    if (is_using_controllers_within(std::chrono::seconds(5))) {
//        state->Gamepad.wButtons = 0;
//        state->Gamepad.bLeftTrigger = 0;
//        state->Gamepad.bRightTrigger = 0;
//        state->Gamepad.sThumbLX = 0;
//        state->Gamepad.sThumbLY = 0;
//        state->Gamepad.sThumbRX = 0;
//        state->Gamepad.sThumbRY = 0;
//    }


    const auto wants_swap = m_swap_controllers->value();
    const auto left_joystick = !wants_swap ? get_left_joystick():get_right_joystick();
    const auto right_joystick = !wants_swap? get_right_joystick():get_left_joystick();

    const auto is_left_joystick_click_down = is_action_active(m_action_joystick_click, left_joystick);
    const auto is_right_joystick_click_down = is_action_active(m_action_joystick_click, right_joystick);

    // The stick clicks the game gets: the left one's is sprint, the right one's melee. (fix198) This menu opens and closes with F11
    // only (its window's close button closes it too): both sticks clicked together no longer toggle it, now that the everyday settings
    // are in the game's own Settings > VR tab. So each click goes to the game as it is, also both together, with no wait to see whether
    // the other stick joins it (before, a click was held back 100 ms for that, and one down together with the other's went nowhere).
    bool send_stick_click[2]{ is_left_joystick_click_down, is_right_joystick_click_down }; // left, right

    // (fix215) The buttons in play (Settings > VR, "Buttons in play"): A, B, X, Y (as printed: Swap Controller Inputs does not move them) and
    // the two triggers (the game's hands: the right one is your gun hand's) each have one action in play: Use, Grenade, Power, Reload, Hand
    // scanner, Jump, Crouch, Fire, Shift or Nothing (GameFlow::PlayAction). In play means where fix209's B grenade and Y scanner were: first
    // person on foot, the face buttons as printed, not in a menu, a conversation, build mode, the favorites, a seat or the pilot's seat, on a
    // ladder or the flat screen, nor while the game holds you still; with the hand scanner up only a button set to the hand scanner works
    // (its LB closes it) and (fix219) a button set to Shift (the shift works there too), the others keep their letters' jobs (B its back).
    // Everywhere else every button keeps its own job, as before. With Level view off (the right stick does not jump or crouch then) Y jumps
    // and B crouches when no button is set to Jump or Crouch. A trigger keeps its own jobs where they apply (the left one: the left hand's
    // weapon chosen, the flashlight at your temple, the left grip's favorites wheel and D-pad, guiding a thrown weapon, a weapon you hold;
    // the right one: the scanner at your temple, a weapon you hold, guiding a thrown weapon, climbing): such a pull is its job's until let
    // go, any other its binding's. The right trigger set to Fire and the left one set to Nothing are as before (no binding in between).
    const auto& bind_set    = GameFlow::gStore.internalSettings;
    const bool  bind_scanner = GameFlow::isScannerOpen();
    const bool  bind_place   = bind_set.faceButtonsAsPrinted && GameFlow::isInFirstPerson() && !GameFlow::isShowingMenu() && !GameFlow::isInDialogue() &&
                            !GameFlow::isWorkshopShown() && !GameFlow::isFavoritesShown() && !FavoritesWheel::IsOpen() && !GameFlow::isPilotingShip() &&
                            !LeftWeapon::PlayerSeated() && !GameFlow::isOnLadder() && !LadderClimb::HeadWanted() && !GameFlow::isImmovable() &&
                            !GameFlow::isControlledByAI() && !ModSettings::showFlatScreenDisplay() && !g_framework->is_drawing_ui();
    int bind[GameFlow::kBtnCount]{};
    {
        bool any_jump = false, any_crouch = false;
        for (int i = 0; i < GameFlow::kBtnCount; ++i) {
            bind[i]    = std::clamp(bind_set.buttonBind[i], 0, static_cast<int>(GameFlow::kActCount) - 1);
            any_jump   = any_jump || bind[i] == GameFlow::kActJump;
            any_crouch = any_crouch || bind[i] == GameFlow::kActCrouch;
        }
        if (!bind_set.levelView) {
            static bool told = false;
            if ((!any_jump || !any_crouch) && !told) {
                told = true;
                spdlog::info("[Buttons] (fix215) Level view off: {}{}{} (no button set to them; the right stick does not jump or crouch then)",
                    !any_jump ? "Y jumps" : "", !any_jump && !any_crouch ? " and " : "", !any_crouch ? "B crouches" : "");
            }
            if (!any_jump) {
                bind[GameFlow::kBtnY] = GameFlow::kActJump;
            }
            if (!any_crouch) {
                bind[GameFlow::kBtnB] = GameFlow::kActCrouch;
            }
        }
    }
    // An action applies now (in play; with the scanner up only the hand scanner's, and (fix219) the shift: a button set to Shift is the
    // shift in the scanner too, so its LB, RB, D-pad and Start work there; the scanner's other buttons keep their jobs, B its back).
    const auto applies = [&](int action) {
        return bind_place && (!bind_scanner || action == GameFlow::kActScanner || action == GameFlow::kActShift);
    };
    // A button's binding applies now.
    const auto bound = [&](int button) { return applies(bind[button]); };
    // The triggers' presses (the game's hands: [0] left, [1] right): each judged as it goes down, its binding's if it is free of its own jobs
    // then (and the binding is not the trigger's own: Fire for the right, Nothing for the left), until let go.
    struct TriggerBind {
        bool was[2]{ false, false };
        bool mine[2]{ false, false };  // this press is the binding's (judged as it went down), until let go
        bool cut[2]{ false, false };   // (the review) ...and its place ended meanwhile: nothing more from it until let go
        int  act[2]{ -1, -1 };         // (the review) the action it began with (a binding changed mid-press is not followed)
        bool pull_down[2]{ false, false }; // (the review) a trigger set to Shift: down past 0.6 of its pull, up below 0.4
        std::chrono::steady_clock::time_point action_at[2]{}; // (the review) when the game's trigger action was last on
        int  logs{ 0 };
    };
    static TriggerBind tb{};
    bool trig_in[2]{ false, false }; // a trigger held for its binding now (in its place)
    // (The review) The left trigger cannot be the shift while the left hand's weapon has it (dual wielding with one chosen).
    const bool lt_owned = bind_set.dualWield && LeftWeapon::FormId() != 0;
    {
        const bool left_pointing_now  = (pointer_triggers & (wants_swap ? 2 : 1)) != 0;
        const bool right_pointing_now = (pointer_triggers & (wants_swap ? 1 : 2)) != 0;
        for (int g = 0; g < 2; ++g) {
            const bool left   = g == 0;
            const int  action = bind[left ? GameFlow::kBtnLeftTrigger : GameFlow::kBtnRightTrigger];
            // (The review) A trigger set to Shift by its pull (0.6 down, 0.4 up), as the shift's own triggers are; else the game's action.
            const bool phys_left = left != wants_swap; // (the controller in your left hand)
            const float pull     = get_trigger_raw(phys_left);
            const bool pull_was  = tb.pull_down[g];
            tb.pull_down[g]      = tb.pull_down[g] ? pull > 0.4f : pull > 0.6f;
            if (tb.pull_down[g] && !pull_was) {
                tb.action_at[g] = now; // (the half second counted from the pull too)
            }
            // (The review) Or up once the game's trigger action has been off for half a second (a trigger that rests a little pulled, as
            // the shift's let-go counts it).
            const bool trigger_action = is_action_active(m_action_trigger, left ? left_joystick : right_joystick);
            if (trigger_action) {
                tb.action_at[g] = now;
            } else if (tb.pull_down[g] && now - tb.action_at[g] >= std::chrono::milliseconds(500)) {
                tb.pull_down[g] = false;
            }
            const bool down      = (tb.mine[g] ? tb.act[g] : action) == GameFlow::kActShift
                                       ? tb.pull_down[g]
                                       : is_action_active(m_action_trigger, left ? left_joystick : right_joystick);
            if (down && !tb.was[g]) {
                const bool own = left ? action == GameFlow::kActNothing : action == GameFlow::kActFire;
                // (The review) Nor a pull begun while the shift is held: it is the shift's (LB or RB).
                const bool free_now =
                    !g_shift.active &&
                    (left ? !left_pointing_now && !is_action_active(m_action_grip, left_joystick) && !TempleGestures::HoldsTrigger(true) &&
                                !lt_owned && !MeleeThrow::Away(true) && !HandGrab::HoldingWith(true)
                          : !right_pointing_now && !HandGrab::SuppressRightTrigger() && !MeleeThrow::BlocksRightTrigger() &&
                                !TempleGestures::HoldsTrigger(false) && !Climbing::Active() &&
                                !(bind_set.alternativeJoyLayout && is_action_active(m_action_grip, left_joystick))); // (the alternative layout's RB)
                tb.mine[g] = !own && bound(left ? GameFlow::kBtnLeftTrigger : GameFlow::kBtnRightTrigger) && free_now;
                tb.cut[g]  = false;
                tb.act[g]  = tb.mine[g] ? action : -1;
                if (tb.logs < 20 && !own && bound(left ? GameFlow::kBtnLeftTrigger : GameFlow::kBtnRightTrigger)) {
                    ++tb.logs;
                    spdlog::info("[Buttons] (fix215) the {} trigger in play: {}", left ? "left" : "right",
                        tb.mine[g] ? "its binding's" : "its own job's (a weapon, a temple, the grip's combo, the shift...)");
                }
            }
            if (!down) {
                tb.mine[g] = false;
                tb.cut[g]  = false;
                tb.act[g]  = -1;
            }
            // (The review) Its place ended while held (a menu, a seat, the scanner...): this press gives nothing more, not even as it comes back.
            if (tb.mine[g] && !applies(tb.act[g])) {
                tb.cut[g] = true;
            }
            tb.was[g]  = down;
            trig_in[g] = tb.mine[g] && !tb.cut[g] && down;
        }
    }
    // The shift from a button set to Shift (held), in play; then the X + Y chord is not looked for in play (X and Y at once, no wait).
    // (The review) Each such press is judged as it goes down (in play, the binding Shift then), and ends for good with its place (a menu, the
    // mod's menu, a seat...; fix219: not the hand scanner, where the shift works too): no shift coming back mid-press.
    bool       shift_src[GameFlow::kBtnCount]{}; // (the buttons making the shift now)
    bool       any_shift_bind = false;
    {
        struct ShiftPress {
            bool was[4]{ false, false, false, false };
            bool on[4]{ false, false, false, false };
        };
        static ShiftPress sp{};
        const bool raw_btn[4]{ is_action_active_any_joystick(m_action_a_button_right), is_action_active_any_joystick(m_action_b_button_right),
            is_action_active_any_joystick(m_action_a_button_left), is_action_active_any_joystick(m_action_b_button_left) };
        const bool shift_place = applies(GameFlow::kActShift); // (fix219: in play, also with the hand scanner up)
        for (int i = 0; i < GameFlow::kBtnCount; ++i) {
            if (i < 4) {
                if (raw_btn[i] && !sp.was[i]) {
                    sp.on[i] = shift_place && bind[i] == GameFlow::kActShift;
                }
                if (!raw_btn[i] || !shift_place) {
                    sp.on[i] = false; // (let go, or its place ended: not again until a new press)
                }
                sp.was[i]    = raw_btn[i];
                shift_src[i] = sp.on[i];
            } else {
                shift_src[i] = trig_in[i - 4] && tb.act[i - 4] == GameFlow::kActShift;
            }
            // (The review) A trigger set to Shift counts only while it can be the shift (the left one not the left weapon's).
            if (bind[i] == GameFlow::kActShift && shift_place && !(i == GameFlow::kBtnLeftTrigger && lt_owned)) {
                any_shift_bind = true;
            }
        }
    }
    const bool button_shift = shift_src[0] || shift_src[1] || shift_src[2] || shift_src[3] || shift_src[4] || shift_src[5];

    // (fix208) The shift: Touch X and Y held together (the two face buttons of the left controller, the same buttons whatever the face-button
    // layout or Swap Controller Inputs; on Index its left A and B). While it is held: Touch A taps Start (the Data menu; in a menu whatever
    // Start does there, as the menu button), Touch B does nothing (it is not sent while the shift is held, nor until let go), the left trigger
    // taps LB and the right trigger holds RB (the scanner, a grenade; in menus the tabs: below), and the right controller's stick is the D-pad
    // (one press for each push past the middle; no turning or walking from it until it is back in the middle). For headsets whose menu button never reaches the game (SteamVR keeps the Touch left menu button and the Index
    // system button for its own dashboard; the PlayStation VR2 Sense's Options gets nothing by itself there), and it works on every headset.
    // The chord: the second of the two goes down within kChordWindow of the first (or both together). So a lone X or Y waits that long before
    // it reaches the game, and is then sent for as long as it was held (only later): the reload button's hold (your weapons put away) keeps its
    // length; let go within the window, it is a tap of the same length. X and Y themselves are never sent from the shift, so neither reloads,
    // jumps or puts a weapon away (nor the reload button's double press, which only sees what is sent; in the old face-button layout they
    // are the game's B and X, likewise not sent). Not while the mod's menu is open (a button, X, Y, A or B, still down as it closes counts
    // once let go). Not with the Steam Frame's controllers: all four letters are on their right
    // controller (X and Y with A under one thumb), and they have their own Menu and View buttons; X and Y are sent at once there, as before.
    const bool frame_controllers = is_openxr_loaded() && m_openxr->frame_controllers_now.load();
    bool       shift_start_tap   = false; // Start tapped for the game now
    bool       shift_lb          = false; // LB for the game now (the left trigger's tap)
    bool       shift_rb          = false; // RB for the game now (held with the right trigger)
    WORD       shift_dpad        = 0;     // a D-pad press for the game now
    bool       shift_stick_taken = false; // the right controller's stick is the shift's now: nothing else gets it
    bool       send_xy[2]{ false, false }; // Touch X, Touch Y as the game may see them
    bool       send_ab[2]{ false, false }; // Touch A, Touch B likewise
    {
        auto&      sf    = g_shift;
        const bool raw[2]{ is_action_active_any_joystick(m_action_a_button_left), is_action_active_any_joystick(m_action_b_button_left) };
        const bool raw_a = is_action_active_any_joystick(m_action_a_button_right);
        const bool raw_b = is_action_active_any_joystick(m_action_b_button_right);
        const auto stick = get_joystick_axis(m_right_joystick); // (the right controller's own stick, whatever Swap Controller Inputs says)
        const float push = std::max(std::abs(stick.x), std::abs(stick.y));
        const bool  a_fresh = raw_a && !sf.a_was;
        const bool  b_fresh = raw_b && !sf.b_was;
        const auto  log = [&](const char* what) {
            if (sf.logs < 40) {
                ++sf.logs;
                spdlog::info("[Buttons] (fix208) the shift (X + Y held): {}", what);
            }
        };
        const auto  log_dpad = [&](const char* what) {
            if (sf.dpad_logs < 20) {
                ++sf.dpad_logs;
                spdlog::info("[Buttons] (fix208) the shift (X + Y held): {}", what);
            }
        };
        if (frame_controllers || g_framework->is_drawing_ui()) {
            // (The Frame: X and Y as they are. The mod's menu: it has the buttons; one still down as it closes is sent never, until let go.)
            const bool menu = !frame_controllers;
            for (int h = 0; h < 2; ++h) {
                sf.lone[h]       = menu && raw[h] ? Shift::Lone::Consumed : Shift::Lone::Up;
                sf.send_until[h] = {};
                send_xy[h]       = !menu && raw[h];
            }
            sf.active      = false;
            sf.chord       = false;
            sf.a_taken     = false;
            sf.b_taken     = false;
            sf.start_until = {};
            // (The review) A and B down while the mod's menu is drawn: nothing from them until let go (not a press as it closes).
            if (g_framework->is_drawing_ui()) {
                sf.a_swallow = sf.a_swallow || raw_a;
                sf.b_swallow = sf.b_swallow || raw_b;
            }
            sf.dpad_until  = {};
            sf.stick_taken = false;
        } else {
            for (int h = 0; h < 2; ++h) {
                if (raw[h] && !sf.was[h]) {
                    // (A short tap still being sent ends: the new press is one of its own. The review: a long press's tail is kept whole, the game
                    // seeing it as long as it was; the new press is sent only after its own window, so there is a gap between the two.)
                    if (sf.tap_tail[h]) {
                        sf.send_until[h] = {};
                    }
                    sf.down_at[h]    = now;
                    // (fix215) In play with a button set to Shift there is no chord to wait for: X and Y go at once.
                    sf.lone[h] = sf.chord ? Shift::Lone::Consumed : (any_shift_bind ? Shift::Lone::Sending : Shift::Lone::Deciding);
                }
            }
            // Both down and both still being decided: the second came within the window (or both at once).
            if (!any_shift_bind && !sf.chord && raw[0] && raw[1] && sf.lone[0] == Shift::Lone::Deciding && sf.lone[1] == Shift::Lone::Deciding) {
                sf.chord      = true;
                sf.lone[0]    = Shift::Lone::Consumed;
                sf.lone[1]    = Shift::Lone::Consumed;
                sf.dpad_armed = push < 0.3f; // (a stick already pushed gives no D-pad until it is back in the middle)
                const auto gap = std::chrono::duration_cast<std::chrono::milliseconds>(sf.down_at[0] > sf.down_at[1] ? sf.down_at[0] - sf.down_at[1]
                                                                                                                      : sf.down_at[1] - sf.down_at[0]);
                log(fmt::format("on ({} ms between the two presses): A taps Start, the triggers are LB and RB, the right stick the D-pad, B nothing",
                                gap.count())
                        .c_str());
            }
            if (sf.chord && !raw[0] && !raw[1]) {
                sf.chord = false;
                log("off (both let go)");
            }
            // (fix215) The shift: the chord, or a button set to Shift held (in play).
            {
                const bool was_active = sf.active;
                sf.active             = sf.chord || button_shift;
                if (sf.active && !was_active && !sf.chord) {
                    sf.dpad_armed = push < 0.3f;
                    if (sf.button_logs < 20) { // (the review: their own cap)
                        ++sf.button_logs;
                        spdlog::info("[Buttons] (fix215) the shift on: a button set to Shift is held (A taps Start, Y taps LB (fix219), the other "
                                     "trigger is LB or RB, the right stick the D-pad; also with the hand scanner up)");
                    }
                } else if (!sf.active && was_active && !sf.chord && !button_shift && sf.button_logs < 20) {
                    ++sf.button_logs;
                    spdlog::info("[Buttons] (fix215) the shift off: the Shift button let go");
                }
            }
            for (int h = 0; h < 2; ++h) {
                switch (sf.lone[h]) {
                case Shift::Lone::Deciding:
                    if (!raw[h]) {
                        // Let go within the window: a tap as long as it was held (at least kMinTap, for the game to see it).
                        const auto held  = std::chrono::duration_cast<std::chrono::milliseconds>(now - sf.down_at[h]);
                        sf.send_until[h] = now + std::max<std::chrono::milliseconds>(held, kMinTap);
                        sf.tap_tail[h]   = true;
                        sf.lone[h]       = Shift::Lone::Up;
                    } else if (now - sf.down_at[h] >= kChordWindow) {
                        sf.lone[h] = Shift::Lone::Sending; // (alone: the game's from now on)
                    }
                    break;
                case Shift::Lone::Sending:
                    if (!raw[h]) {
                        sf.send_until[h] = now + kChordWindow; // (the press's tail: as long as it was held)
                        sf.tap_tail[h]   = false;
                        sf.lone[h]       = Shift::Lone::Up;
                    }
                    break;
                case Shift::Lone::Consumed:
                    if (!raw[h]) {
                        sf.lone[h] = Shift::Lone::Up;
                    }
                    break;
                case Shift::Lone::Up:
                    break;
                }
                send_xy[h] = sf.lone[h] == Shift::Lone::Sending || now < sf.send_until[h];
            }
            // Touch A pressed while the shift is held: Start, until let go (also once the shift is let go first). Touch B down at any moment of
            // the shift (pressed in it, or already held as it began): nothing, until let go (a B held into it or out of it gives no fresh press).
            if (sf.active && a_fresh && !shift_src[GameFlow::kBtnA]) { // (fix215: not A itself set to Shift)
                sf.a_taken     = true;
                sf.start_until = now + kShiftTap;
                log(GameFlow::isShowingMenu() ? "A: Start tapped (in a menu: as the menu button there)" : "A: Start tapped (the Data menu)");
            }
            if (sf.active && raw_b && !sf.b_taken) {
                sf.b_taken = true;
                log(b_fresh ? "B: nothing (not sent until let go)" : "B, held as the shift began: not sent any more until let go");
            }
            // The right stick: the D-pad while the shift is held, one press for each push (past 0.6, back below 0.3 before the next), mostly
            // along one axis; kept from everything else until it is back in the middle.
            if (sf.active) {
                sf.stick_taken = true;
                if (push < 0.3f) {
                    sf.dpad_armed = true;
                } else if (sf.dpad_armed && push >= 0.6f) {
                    sf.dpad_armed = false;
                    sf.dpad_bit   = static_cast<WORD>(std::abs(stick.x) > std::abs(stick.y) ? (stick.x > 0.0f ? XINPUT_GAMEPAD_DPAD_RIGHT : XINPUT_GAMEPAD_DPAD_LEFT)
                                                                          : (stick.y > 0.0f ? XINPUT_GAMEPAD_DPAD_UP : XINPUT_GAMEPAD_DPAD_DOWN));
                    sf.dpad_until = now + kShiftTap;
                    log_dpad(sf.dpad_bit == XINPUT_GAMEPAD_DPAD_UP     ? "the right stick: D-pad up"
                        : sf.dpad_bit == XINPUT_GAMEPAD_DPAD_DOWN ? "the right stick: D-pad down"
                        : sf.dpad_bit == XINPUT_GAMEPAD_DPAD_LEFT ? "the right stick: D-pad left"
                                                                  : "the right stick: D-pad right");
                }
            } else if (push < 0.3f) {
                sf.stick_taken = false;
            }
        }
        // (fix208) The triggers while the shift is held: the left controller's taps LB (as the left thumbrest's: kThumbTap, the scanner on or
        // off; in a menu its previous tab), the right one's holds RB while it is pulled (as the right thumbrest's: a grenade readied, thrown as
        // it is let go; in a menu its next tab). Each trigger is kept (withheld) from the shift's start, and from any pull begun during it, until
        // it is let go: no shot, aim or menu pointer's click, and none of the mod's trigger features (the left weapon, the favorites wheel, the
        // temples' flashlight and scanner, the hand grab, a thrown weapon's guiding: vrcore gives them its pull as 0). Let go means the pull
        // under 0.3 with the game's trigger action off (so nothing fires as it comes back), or the action off with the pull under 0.4 for half a
        // second (a trigger that rests a little pulled). Both work whatever "Thumbrests as LB/RB" says, and in
        // the alternative layout (its left grip + trigger LB/RB come from the triggers, which the shift has then). In play LB and RB are still
        // never handed over together (the rule at the end); a grenade that owns RB, and the open favorites wheel, take neither.
        {
            const bool frame_or_menu = frame_controllers || g_framework->is_drawing_ui();
            for (int h = 0; h < 2; ++h) {
                const bool  left   = h == 0;
                const float pull   = get_trigger_raw(left);
                const bool  action = is_action_active(m_action_trigger, left ? get_left_joystick() : get_right_joystick());
                const bool  was    = sf.trig_down[h];
                sf.trig_down[h]    = was ? pull > 0.4f : pull > 0.6f;
                const bool fresh   = sf.trig_down[h] && !was;
                if (sf.trig_down[h] || action) {
                    sf.trig_up_since[h] = now;
                }
                const bool let_go  = (pull < 0.3f && !action) || (!action && now - sf.trig_up_since[h] >= std::chrono::milliseconds(500));
                if (frame_controllers) {
                    sf.trig_withheld[h] = false;
                } else if (sf.active && !frame_or_menu) {
                    sf.trig_withheld[h] = true;
                } else if (let_go) {
                    sf.trig_withheld[h] = false;
                }
                if (frame_or_menu) {
                    if (left) {
                        sf.lb_until = {};
                    }
                    sf.rb_by[h] = false; // (fix215, the review: each trigger's own RB)
                    continue;
                }
                // (fix215, the review) Which lane this trigger gives: by the controller in your hand for the X + Y chord (fix208), by the
                // game's hand for a Shift button (with Swap Controller Inputs the gun hand's trigger is RB).
                const bool lb_lane = sf.chord ? left : (wants_swap ? !left : left);
                if (!sf.trig_withheld[h]) { // (the review: an LB tap under way keeps its length; RB ends with its trigger)
                    sf.rb_by[h] = false;
                    continue;
                }
                // (fix215) A trigger that is the shift itself (set to Shift) gives no LB or RB (it stays kept from everything else meanwhile).
                if (shift_src[GameFlow::kBtnLeftTrigger + (wants_swap ? 1 - h : h)]) {
                    sf.rb_by[h] = false;
                    continue;
                }
                if (lb_lane && fresh && sf.active) {
                    sf.lb_until = now + kThumbTap;
                    if (sf.trig_logs < 20) {
                        ++sf.trig_logs;
                        spdlog::info("[Buttons] (fix208) the shift: {} trigger taps LB{}", left ? "the left" : "the right", GameFlow::isShowingMenu() ? " (the menu's previous tab)" : "");
                    }
                }
                if (lb_lane) {
                    sf.rb_by[h] = false;
                } else {
                    if (fresh && sf.active) {
                        sf.rb_by[h] = true;
                        if (sf.trig_logs < 20) {
                            ++sf.trig_logs;
                            spdlog::info("[Buttons] (fix208) the shift: {} trigger holds RB{}", left ? "the left" : "the right", GameFlow::isShowingMenu() ? " (the menu's next tab)" : "");
                        }
                    } else if (!sf.trig_down[h]) {
                        sf.rb_by[h] = false;
                    }
                }
            }
            withhold_trigger(true, sf.trig_withheld[0]);
            withhold_trigger(false, sf.trig_withheld[1]);
        }
        if (!raw_a) {
            sf.a_taken   = false;
            sf.a_swallow = false;
        }
        if (!raw_b) {
            sf.b_taken   = false;
            sf.b_swallow = false;
        }
        sf.was[0] = raw[0];
        sf.was[1] = raw[1];
        sf.a_was  = raw_a;
        sf.b_was  = raw_b;
        send_ab[0]        = raw_a && !sf.a_taken && !sf.a_swallow;
        send_ab[1]        = raw_b && !sf.b_taken && !sf.b_swallow;
        shift_start_tap   = now < sf.start_until;
        shift_lb          = now < sf.lb_until;
        shift_rb          = sf.rb_by[0] || sf.rb_by[1];
        shift_dpad        = now < sf.dpad_until ? sf.dpad_bit : 0;
        shift_stick_taken = sf.stick_taken;
    }

    // (fix194) The face buttons. As printed (setting FaceButtonsAsPrinted, on by default): each Touch button sends the game's button of
    // the same letter (right A = A, right B = B, left X = X, left Y = Y), so the game's prompts name the button to press, and back (B, the
    // right hand) is no longer next to drop (X, the left hand): in the old layout both were under the left thumb, one above the other, and
    // a slip off back dropped the item. The letters are printed on the controllers, so Swap Controller Inputs does not move them. Off: the
    // old layout exactly, the hands swapped with Swap Controller Inputs as before (right A = A, left X = B, right B = Y, left Y = X).
    // Starfield's own actions: A use, take, talk (menus: select); B sneak (menus: back); X reload, held: your weapons put away or drawn
    // (menus: drop, transfer; build mode: delete); Y jump, in the air the boost pack (menus: favorite; Settings: defaults).
    // (fix208) From the four buttons as the shift leaves them (send_ab, send_xy: Touch A, B, X, Y).
    const bool as_printed = GameFlow::gStore.internalSettings.faceButtonsAsPrinted;
    const bool touch_a = send_ab[0], touch_b = send_ab[1], touch_x = send_xy[0], touch_y = send_xy[1];
    const bool face_a = as_printed ? touch_a : (!wants_swap ? touch_a : touch_x); // the game's A
    const bool face_b = as_printed ? touch_b : (!wants_swap ? touch_x : touch_a); // the game's B
    const bool face_x = as_printed ? touch_x : (!wants_swap ? touch_y : touch_b); // the game's X (reload)
    const bool face_y = as_printed ? touch_y : (!wants_swap ? touch_b : touch_y); // the game's Y

    if (g_framework->is_drawing_ui()) {
        // (fix179, the review) A Y press held back below ends here: the mod's menu has the buttons now; no tap of X once it closes, and a
        // press held through the menu reaches the game in no way until it is let go.
        g_y_hold.held_back = face_x;
        g_y_hold.done      = true;
        g_y_hold.tap_until = {};
        g_y_hold.was_down  = face_x;
        // (fix192, the review) The thumbrests and the grips' taps likewise, their state taken as it stands now: closing the mod's menu with a
        // thumb resting is no fresh touch (the right one's RB in play readied a grenade, thrown as the thumb left), an RB held into the menu does
        // not come back as a fresh press, and a resting right thumb gives no RB until it leaves its rest and touches again; no grip's tap waits
        // or runs on.
        {
            auto& sh        = g_shoulders;
            sh.rb_touch_was = is_action_active_any_joystick(m_action_thumbrest_touch_right);
            sh.rb_pending = sh.rb_on = sh.rb_menu = false;
            sh.rb_cut       = sh.rb_touch_was;
            if (sh.rb_touch_was) {
                sh.rb_touched_at = now;
            }
            sh.lb_touch_was = is_action_active_any_joystick(m_action_thumbrest_touch_left);
            sh.lb_pending = sh.lb_on = sh.lb_menu = false;
            sh.grip_was[0]  = is_action_active(m_action_grip, left_joystick);
            sh.grip_was[1]  = is_action_active(m_action_grip, right_joystick);
            sh.grip_queued[0] = sh.grip_queued[1] = false;
            sh.grip_until[0] = sh.grip_until[1] = {};
            sh.menu_was     = true; // (fix194, the review) the mod's menu counts as a place: closing it starts the touch guard's window
        }
        // (fix208, the review) The right stick's jump and crouch: nothing held on, and a push still held as the menu closes counts only once
        // the stick has been back in the middle.
        g_stick_jump.jump_held    = false;
        g_stick_jump.jump_armed   = false;
        g_stick_jump.crouch_armed = false;
        g_stick_jump.crouch_until = {};
        // (fix209, the review) B and Y's shoulder jobs likewise: no LB tap running on, and a B held as its RB through the menu gives nothing more.
        g_face_shoulders.lb_until    = {};
        if (g_face_shoulders.b_rb) {
            g_face_shoulders.b_cut = true;
        }
        // (fix212) A B grenade in your hand is dropped as the mod's menu opens (the game would throw it as its button goes).
        HandActions::SetButtonGrenade(false, g_face_shoulders.b_rb, g_face_shoulders.serial);
        // (fix215) A power press held into the mod's menu: done (no retry meanwhile); no crouch tap running on.
        if (g_face_shoulders.p_on) {
            g_face_shoulders.p_cut = true;
        }
        HandActions::RequestButtonPower(g_face_shoulders.power_serial, false);
        g_face_shoulders.crouch_until = {};
        return;
    }

    // (fix215) The buttons in play (above): each action's input now, from the buttons set to it (two buttons on one action: either), and
    // each letter's own job where its button's press is not a binding's (menus, and everything outside play, as before). A button set to
    // Shift makes the shift above and nothing here. (The review) Each press keeps the job it began with until let go: judged as it goes down
    // (bound now: its binding's action, else its letter's), a binding changed mid-press not followed; a binding's press never becomes its
    // letter (a B held as the grenade into a menu gives no back there), and a letter's press never becomes a binding's. The actions stop with
    // their place (held_act is the press's, act the press's in its place now); the grenade, the power and the scanner read held_act, so
    // their own rules end a press whose place ended (the grenade dropped, not thrown).
    struct FacePress {
        bool was[4]{ false, false, false, false };
        int  act[4]{ -1, -1, -1, -1 };             // the action this press began with (-1: its letter's)
        bool cut[4]{ false, false, false, false }; // (the review) its place ended meanwhile: no action from it again until let go
        int  shift_y_logs{ 0 };                   // (fix219)
    };
    static FacePress fp{};
    bool b_taken_by_shift = false; // (the review) B's grenade press taken by the shift as it began (dropped, not thrown)
    bool held_act[GameFlow::kActCount]{}; // the presses' own (also those whose place ended: the grenade's rules see them, and drop it)
    bool act_now[GameFlow::kActCount]{};  // ...and only those still in their place (cut ones never come back mid-press)
    {
        const bool face_in[4]{ touch_a, touch_b, touch_x, touch_y };
        for (int i = 0; i < 4; ++i) {
            if (face_in[i] && !fp.was[i]) {
                fp.act[i] = bound(i) ? bind[i] : -1;
                fp.cut[i] = false;
                // (fix219) Y pressed while a button set to Shift is held (the left trigger by default; in play, also with the hand scanner up,
                // as the shift is): an LB tap (the hand scanner on or off, as a button set to the hand scanner; in place of fix218's power),
                // whatever Y is set to; for the whole press (also once the shift is let go), and Y's own job not sent for it. A Y pressed before
                // the shift keeps its own job. Not the X + Y chord's shift (Y is part of it), nor Y itself the Shift.
                if (i == GameFlow::kBtnY && button_shift && !shift_src[GameFlow::kBtnY] && bind[GameFlow::kBtnY] != GameFlow::kActShift) {
                    fp.act[i] = GameFlow::kActScanner;
                    if (fp.shift_y_logs < 20) {
                        ++fp.shift_y_logs;
                        spdlog::info("[Buttons] (fix219) the shift + Y: an LB tap (the hand scanner {}; Y's own job not sent)",
                            bind_scanner ? "closed" : "on or off");
                    }
                }
            }
            if (!face_in[i]) {
                if (i == GameFlow::kBtnB && fp.was[i] && g_shift.b_taken && fp.act[i] == GameFlow::kActGrenade) {
                    b_taken_by_shift = true;
                }
                fp.act[i] = -1;
                fp.cut[i] = false;
            }
            fp.was[i] = face_in[i];
            if (fp.act[i] >= 0 && !applies(fp.act[i])) {
                fp.cut[i] = true;
            }
            if (face_in[i] && fp.act[i] >= 0) {
                held_act[fp.act[i]] = true;
                if (!fp.cut[i]) {
                    act_now[fp.act[i]] = true;
                }
            }
        }
        for (int g = 0; g < 2; ++g) {
            if (tb.mine[g] && tb.act[g] >= 0) {
                held_act[tb.act[g]] = true; // (the review: a trigger's grenade whose place ended is still held: dropped, not thrown)
                if (!tb.cut[g]) {
                    act_now[tb.act[g]] = true;
                }
            }
        }
    }
    bool act[GameFlow::kActCount]{};
    for (int a = 0; a < GameFlow::kActCount; ++a) {
        act[a] = act_now[a] && applies(a);
    }
    const bool letter_a  = fp.act[GameFlow::kBtnA] < 0 && face_a; // (the letters' own jobs: bindings only as printed, so face_ = touch_ then)
    const bool letter_b  = fp.act[GameFlow::kBtnB] < 0 && face_b;
    const bool letter_x  = fp.act[GameFlow::kBtnX] < 0 && face_x;
    const bool letter_y  = fp.act[GameFlow::kBtnY] < 0 && face_y;
    const bool use_in    = letter_a || act[GameFlow::kActUse];
    const bool reload_in = letter_x || act[GameFlow::kActReload];
    // (A trigger set to something else: its pull is that, not a shot; the right trigger set to Fire is as before.)
    const bool right_trigger_bound = tb.mine[1];

    // (fix179) The game's A (use: take, open, talk) held back while a hand holds you on a wall (Climbing), a press begun then until it is
    // let go. (fix194: this comment called A jump before; Starfield's jump is Y, which is not held back here.) (fix215: Use, from the
    // buttons set to it in play.)
    {
        static bool a_held_back = false;
        if (Climbing::Active() && use_in) {
            a_held_back = true;
        } else if (!use_in) {
            a_held_back = false;
        }
        if (use_in && !a_held_back) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_A;
        }
    }

    // (fix209, fix215) The shoulder-button actions and the others in play, from the buttons set to them (act, above): Grenade (readied in
    // your hand by HandActions, thrown with your swing as it is let go; fix212), Power (cast by HandActions as the palm push; fix211/212),
    // Hand scanner (an LB tap, as the left thumbrest's: on or off; with the scanner up it closes it), Jump (the game's Y held), Crouch (a tap
    // of the game's B). The letters not bound now (menus...) send their own B and Y, as before. Each press keeps the job it began with until
    // let go (a grenade held as a menu opens gives no back there; its RB just ends). The LB and RB go in with the others' after the menu
    // pointer's filter (below), never together in play.
    bool b_rb_now = false;    // the game's RB from a grenade press now (only one HandActions refused: fix209's RB)
    bool b_power_now = false; // (fix211) the game's LB + RB from a power press now (HandActions sends it: PressPower)
    bool y_lb_now = false;    // the game's LB from a hand scanner press now (its tap)
    {
        auto&      fs          = g_face_shoulders;
        const bool remap_place = bind_place; // (fix215: where the bindings apply; the scanner apart, below)
        const bool scanner     = bind_scanner;
        // (The review) The press's own, not cut off at its place: their rules below end it as its place ends (the grenade dropped).
        const bool grenade_in  = held_act[GameFlow::kActGrenade];
        const bool power_in    = held_act[GameFlow::kActPower];
        const bool scanner_in  = held_act[GameFlow::kActScanner];
        const bool jump_in     = act[GameFlow::kActJump];
        const bool crouch_in   = act[GameFlow::kActCrouch];
        // (The review) A press begun in such a place, or within kAfterMenu of one closing (the thumbrests' guard's own places: a menu, a
        // conversation, build mode, the hand scanner, the mod's menu; as last looked at), or while climbing: nothing until let go.
        const auto& g           = g_shoulders;
        const bool  after_place = g.menu_was || (g.menu_closed_at != Shoulders::Clock::time_point{} && now - g.menu_closed_at < kAfterMenu);
        // The grenade.
        if (grenade_in && !fs.b_was) {
            fs.b_rb      = remap_place && !scanner;
            fs.shift_cut = false; // (a new press)
            // (fix212) A grenade press while a grenade is in your hand (the shoulder gesture's): nothing until let go. (The review: one made
            // while the last one is still being thrown waits in HandActions instead, and is taken then if still held.)
            const bool still_owned = fs.b_rb && HandActions::GrenadeInHand();
            // (fix215, the review) Nor while a power's LB + RB is being sent (its RB would be left over).
            fs.b_cut = fs.b_rb && (after_place || Climbing::Active() || still_owned || HandActions::PressPower());
            ++fs.serial; // (fix212) each press its own number, for HandActions' answer
            if (fs.b_rb && fs.logs < 20) {
                ++fs.logs;
                spdlog::info("[Buttons] (fix209) the grenade in play: {}",
                    !fs.b_cut            ? "(fix212) readied in your hand by HandActions (or RB held while held, if refused)"
                    : Climbing::Active() ? "nothing while climbing (until let go)"
                    : after_place        ? "nothing just after a menu closed (until let go)"
                                         : "(fix212) nothing: a grenade is in your hand (until let go)");
            }
        }
        // (fix215, the review) B held as the grenade and taken by the shift as it began: dropped, not thrown (told as a cut until the shift
        // lets B go, or a new grenade press).
        if (b_taken_by_shift && fs.b_rb) {
            fs.shift_cut = true;
        }
        if (!g_shift.b_taken) {
            fs.shift_cut = false;
        }
        if (!grenade_in) {
            fs.b_rb  = false;
            fs.b_cut = false;
        }
        fs.b_was = grenade_in;
        // (The review) Its place ended while held (a menu opened...): this press is done, no RB again (a second grenade) until let go.
        if (fs.b_rb && !(remap_place && !scanner)) {
            fs.b_cut = true;
        }
        // (fix212) HandActions readies it in your hand (its copy shown with no weapon in your hands) and holds RB itself (PressGrenade) until
        // the button is let go, then throws it with your hand's swing; told each poll. Only a press it refused (a melee weapon to throw in that
        // hand, something held in it, no grenade equipped...) is fix209's RB held while the button is.
        const bool b_grenade = fs.b_rb && !fs.b_cut && remap_place && !scanner;
        HandActions::SetButtonGrenade(b_grenade, (fs.b_rb && fs.b_cut) || fs.shift_cut, fs.serial);
        b_rb_now = b_grenade && HandActions::ButtonGrenadeAnswer(fs.serial) == 0;
        // The power (fix211): once a press however long it is held; only with neither LB nor RB in the last report (never mixed with a
        // scanner tap, a grenade's RB, the thumbrests'); the after-menu guard and the climbing cut as the grenade's. (fix212) Cast by
        // HandActions as the palm push (LB + RB for 200 ms, its guards; aimed along your hand with no weapon out, else as the game aims); a
        // press refused for its cooldown or a grenade is tried again for 400 ms while held.
        if (power_in && !fs.p_was) {
            fs.p_on  = remap_place && !scanner;
            fs.p_cut = fs.p_on && (after_place || Climbing::Active() || g.lb_in_last || g.rb_in_last);
            if (fs.p_on && !fs.p_cut) {
                ++fs.power_serial;
            }
            if (fs.p_on && fs.logs < 20) {
                ++fs.logs;
                spdlog::info("[Buttons] (fix211) your power in play: {}",
                    !fs.p_cut            ? "asked of HandActions (cast as the palm push)"
                    : Climbing::Active() ? "nothing while climbing (until let go)"
                    : after_place        ? "nothing just after a menu closed (until let go)"
                                         : "no power: LB or RB is already held (until let go)");
            }
        }
        if (!power_in) {
            fs.p_on  = false;
            fs.p_cut = false;
        }
        fs.p_was = power_in;
        if (fs.p_on && !(remap_place && !scanner)) {
            fs.p_cut = true;
        }
        HandActions::RequestButtonPower(fs.power_serial, fs.p_on && !fs.p_cut && power_in && remap_place && !scanner);
        b_power_now = HandActions::PressPower() && fs.p_on;
        // The hand scanner: an LB tap as its press begins (also with the scanner up: it closes it); the tap ends with its place.
        if (!remap_place) {
            fs.lb_until = {};
        }
        if (scanner_in && !fs.y_was) {
            fs.y_lb = remap_place;
            if (fs.y_lb) {
                fs.lb_until = now + kThumbTap;
                if (fs.logs < 20) {
                    ++fs.logs;
                    spdlog::info("[Buttons] (fix209) the hand scanner in play: an LB tap{}", scanner ? ", closing it" : "");
                }
            }
        }
        if (!scanner_in) {
            fs.y_lb = false;
        }
        fs.y_was = scanner_in;
        if (HandActions::PressPower()) {
            fs.lb_until = {}; // (fix211) no scanner tap during a power (its LB would outlast the power's)
        }
        y_lb_now = now < fs.lb_until && remap_place;
        // (fix215) Crouch: a tap of the game's B as its press begins (sneak on or off), as the right stick's.
        if (crouch_in && !fs.crouch_was && remap_place && !scanner) {
            fs.crouch_until = now + kShiftTap;
        }
        fs.crouch_was        = crouch_in;
        const bool crouch_tap = now < fs.crouch_until && remap_place && !scanner;
        // The game's B: its letter where B is not bound (menus, the scanner's back...), or Crouch's tap. The game's Y: its letter, or Jump
        // (held: the boost pack keeps going).
        if (letter_b || crouch_tap) { // (fix194: Touch B as printed, Touch X in the old layout)
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_B;
        }
        if (letter_y || jump_in) { // (fix194: Touch Y as printed, Touch B in the old layout)
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_Y;
        }
    }

    // (fix179) The reload button (the game's X; fix194: Touch X as printed, Touch Y in the old layout) held with only the left hand's weapon
    // out (your own put away): the game would take it as "draw your weapons" (with the right melee weapon put away and the left one out, the
    // button held should sheath the left one). Such a press (judged as it starts, in play) is held back from the game: held 0.35 s, the left
    // one is put away alone; let go sooner, it reaches the game as a tap then (60 ms).
    // (The review: its state is g_y_hold, reset while the mod's menu is drawn, above.)
    // (fix215, the review) A reload press whose place ended (still held, no longer the action: a menu opened...) gives no tap of X there.
    if (held_act[GameFlow::kActReload] && !reload_in) {
        g_y_hold.done = true;
    }
    {
        auto&      y     = g_y_hold;
        const auto y_now = std::chrono::steady_clock::now();
        if (reload_in && !y.was_down) {
            y.held_back = !GameFlow::isShowingMenu() && !GameFlow::isInDialogue() && !GameFlow::isWorkshopShown() && !GameFlow::isPilotingShip() &&
                          GameFlow::isInFirstPerson() && LeftWeapon::OnlyLeftOut();
            y.since = y_now;
            y.done  = false;
        }
        bool send = reload_in;
        if (y.held_back) {
            if (reload_in) {
                send = false;
                if (!y.done && y_now - y.since >= std::chrono::milliseconds(350)) {
                    y.done = true;
                    LeftWeapon::PutAwayAlone();
                }
            } else {
                if (!y.done) {
                    y.tap_until = y_now + std::chrono::milliseconds(60);
                }
                y.held_back = false;
            }
        }
        y.was_down = reload_in;
        if (send || y_now < y.tap_until) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_X;
        }
    }

    // (fix157) Two quick presses of the reload button (fix194: Touch X as printed, Touch Y in the old layout): the left hand's weapon put
    // away, or drawn again (the left hand's melee weapon sheathed with two quick presses, both sheathed with the button held as before).
    // The presses still reach the game (X: a tap reloads; held, the game puts your weapons away, the left one with them).
    {
        static bool was_down = false;
        static auto first_at = std::chrono::steady_clock::time_point{};
        const bool  pressed  = reload_in && !was_down;
        was_down             = reload_in;
        if (pressed && !GameFlow::isShowingMenu() && !GameFlow::isWorkshopShown()) { // (fix175: nor in build mode, where it is X: delete)
            if (first_at != std::chrono::steady_clock::time_point{} && now - first_at < std::chrono::milliseconds(400)) {
                LeftWeapon::ToggleSheathed();
                first_at = {};
            } else {
                first_at = now;
            }
        }
    }


    // (fix198) The left grip holding the gun in both hands (body::GunHeldWithBothHands: squeezed at the gun's support grip): the grip is the
    // gun's, so its combos stand down while it is held (the eye mode below, the flat screen, the system button's back, the alternative
    // layout's LB/RB and D-pad); a squeeze begun with the left hand already drawn on the gun counts so from its start (the body decides a
    // frame after this poll), until let go.
    bool gun_grip = false;
    {
        static bool left_grip_was  = false;
        static bool gun_grip_latch = false;
        const bool  left_grip_now  = is_action_active(m_action_grip, left_joystick);
        if (left_grip_now && !left_grip_was && body::IsSupportHandOnGun()) {
            gun_grip_latch = true;
        }
        if (!left_grip_now) {
            gun_grip_latch = false;
        }
        left_grip_was = left_grip_now;
        gun_grip      = left_grip_now && (gun_grip_latch || body::GunHeldWithBothHands());
    }

    // Mono / stereo: with the left grip already held, click the right stick.
    // That click does not also melee (held, or as the short press a quick click is sent as), until the next click.
    // A short buzz in both hands.
    // (fix173) Whatever the left hand holds: the click was skipped while the left hand counted as holding something (HandGrab::HeldCurl), and
    // since fix170 a hand also counts while it holds an object on its own or as the second hand on one, so the switch often did nothing.
    // The left grip held and then a click of the right stick is a deliberate combo.
    bool mono_click = false;
    {
        static bool right_click_was_down = false;
        static bool mono_press           = false;
        const bool  clicked              = is_right_joystick_click_down && !right_click_was_down;
        right_click_was_down             = is_right_joystick_click_down;
        if (clicked) {
            mono_press = false;
        }
        if (clicked && !is_left_joystick_click_down && is_action_active(m_action_grip, left_joystick) && !gun_grip) {
            // (Stereo, mono, AER in turn: a short buzz for mono, a long one for AER, a medium one back to stereo. fix196: with AER out of the
            // button, the default ("Include AER in the eye-mode button" off), a press from mono goes back to stereo: the long buzz means that;
            // from AER chosen in the menu, the medium one.)
            const float buzz = m_mono->value() ? 0.25f : (m_aer->value() ? 0.15f : 0.08f);
            toggle_mono();
            trigger_haptic_vibration(0.0f, buzz, 0.0f, 0.5f, left_joystick);
            trigger_haptic_vibration(0.0f, buzz, 0.0f, 0.5f, right_joystick);
            mono_press = true;
        }
        mono_click = mono_press;
    }

    {
        if (send_stick_click[0]) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_LEFT_THUMB;
        }

        // Melee: the right stick click, or a hard swing with the weapon out (impact melee). (Not while your thrown melee weapon
        // is away from your hand.)
        if (((send_stick_click[1] && !mono_click) || ImpactMelee::WantsPress()) && !MeleeThrow::Away(false)) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
        }
    }


    // (A trigger that is the menu pointer's is not pulled for the game.)
    const bool left_trigger_pointing = (pointer_triggers & (wants_swap ? 2 : 1)) != 0;
    const bool right_trigger_pointing = (pointer_triggers & (wants_swap ? 1 : 2)) != 0;
    // (fix208) Nor a trigger the shift has (its LB / RB, above): withheld until let go. (The game's left trigger is the right controller's
    // with Swap Controller Inputs.)
    const bool left_trigger_shift = g_shift.trig_withheld[wants_swap ? 1 : 0];
    const bool right_trigger_shift = g_shift.trig_withheld[wants_swap ? 0 : 1];
    const bool left_trigger_raw = is_action_active(m_action_trigger, left_joystick) && !left_trigger_pointing && !left_trigger_shift;
    const bool right_trigger_raw = is_action_active(m_action_trigger, right_joystick) && !right_trigger_pointing && !right_trigger_shift;
    const bool left_grip_raw = is_action_active(m_action_grip, left_joystick);
    const bool right_grip_raw = is_action_active(m_action_grip, right_joystick);
    // (fix171) The favorites wheel (a Spell Wheel VR-style wheel in place of the game's): the left grip held, then the left
    // trigger squeezed, the left stick in the middle, opens it in front of the left hand. While it is open its triggers and grips are its own (no
    // shot, aim, grab, LB, RB or D-pad for the game); its opening pull is held back from the game until let go (it never draws the left weapon,
    // FavoritesWheel); a trigger still held as it closes likewise, and LB/RB from the thumbrests until the thumb leaves them.
    const auto wheel_stick = get_joystick_axis(m_left_joystick); // (the stick the d-pad combo reads)
    // (fix179) A grip holding you on a wall (Climbing) is not the wheel's: its trigger pulled meanwhile opens nothing (you would drop).
    const bool left_grip_climbs = Climbing::HoldsGrip(true);
    const bool right_grip_climbs = Climbing::HoldsGrip(false);
    const auto wheel = FavoritesWheel::Poll(FavoritesWheel::Input{ left_grip_raw && !left_grip_climbs, left_trigger_raw, right_grip_raw && !right_grip_climbs,
        right_trigger_raw, wheel_stick.x, wheel_stick.y, is_action_active_any_joystick(m_action_thumbrest_touch_left),
        is_action_active_any_joystick(m_action_thumbrest_touch_right) });
    const auto is_left_trigger_down = left_trigger_raw && !wheel.left_trigger;
    const auto is_right_trigger_down = right_trigger_raw && !wheel.right_trigger;
    const auto is_left_grip_down = left_grip_raw && !wheel.open;
    const auto is_right_grip_down = right_grip_raw && !wheel.open;

    // (fix158) The left trigger draws the left hand's weapon when it is put away (if it is
    // equipped): a fresh pull, not with the left grip (the d-pad), at the temple (the flashlight), on a menu or the favorites wheel; and the
    // reload button held is noted (your weapons drawn with it held draw both; fix194: Touch X as printed, Touch Y in the old layout).
    {
        static bool left_trigger_was = false;
        const bool  fresh            = is_left_trigger_down && !left_trigger_was;
        left_trigger_was             = is_left_trigger_down;
        if (fresh && !is_left_grip_down && !TempleGestures::HoldsTrigger(true) && !GameFlow::isShowingMenu() && !GameFlow::isFavoritesShown() &&
            !GameFlow::isInDialogue() && !GameFlow::isPilotingShip() && // (not in a conversation or the pilot's seat either; the review)
            !GameFlow::isWorkshopShown() && // (fix175: nor in build mode, where the left trigger is LT: rotate)
            !Climbing::Active()) {          // (fix179: nor while a hand holds you on a wall: a weapon drawn would drop you)
            LeftWeapon::LeftTriggerPulled();
        }
        // (fix179, the review) A reload-button press held back from the game (only the left weapon out, above) is no hold for it.
        LeftWeapon::NoteYHeld(reload_in && !g_y_hold.held_back); // (fix215: the reload action, from the buttons set to it in play)
    }



    // The flat screen on or off: the left grip held with the left stick clicked, or F12.
    // (fix189, the review) The left grip is held for many of the mod's own things now (an object in the hand, the second hand on one, the
    // gravity gloves' aim, a grip still deciding what to grab, a person held, a wall climbed, LB in the scanner, the left weapon's throw), and
    // the left stick's click is the game's sprint: sprinting with something held switched the headset's picture off. The combo counts only
    // while the left grip is none of those (the same test that keeps the left grip's D-pad from the game, below, and the climb's). F12: see
    // FlatScreenKey (looked at above, before the idle test).
    {
        const bool left_grip_busy = HandGrab::SuppressLeftGripDpad() || HandGrab::HoldingWith(true) || Physical::HoldingPerson(true) ||
                                    left_grip_climbs || Climbing::Active() || HandActions::GripIsShoulder(true) || MeleeThrow::Available(true) ||
                                    MeleeThrow::Away(true) || gun_grip; // (fix198: sprinting with the gun in both hands)
        if (is_left_joystick_click_down && is_left_grip_down && !left_grip_busy) {
            ToggleFlatScreen("the left grip held with the left stick clicked");
        }
    }

    const auto system_button_down = is_action_active_any_joystick(m_action_system_button);
    if(system_button_down) {
        if(is_left_grip_down && !gun_grip) { // (fix198: the gun's grip is no back modifier)
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_BACK;
            pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_START;
        } else {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_START;
            pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_BACK;
        }

    } else {
        pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_START;
        pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_BACK;
    }
    // (fix205) The Steam Frame's View button: the game's View (Back) by itself, as on a gamepad (first / third person; the star map's
    // missions). (Its Menu button is the menu button above: Start.)
    if (is_action_active_any_joystick(m_action_back_button)) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_BACK;
        pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_START;
    }
    // (fix208) No third person from the controllers: the game's View (Back) switches first and third person in play, so it is sent only in
    // a menu (its own jobs there: the star map's missions...) and in build mode (its view), from any route (left grip + the menu or system
    // button, the Steam Frame's View button). Only a press begun there, and only while still there: a Back held as the menu closes ends with
    // it. A menu counts while a full-screen menu is drawn (not the moments one is counted as shown after closing). In play the left grip +
    // menu button then sends nothing (neither View nor Start). Logged once.
    {
        static bool back_was = false, back_ok = false, back_logged = false;
        const bool  back_now = (pXinputGamepad->wButtons & XINPUT_GAMEPAD_BACK) != 0;
        const bool  place    = (GameFlow::isShowingMenu() && GameFlow::isFullscreenMenuDrawnWithin(100)) || GameFlow::isWorkshopShown(100);
        if (back_now && !back_was) {
            back_ok = place;
        }
        if (!back_now) {
            back_ok = false;
        }
        back_was = back_now;
        if (back_now && !(back_ok && place)) {
            pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_BACK;
            if (!back_logged) {
                back_logged = true;
                spdlog::info("[Buttons] (fix208) the game's View (Back) kept from play (it switches to third person there): sent only in menus and "
                             "build mode");
            }
        }
    }
    // (fix208) The shift (above): Touch A taps Start.
    if (shift_start_tap) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_START;
        pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_BACK;
    }

    // (fix173) The hand scanner and the star map (its planet view too): the grips are LB and RB there (setting ScannerGrips: the left
    // and right grips work as LB and RB in the scanner and on the planet map; in the scanner LB closes it and RB opens the surface map, in a
    // planet's view LB shows its resources and RB its surface map). A fresh squeeze taps its button (kGripTap, below, after the menu pointer's
    // filter, which keeps shoulder buttons from the game while you point); a grip squeezed there is that button's until let go
    // (HandActions::GripIsShoulder: no aim, grab, gloves' pull, throw, power push or grenade with it).
    // (fix175) Build mode too: LB and RB are its categories (the right grip's LT aim means nothing there; its LT is the left trigger's, below).
    const bool grip_shoulders = HandActions::GripsAreShoulders();

    // The right grip aims, except while it grabs (hand grab, weapon put away).
    // (fix173: nor while it is RB, in the scanner and the star map, and until it is let go after.)
    // (fix175, the review: never in build mode, ScannerGrips off or the alternative layout too: its LT rotates there.)
    // (fix179: nor while it holds you on a wall: Climbing.)
    if (is_right_grip_down && !HandGrab::SuppressRightGripTrigger() && !grip_shoulders && !HandActions::GripIsShoulder(false) &&
        !(GameFlow::isWorkshopShown() && !GameFlow::isShowingMenu()) && !right_grip_climbs) {
        pXinputGamepad->bLeftTrigger = 255;
    }

    // (fix175) Build mode: the left trigger is LT for the game (rotate left; the right trigger is RT, rotate right), as the game's own build
    // controls are (a helper's research: the exe's Workshop control map, eip.gg's outpost controls). In play the left trigger is the mod's
    // (the left weapon, the favorites wheel, a temple) and LT is the right grip's; in build mode the right grip is RB. Only a pull begun with
    // the left grip let go (the grip with the trigger is the D-pad's combo there: its list and variants), until it is let go, and not while
    // the left grip is held.
    {
        static bool build_lt       = false;
        static bool build_lt_was   = false;
        const bool  building       = GameFlow::isWorkshopShown(150) && !GameFlow::isShowingMenu();
        const bool  fresh          = is_left_trigger_down && !build_lt_was;
        build_lt_was               = is_left_trigger_down;
        if (!is_left_trigger_down || !building) {
            build_lt = false;
        } else if (fresh && !left_grip_raw) {
            build_lt = true;
        }
        if (build_lt && !left_grip_raw) {
            pXinputGamepad->bLeftTrigger = 255;
        }
    }

    // (fix157) The favorites menu (the quick-select wheel, drawn in the HUD layer): a fresh pull of a trigger chooses the selected favorite
    // as A does (the right trigger for the right weapon and the left trigger for the left weapon): A sent for a moment, only while
    // the menu is drawn (never into play: A is use there; fix194: this said A jumps), and the trigger noted for LeftWeapon (a melee
    // weapon chosen with the left one goes to the left hand). That trigger is kept from the game until it is let go (else it would fire
    // what was just equipped as the menu closes); a pull while the left stick is pushed (moving through the menu with the d-pad) does not
    // choose.
    static bool fav_held[2]{ false, false };
    {
        static bool fav_was[2]{ false, false };
        static bool fav_a_was = false;
        static auto fav_a_until = std::chrono::steady_clock::time_point{};
        static auto fav_last    = std::chrono::steady_clock::time_point{};
        static bool fav_deferred = false; // (a left pull with the grip held: chosen as it is let go, if the stick stayed still)
        static bool fav_moved    = false;
        // (fix208, the review) A left trigger the shift has: no choice deferred from it (its let-go would choose).
        if (left_trigger_shift) {
            fav_deferred = false;
        }
        // (Only while the menu is drawn now: a pull in its last moments, closing, is play's; the review.)
        const bool  favorites   = GameFlow::isFavoritesDrawnNow();
        const auto  stick       = get_joystick_axis(m_left_joystick);
        const bool  pushed      = std::abs(stick.x) > 0.5f || std::abs(stick.y) > 0.5f;
        const bool  pulled[2]{ is_left_trigger_down, is_right_trigger_down };
        const auto  choose = [&](int h, bool hold) {
            fav_held[h] = hold;
            fav_a_until = now + std::chrono::milliseconds(80);
            fav_last    = now;
            LeftWeapon::NoteFavoritesPress(h == 0);
        };
        for (int h = 0; h < 2; ++h) {
            const bool fresh    = pulled[h] && !fav_was[h];
            const bool released = !pulled[h] && fav_was[h];
            fav_was[h]          = pulled[h];
            if (!pulled[h]) {
                fav_held[h] = false;
            }
            const bool may = favorites && now - fav_last > std::chrono::milliseconds(300);
            // (The left grip held (the default layout): the left trigger with it moves through the wheel with the stick (the d-pad); so
            // such a pull chooses as it is let go, and only if the stick stayed still meanwhile. The review.)
            if (h == 0 && fresh && is_left_grip_down && !GameFlow::gStore.internalSettings.alternativeJoyLayout) {
                fav_deferred = favorites;
                fav_moved    = pushed;
                continue;
            }
            if (h == 0 && fav_deferred) {
                fav_moved = fav_moved || pushed;
                if (released) {
                    fav_deferred = false;
                    if (may && !fav_moved) {
                        choose(0, false);
                    }
                }
                continue;
            }
            if (fresh && may && !(h == 0 && pushed)) {
                choose(h, true);
            }
        }
        // (The game's own A there: the right hand's. fix194: the button that sends the game's A.)
        if (face_a && !fav_a_was && GameFlow::isFavoritesShown()) {
            LeftWeapon::NoteFavoritesPress(false);
        }
        fav_a_was = face_a;
        if (now < fav_a_until && GameFlow::isFavoritesDrawnNow()) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_A;
        }
    }

    // (Not while a weapon is in the right grip: its trigger equips that weapon (HandGrab); then not until this trigger is let go.)
    static bool right_trigger_held_back = false;
    // (Nor while your thrown melee weapon is away: the trigger guides it.)
    // (Nor while it is at your right temple: the scanner's gesture, TempleGestures.)
    // (fix157: nor the pull that chose a favorite.)
    // (fix179: nor while a hand holds you on a wall, Climbing: with your weapon put away it would draw it, and you would drop.)
    if (HandGrab::SuppressRightTrigger() || MeleeThrow::BlocksRightTrigger() || TempleGestures::HoldsTrigger(false) || fav_held[1] ||
        Climbing::Active()) {
        right_trigger_held_back = true;
    } else if (!is_right_trigger_down) {
        right_trigger_held_back = false;
    }
    // (fix159) Not with a melee weapon out in your right hand (no right trigger melee while a melee weapon is out: your
    // swings strike, impact melee; put away, the trigger still draws it, and after a throw it guides it, MeleeThrow).
    // (In menus as always, and only with impact melee on: without it the trigger is your only melee; the review.)
    // (fix175: nor in build mode, where the right trigger is RT: rotate.)
    const bool melee_trigger_off = GameFlow::gStore.internalSettings.impactMelee && !GameFlow::isShowingMenu() && !GameFlow::isWorkshopShown() &&
                                   HandGrab::MeleeWeaponOut() != 0;
    // (fix215) Not a right trigger set to something else in play (its pull is that); Fire from the buttons set to it (as the trigger's,
    // not with a melee weapon out in your right hand).
    if (is_right_trigger_down && !right_trigger_held_back && !melee_trigger_off && !right_trigger_bound) {
        pXinputGamepad->bRightTrigger = 255;
    }
    // (The review) With the right trigger's own hold-backs: not while a hand holds you on a wall or a thrown weapon is guided, a press begun
    // then until it is let go.
    static bool fire_back = false;
    if (act[GameFlow::kActFire] && (Climbing::Active() || MeleeThrow::BlocksRightTrigger())) {
        fire_back = true;
    } else if (!act[GameFlow::kActFire]) {
        fire_back = false;
    }
    if (act[GameFlow::kActFire] && !melee_trigger_off && !HandGrab::SuppressRightTrigger() && !fire_back) {
        pXinputGamepad->bRightTrigger = 255;
    }
    // The trigger that equipped a picked-up weapon, still held once the weapon is out: it fires (a fresh press for the game).
    // (Only while the trigger is still down, as the game would fire; not the alternative layout's left grip + trigger, which is RB.)
    if (HandGrab::FireOverride() == 1 && is_right_trigger_down &&
        !(is_left_grip_down && !gun_grip && GameFlow::gStore.internalSettings.alternativeJoyLayout)) {
        pXinputGamepad->bRightTrigger = 255;
    }
    // A picked-up weapon put in the bag with no weapon before it: put away (reload held); one just equipped: drawn (reload tapped).
    if (HandGrab::PressHolster() || HandGrab::PressReload()) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_X;
    }

    // (fix205) The thumbrests are LB and RB only with "Thumbrests as LB/RB" on (off by default): off, a touch counts as no touch here (no LB
    // tap, no RB hold), and an LB or RB they were sending ends at once. The Steam Frame's bumpers are bound to the same
    // actions (real presses, its shoulder buttons): with its controllers they stay LB and RB whatever the setting. Turned on with a thumb
    // already resting (in Settings > VR, a menu), that touch is no fresh one: nothing until the thumb leaves and touches again (a resting right
    // thumb would have switched the menu's tab, or readied a grenade in play). The favorites wheel still reads the touches as before.
    // (fix205, the review) The Steam Frame's bumpers are buttons, not resting thumbs: below they are not held back with the left grip
    // squeezed (a thumb rests on its thumbrest as the hand holds something; a bumper is pressed on purpose), nor taken for a thumb coming
    // back as a menu closes, and they stay LB and RB in the alternative layout too.
    // (fix207) The Valve Index controllers' trackpad presses likewise (vrcore gives each one as its hand's thumbrest action, the Index having
    // no thumbrests): buttons, whatever the setting, as the Frame's bumpers. "frame_now" below means either.
    const bool frame_now            = is_openxr_loaded() && (m_openxr->frame_controllers_now.load() || m_openxr->index_pads_now.load());
    const bool thumbrests_shoulders = GameFlow::gStore.internalSettings.thumbrestsAsShoulders || frame_now;
    const bool raw_rest_right       = is_action_active_any_joystick(m_action_thumbrest_touch_right);
    const bool raw_rest_left        = is_action_active_any_joystick(m_action_thumbrest_touch_left);
    {
        static bool thumbrests_were = thumbrests_shoulders;
        if (thumbrests_shoulders != thumbrests_were) {
            auto& s = g_shoulders;
            if (thumbrests_shoulders) {
                s.lb_touch_was = raw_rest_left;
                s.rb_touch_was = raw_rest_right;
                s.rb_cut       = raw_rest_right;
                if (raw_rest_right) {
                    s.rb_touched_at = now;
                }
                if (raw_rest_left) {
                    s.lb_touched_at = now;
                }
            } else {
                s.lb_pending = s.lb_on = s.lb_menu = false;
                s.rb_pending = s.rb_on = s.rb_menu = false;
            }
            static int thumbrest_logs = 0; // (fix207: at most 20 lines, the controllers being looked at each sync now)
            if (thumbrest_logs < 20) {
                ++thumbrest_logs;
                spdlog::info("[Buttons] (fix205) the thumbrests {} (a thumb resting now: left {}, right {}){}",
                    thumbrests_shoulders ? "are LB and RB now" : "send nothing now", raw_rest_left, raw_rest_right,
                    frame_now ? " (fix207: the Steam Frame's bumpers or the Index trackpads' presses: buttons)" : "");
            }
            thumbrests_were = thumbrests_shoulders;
        }
    }
    const auto thumbrest_touch_right_down = thumbrests_shoulders && raw_rest_right;
    const auto thumbrest_touch_left_down  = thumbrests_shoulders && raw_rest_left;


    // (A grenade taken from behind the shoulder has the grenade button to itself until the game has thrown it.)
    const bool grenade_button_owned = HandActions::OwnsGrenadeButton();
    auto&      sh                   = g_shoulders;
    // (fix194) When the last menu closed (looked at each poll, whatever the layout). A thumb that pressed the button closing a menu comes back
    // to its rest a moment later: with the face buttons as printed back is Touch B, under the right thumb, and that fresh touch in play was
    // RB, a grenade readied (thrown as the thumb lifts); in the old layout back is Touch X, under the left thumb, and its LB tap toggled the
    // scanner. So a touch that starts within kAfterMenu of a menu closing is no press, on either side and in both layouts, until the thumb
    // leaves its rest and touches again (below). A thumb resting through the menu's end is not new: fix192's rules for it stand.
    // (The review) "A menu" is any place the face buttons close: a menu, a conversation, build mode, the hand scanner (and the mod's own menu,
    // above); and a menu still counted as shown while no full-screen menu has been drawn for 100 ms (nor a conversation) is closing: a touch
    // then is the same thumb coming back. The menu is read once a poll (in_menu below is this one).
    const bool menu_now = GameFlow::isShowingMenu();
    {
        const bool place_now = menu_now || GameFlow::isDialogueDrawnNow() || GameFlow::isWorkshopShown(kPlaceDrawnMs) ||
                               GameFlow::isScannerDrawnWithin(kPlaceDrawnMs);
        if (sh.menu_was && !place_now) {
            sh.menu_closed_at = now;
            sh.late_logged    = false;
        }
        sh.menu_was = place_now;
    }
    const bool closed_once     = sh.menu_closed_at != Shoulders::Clock::time_point{};
    const auto since_close_ms  = std::chrono::duration_cast<std::chrono::milliseconds>(now - sh.menu_closed_at).count();
    const bool just_after_menu = !sh.menu_was && closed_once && now - sh.menu_closed_at < kAfterMenu;
    const bool menu_closing    = menu_now && !GameFlow::isFullscreenMenuDrawnWithin(100) && !GameFlow::isDialogueDrawnNow();
    const bool touch_guard     = just_after_menu || menu_closing;
    if (GameFlow::gStore.internalSettings.alternativeJoyLayout) {
        // (The alternative layout: the left grip with a trigger is LB or RB, as before; the thumbrests are not shoulder buttons. fix205: the
        // Steam Frame's bumpers still are, below.)
        if (!frame_now) {
            sh.lb_touch_was = sh.rb_touch_was = false;
            sh.lb_pending = sh.lb_on = sh.lb_menu = sh.rb_pending = sh.rb_on = sh.rb_cut = sh.rb_menu = false;
            sh.lb_after_menu = false; // (fix194)
        }
        // (fix198: not the gun's grip, held in both hands: the right trigger fires then.)
        if (is_left_grip_down && !gun_grip && is_right_trigger_down && !right_trigger_held_back) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
            pXinputGamepad->bRightTrigger = 0;
        }
        if (is_left_grip_down && !gun_grip && is_left_trigger_down && !fav_held[0] && !TempleGestures::HoldsTrigger(true)) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_LEFT_SHOULDER;
        }
    }
    if (!GameFlow::gStore.internalSettings.alternativeJoyLayout || frame_now) { // (fix205: the Frame's bumpers in either layout)
        // (fix173) The thumbrests' LB and RB, never both at once outside menus (Shoulders, above; in a menu they are its tabs, no power: each
        // as it comes, the review). The other button "out" means: not sent by the other thumbrest now, not in the last reports handed over
        // for kShoulderGap, no grip's tap of it running.
        const bool in_menu  = menu_now; // (fix194, the review: read once, above)
        // (fix203) Character creation, its tabs on the grips: no thumbrest LB or RB there. It switches tabs as the button is let go, so a resting
        // right thumb's held RB switched tabs as it lifted (to press A), as the pointer's filter or the stick's navigation took it away, or
        // twice with a grip's tap (the review).
        const bool chargen_tabs = grip_shoulders && GameFlow::isChargenShown();
        const bool rb_clear = in_menu || (!sh.rb_on && now - sh.rb_sent >= kShoulderGap && now >= sh.grip_until[1]);
        // The left thumbrest: LB tapped as the thumb touches it (fix158: not with the left grip squeezed: the thumb rests there as you hold or
        // throw the left weapon, and LB opened the scanner: the scanner was opening with the left grip; fix171: nor while the favorites
        // wheel is open, nor until the thumb leaves after). A tap of kThumbTap whatever the thumb does meanwhile (a brief touch still a press
        // the game sees whole); a touch that could not be sent is done until the thumb leaves and touches again (before, the grip let go with
        // the thumb resting sent LB, held: the scanner, or over 0.4 s the flashlight).
        {
            const bool touch = thumbrest_touch_left_down;
            const bool fresh = touch && !sh.lb_touch_was;
            sh.lb_touch_was  = touch;
            if (touch) {
                sh.lb_touched_at = now;
            }
            // (fix194) A touch begun just after a menu closed (above) gives no LB, nor does any touch until the thumb has been off its rest
            // kThumbLeft (a sensor dropout of a poll or two is not a new touch).
            if (fresh && touch_guard && !frame_now) { // (fix205: not the Frame's bumper, a press)
                if (!sh.lb_after_menu && sh.after_menu_logs < 20) {
                    ++sh.after_menu_logs;
                    spdlog::info("[Buttons] (fix194) the left thumb came back to its rest {}: no LB (the scanner) until it leaves the rest and "
                                 "touches again",
                        menu_closing ? std::string{ "as a menu closed" } : fmt::format("{} ms after a menu closed", since_close_ms));
                }
                sh.lb_after_menu = true;
            } else if (!touch && now - sh.lb_touched_at >= kThumbLeft) {
                sh.lb_after_menu = false;
            }
            // (fix175, the review: not in build mode: LB is its category there, the grips give it; a thumb resting there changed categories.)
            // (fix198) The gun's grip, held in both hands, counts as the grip here too: the thumb rests on the thumbrest as the hand holds the
            // gun, as it did holding the left weapon (fix158), and its touch would open the scanner while aiming.
            const bool may   = (frame_now || !is_left_grip_down) && !wheel.left_shoulder && !(GameFlow::isWorkshopShown() && !in_menu) && !chargen_tabs; // (fix203)
            if (fresh) {
                sh.lb_pending    = may && !sh.lb_after_menu;
                sh.lb_pending_at = now;
                sh.lb_on         = false;
            }
            if (!may || (sh.lb_pending && !touch)) { // (waiting, the thumb gone: no press)
                sh.lb_pending = false;
                sh.lb_on      = false;
            }
            if (sh.lb_pending && now - sh.lb_pending_at > kWaitAtMost) {
                sh.lb_pending = false;
                if (sh.wait_logs < 20) {
                    ++sh.wait_logs;
                    spdlog::info("[Buttons] (fix173) the left thumbrest's LB waited a second for RB to be let go: dropped (LB and RB together are your power)");
                }
            }
            if (sh.lb_pending && rb_clear) {
                sh.lb_pending = false;
                sh.lb_on      = true;
                sh.lb_until   = now + kThumbTap;
            }
            if (sh.lb_on && now >= sh.lb_until) {
                sh.lb_on = false; // (the thumb still resting: no more LB until it leaves and touches again)
            }
            // (fix192, the review) A tap begun or running while a menu was shown (there LB is its tab before) ends as the menu does: the rest of
            // it never reaches play, where LB is the scanner. (No more LB from this touch, as after any tap.)
            if (!sh.lb_on) {
                sh.lb_menu = false;
            } else if (in_menu) {
                sh.lb_menu = true;
            } else if (sh.lb_menu) {
                sh.lb_menu = false;
                sh.lb_on   = false;
                if (sh.lb_cut_logs < 20) {
                    ++sh.lb_cut_logs;
                    spdlog::info("[Buttons] (fix192) the menu closed during the left thumbrest's LB tap: the rest of it not carried into play (the scanner)");
                }
            }
            if (sh.lb_on) {
                pXinputGamepad->wButtons |= XINPUT_GAMEPAD_LEFT_SHOULDER;
            }
        }
        // The right thumbrest: RB held while the thumb rests. Not in the hand scanner (its surface map), nor while a grenade has the button,
        // nor while the favorites wheel is open (fix171): taken away so, not back until the thumb leaves (back with the thumb still resting, it
        // was a fresh press of RB: the surface map as the scanner opened, another grenade readied).
        {
            const bool touch = thumbrest_touch_right_down;
            const bool fresh = touch && !sh.rb_touch_was;
            sh.rb_touch_was  = touch;
            if (touch) {
                sh.rb_touched_at = now;
            }
            if (!touch) {
                sh.rb_pending = sh.rb_on = false;
                // (fix192, the review) A cut ends only once the thumb has been off its rest kThumbLeft: the sensor missing the touch for a poll or
                // two is no new touch (it would have been a fresh RB in play: a grenade).
                if (now - sh.rb_touched_at >= kThumbLeft) {
                    sh.rb_cut = false;
                }
            } else {
                // (fix194) A touch begun just after a menu closed (above): taken away as the scanner's is, no RB until the thumb has been off
                // its rest kThumbLeft and touches again.
                if (fresh && touch_guard && !frame_now) { // (fix205: not the Frame's bumper, a press)
                    if (!sh.rb_cut && sh.after_menu_logs < 20) {
                        ++sh.after_menu_logs;
                        spdlog::info("[Buttons] (fix194) the right thumb came back to its rest {}: no RB (a grenade readied) until it leaves the "
                                     "rest and touches again",
                            menu_closing ? std::string{ "as a menu closed" } : fmt::format("{} ms after a menu closed", since_close_ms));
                    }
                    sh.rb_cut = true;
                } else if (fresh && !sh.menu_was && closed_once && !sh.late_logged && since_close_ms < 1500 && sh.late_logs < 20) {
                    // (The review, for tuning kAfterMenu) The first fresh touch after the window, within 1.5 s of the close: it is RB as usual.
                    sh.late_logged = true;
                    ++sh.late_logs;
                    spdlog::info("[Buttons] (fix194) the right thumb touched its rest {} ms after a menu closed (after the guard's {} ms): RB as usual",
                        since_close_ms, kAfterMenu.count());
                }
                if (GameFlow::isScannerOpen() && !sh.rb_cut && sh.scanner_logs < 20) {
                    ++sh.scanner_logs;
                    spdlog::info("[Buttons] (fix173) the right thumbrest touched in the hand scanner: no RB (its surface map) until the thumb leaves it");
                }
                if (GameFlow::isScannerOpen() || grenade_button_owned || wheel.right_shoulder || (GameFlow::isWorkshopShown() && !in_menu) ||
                    chargen_tabs) { // (fix175: nor in build mode; fix203: nor in character creation, its tabs on the grips)
                    sh.rb_cut = true;
                }
                if (sh.rb_cut) {
                    sh.rb_pending = sh.rb_on = false;
                } else if (fresh) {
                    sh.rb_pending    = true;
                    sh.rb_pending_at = now;
                }
                if (sh.rb_pending && now - sh.rb_pending_at > kWaitAtMost) {
                    sh.rb_pending = false;
                    sh.rb_cut     = true;
                    if (sh.wait_logs < 20) {
                        ++sh.wait_logs;
                        spdlog::info("[Buttons] (fix173) the right thumbrest's RB waited a second for LB to be let go: dropped until the thumb leaves");
                    }
                }
                // (LB out: not from the left thumbrest now, not in the last reports for kRbAfterLb, no left grip's tap. Longer than the other
                // way: an LB tap may be opening the scanner, shown some 0.2 s later in a test's log; RB right after it is its surface map.)
                if (sh.rb_pending && (in_menu || (!sh.lb_on && now - sh.lb_sent >= kRbAfterLb && now >= sh.grip_until[0]))) {
                    sh.rb_pending = false;
                    sh.rb_on      = true;
                }
            }
            // (fix192) An RB that began or was held while a menu was shown (there it is the menu's next tab) ends as the menu does: on the first
            // poll with no menu shown it is taken away as the scanner's is, not back until the thumb leaves its rest. Kept on, the game got it in
            // play as a fresh press (the menu pointer's filter had kept it from the game until the panel went): with a grenade equipped it
            // readied one, thrown as the thumb left (a grenade equipped from a menu released one by itself on unpausing; the
            // right thumb rests there as the right trigger equips, and the left hand closes the menu: the old layout's back, Touch X; fix194: as
            // printed back is Touch B, and the right thumb's touch as it comes back from it is the guard's above). Taken here, before the menu
            // pointer's filter, so this very report has no RB. A touch made in play is RB as before (fix194: but not one begun just after a menu
            // closed).
            if (!sh.rb_on) {
                sh.rb_menu = false;
            } else if (in_menu) {
                sh.rb_menu = true;
            } else if (sh.rb_menu) {
                sh.rb_menu = false;
                sh.rb_on   = false;
                sh.rb_cut  = true;
                if (sh.menu_cut_logs < 20) {
                    ++sh.menu_cut_logs;
                    spdlog::info("[Buttons] (fix192) the menu closed with the right thumb on its rest: its RB (the menu's) not carried into play, no RB "
                                 "until the thumb leaves the rest (in play it would have been a fresh press: the grenade readied, thrown as the thumb left)");
                }
            }
            if (sh.rb_on) {
                pXinputGamepad->wButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
            }
        }
    }

    // Hand actions: a grenade taken from behind the shoulder holds the grenade button (RB) until it is thrown; a power pushed
    // out presses both shoulder buttons together (the game's power).
    if (grenade_button_owned) {
        // Nothing else presses RB, nor LB (the left thumbrest: with the grenade's RB the game would take LB + RB for a power).
        pXinputGamepad->wButtons &= ~(XINPUT_GAMEPAD_RIGHT_SHOULDER | XINPUT_GAMEPAD_LEFT_SHOULDER);
    }
    // (fix171: none of these hand gestures' buttons while the favorites wheel is open: its hands move over it.)
    if (HandActions::PressGrenade() && !wheel.open) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
    }
    // A trigger at a temple: LB held (the flashlight) or tapped (the scanner), TempleGestures. Alone: RB let go meanwhile (LB and
    // RB together are the game's power: the right thumbrest's RB, fix132's review); not while a grenade has the buttons.
    if (TempleGestures::PressLeftShoulder() && !grenade_button_owned && !HandActions::PressGrenade() && !wheel.open) {
        pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_RIGHT_SHOULDER;
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_LEFT_SHOULDER;
    }
    if (HandActions::PressPower() && !wheel.open) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER;
    }
    // (fix173) The right thumbrest's RB taken away just above (a temple's LB, a grenade's hold): not back until the thumb leaves its rest.
    if (sh.rb_on && (pXinputGamepad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) == 0) {
        sh.rb_on  = false;
        sh.rb_cut = true;
    }

    // (fix171) In play while the favorites wheel can be used (and while it is open), no D-pad at all: the game's favorites menu opens only
    // from it (the inventory's own "favorite" still opens it to assign a slot, and there its D-pad works as before).
    const auto is_dpad_up_down = is_action_active_any_joystick(m_action_dpad_up) && !wheel.dpad;

    if (is_dpad_up_down) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
    }

    const auto is_dpad_right_down = is_action_active_any_joystick(m_action_dpad_right) && !wheel.dpad;

    if (is_dpad_right_down) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
    }

    const auto is_dpad_down_down = is_action_active_any_joystick(m_action_dpad_down) && !wheel.dpad;

    if (is_dpad_down_down) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
    }

    const auto is_dpad_left_down = is_action_active_any_joystick(m_action_dpad_left) && !wheel.dpad;

    if (is_dpad_left_down) {
        pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
    }

    // (fix208) The shift's D-pad (the right controller's stick while X + Y are held): in menus and in play, also while the favorites wheel
    // can be used (a chord made on purpose; the left grip + left trigger + left stick combo keeps the wheel's rule above).
    if (shift_dpad != 0 && !wheel.open) { // (the review: not while the favorites wheel is open, its slots being the D-pad's there)
        pXinputGamepad->wButtons |= shift_dpad;
    }

    // (fix208) The right controller's stick while it is the shift's D-pad: nothing from it for the game (no turning, no walking with Swap
    // Controller Inputs, no scrolling where you point) until it is back in the middle.
    const auto no_stick = decltype(get_joystick_axis(m_right_joystick)){};
    const auto left_joystick_axis = shift_stick_taken && wants_swap ? no_stick : get_joystick_axis(left_joystick);
    const auto right_joystick_axis = shift_stick_taken && !wants_swap ? no_stick : get_joystick_axis(right_joystick);

    const auto true_left_joystick_axis = get_joystick_axis(m_left_joystick);
    const auto true_right_joystick_axis = shift_stick_taken ? no_stick : get_joystick_axis(m_right_joystick);

    pXinputGamepad->sThumbLX = (int16_t)std::clamp<float>(((float)pXinputGamepad->sThumbLX + left_joystick_axis.x * 32767.0f), -32767.0f, 32767.0f);
    pXinputGamepad->sThumbLY = (int16_t)std::clamp<float>(((float)pXinputGamepad->sThumbLY + left_joystick_axis.y * 32767.0f), -32767.0f, 32767.0f);

    pXinputGamepad->sThumbRX = (int16_t)std::clamp<float>(((float)pXinputGamepad->sThumbRX + right_joystick_axis.x * 32767.0f), -32767.0f, 32767.0f);
    pXinputGamepad->sThumbRY = (int16_t)std::clamp<float>(((float)pXinputGamepad->sThumbRY + right_joystick_axis.y * 32767.0f), -32767.0f, 32767.0f);

    // Touching the thumbrest allows us to use the thumbstick as a dpad.  Additional options are for controllers without capacitives/games that rely solely on DPad
    // (Not while the left grip reaches for or holds an object: the left stick keeps walking. fix143: nor on a ladder: the grips climb it.)
    const bool on_ladder = GameFlow::isOnLadder();
    // (fix156) The left grip and the left trigger held together (the favorites opened by holding the left grip and
    // trigger while using the left stick, not by the grip alone): the grip alone keeps the stick walking (it throws the left hand's weapon, and
    // the hand grab's squeeze). The alternative layout keeps the grip alone (its grip and trigger together are LB).
    const bool alternative_layout = GameFlow::gStore.internalSettings.alternativeJoyLayout;
    // (Not while the left hand's weapon is thrown: its trigger guides it and its grip calls it back; nor, in the alternative layout, the
    // grip alone while a left weapon is held: that grip throws it. The review.)
    const bool dpad_combo = is_left_grip_down && !gun_grip && !MeleeThrow::Away(true) && // (fix198: not the gun's grip, held in both hands)
                            (alternative_layout ? !LeftWeapon::Held() : is_left_trigger_down && !fav_held[0]);
    // (fix166) While the favorites wheel is open the left stick alone moves through its slots (its D-pad), as the combo does, and does not walk
    // (the left stick is needed to move through every menu screen; the wheel's slots are the D-pad's: a helper's research).
    const bool favorites_open = GameFlow::isFavoritesDrawnNow(); // (drawn now: not the 0.3 s after it closes, when the stick walks again; the review)
    // (fix171) The combo's D-pad not in play while the favorites wheel can be used there (its gesture opens the wheel instead; the stick walks).
    // (fix175) The left grip taken as LB (the star map, build mode, the scanner: HandActions::GripIsShoulder) leaves the hand grab, which then
    // counted it as another action's grip and kept the combo's D-pad from the game (SuppressLeftGripDpad); it grabs nothing there: the combo
    // stays (the star map's pan, build mode's list and variants).
    const bool combo_dpad_now = ((dpad_combo && !wheel.dpad) || favorites_open) && (!HandGrab::SuppressLeftGripDpad() || HandActions::GripIsShoulder(true)) && !on_ladder;
    // (fix208, the review) With Swap Controller Inputs that D-pad is read from the turning stick (the left controller's): its pushes then
    // neither snap-turn you nor jump or crouch (below).
    const bool turn_stick_dpad = wants_swap && combo_dpad_now;

    // Turning with the right stick, on foot in first person: snap in fixed steps, or smooth at a set
    // speed. Menus, the pilot's seat and third person keep the stick as it is.
    {
        const auto& turn = GameFlow::gStore.internalSettings;
        const bool on_foot = GameFlow::isInFirstPerson() && !GameFlow::isShowingMenu() && !GameFlow::isPilotingShip() &&
                             !GameFlow::isImmovable() && !GameFlow::isControlledByAI() && !ModSettings::showFlatScreenDisplay() && !GameFlow::isOnLadder();
        // (fix173) In a conversation (smooth turning there too): the right stick's left and right turn the room
        // ourselves, smoothly at the smooth turn's speed (120 degrees a second at full speed, SmoothTurnSpeed), whatever the turn mode, as the
        // ladder's view does (GameFlow::pendingDialogueYaw, the camera hook). Through the game it did nothing: the camera hook holds the game's
        // own heading changes back in a conversation (fix163, so the menu pointer's mouse does not shake the view), and while a hand points at
        // the conversation the menu pointer keeps both sticks from the game. Read from the stick itself, so pointing does not stop it; only a
        // push mostly sideways (up and down scroll the answers while you point: MenuPointer). The game gets no left and right meanwhile.
        // (Only with the room's turn held by the camera hook, PawnControl; else as on foot.)
        const bool dialogue_turn = on_foot && turn.dialogueTurn && turn.pawnControl && GameFlow::isInDialogue();
        static std::chrono::steady_clock::time_point dialogue_turn_at{};
        static bool snap_armed = true; // (a snap turn: the stick must come back before the next one)
        if (dialogue_turn) {
            const float dt = dialogue_turn_at == std::chrono::steady_clock::time_point{}
                                 ? 0.0f
                                 : std::clamp(std::chrono::duration<float>(now - dialogue_turn_at).count(), 0.0f, 0.1f);
            dialogue_turn_at = now;
            const float x    = right_joystick_axis.x;
            if (std::abs(x) > 0.15f && std::abs(x) > std::abs(right_joystick_axis.y)) {
                GameFlow::pendingDialogueYaw.fetch_add(glm::radians(120.0f) * std::clamp(turn.smoothTurnSpeed, 0.1f, 1.0f) * x * dt);
            }
            pXinputGamepad->sThumbRX = 0;
            snap_armed               = false; // (the stick still pushed as the conversation ends makes no snap: it must come back first)
        } else {
            dialogue_turn_at = {};
        }
        if (dialogue_turn) {
            // (Turned above.)
        } else if (on_foot && turn.turnMode == 0) {
            constexpr float kSnapTrigger = 0.7f;  // stick pushed this far turns once
            constexpr float kSnapRearm   = 0.3f;  // and must come back this far before the next turn
            static std::chrono::steady_clock::time_point last_snap{};

            const float x = right_joystick_axis.x;
            if (std::abs(x) < kSnapRearm) {
                snap_armed = true;
            } else if (snap_armed && std::abs(x) >= kSnapTrigger && now - last_snap >= std::chrono::milliseconds(200) &&
                       !turn_stick_dpad) { // (fix208, the review: not the D-pad combo's push, with Swap Controller Inputs)
                snap_armed = false;
                last_snap = now;
                GameFlow::pendingSnapYaw.fetch_add(glm::radians(std::clamp(turn.snapTurnDegrees, 5.0f, 180.0f)) * (x > 0.0f ? 1.0f : -1.0f));
            }
            pXinputGamepad->sThumbRX = 0;
        } else if (on_foot) {
            const float speed = std::clamp(turn.smoothTurnSpeed, 0.1f, 1.0f);
            pXinputGamepad->sThumbRX = (int16_t)std::clamp<float>((float)pXinputGamepad->sThumbRX * speed, -32767.0f, 32767.0f);
        }
        // (fix150) On a ladder with the view at the body's head: the stick turns the view (the room's turn, held by LadderClimb), snap or
        // smooth as on foot. It went to the game's third-person camera before, whose turn the ladder's view does not use: it did nothing
        // (whichever way you looked while climbing, the view stayed stuck that way).
        if (LadderClimb::HeadWanted() && !GameFlow::isShowingMenu() && !ModSettings::showFlatScreenDisplay()) {
            const float x = right_joystick_axis.x;
            if (turn.turnMode == 0) {
                static bool ladder_armed = true;
                static std::chrono::steady_clock::time_point ladder_last{};
                if (std::abs(x) < 0.3f) {
                    ladder_armed = true;
                } else if (ladder_armed && std::abs(x) >= 0.7f && now - ladder_last >= std::chrono::milliseconds(200)) {
                    ladder_armed = false;
                    ladder_last = now;
                    GameFlow::pendingLadderYaw.fetch_add(glm::radians(std::clamp(turn.snapTurnDegrees, 5.0f, 180.0f)) * (x > 0.0f ? 1.0f : -1.0f));
                }
            } else {
                // (Smooth: 120 degrees a second at full speed, the stick's push past a little.)
                static std::chrono::steady_clock::time_point ladder_smooth_at{};
                const float dt = ladder_smooth_at == std::chrono::steady_clock::time_point{}
                                     ? 0.0f
                                     : std::clamp(std::chrono::duration<float>(now - ladder_smooth_at).count(), 0.0f, 0.1f);
                ladder_smooth_at = now;
                if (std::abs(x) > 0.15f) {
                    GameFlow::pendingLadderYaw.fetch_add(glm::radians(120.0f) * std::clamp(turn.smoothTurnSpeed, 0.1f, 1.0f) * x * dt);
                }
            }
            pXinputGamepad->sThumbRX = 0;
        }
    }


    // (fix208) Jump and crouch on the right stick (the turning stick: the right controller's, the left one's with Swap Controller Inputs), on
    // foot in play: pushed up, the game's Y (jump; held as long as the push, so a boost pack that is held keeps going), pushed down, a tap of
    // the game's B (sneak: one switch for each push). Only with "Level view" on, as there the stick's up and down look nowhere (with it off they
    // tilt your view, as before). A push counts when it is mostly up or down (past 0.7, sideways less than 0.5: a turn's push is sideways); the
    // jump ends below 0.4, and the next push needs the stick back in the middle first (the review: both ways under 0.4, so a push swung round
    // to the side and back is no new one). Not in menus, conversations, build mode, the hand scanner or the favorites, in the pilot's seat or
    // any seat, on a ladder, in third person, on the flat screen, while the game holds you still, nor from the shift's D-pad or (with Swap
    // Controller Inputs) the left grip's D-pad combo, which read this stick then. (Climbing: allowed, as Y and B are there.) The face buttons'
    // Y and B work as before. Its state is g_stick_jump, reset while the mod's menu is drawn.
    {
        auto&       sj    = g_stick_jump;
        const auto& st    = GameFlow::gStore.internalSettings;
        const bool  place = st.levelView && GameFlow::isInFirstPerson() && !GameFlow::isShowingMenu() && !GameFlow::isInDialogue() &&
                           !GameFlow::isWorkshopShown() && !GameFlow::isScannerOpen() && !GameFlow::isFavoritesShown() && !wheel.open &&
                           !GameFlow::isPilotingShip() && !LeftWeapon::PlayerSeated() && !GameFlow::isOnLadder() && !LadderClimb::HeadWanted() &&
                           !GameFlow::isImmovable() && !GameFlow::isControlledByAI() && !ModSettings::showFlatScreenDisplay() && !shift_stick_taken &&
                           !turn_stick_dpad;
        const float x        = right_joystick_axis.x;
        const float y        = right_joystick_axis.y;
        const bool  centered = std::max(std::abs(x), std::abs(y)) < 0.4f;
        if (!place) {
            sj.jump_held    = false;
            sj.jump_armed   = centered; // (a push held as play comes back counts only after the stick is back)
            sj.crouch_armed = centered;
        } else {
            if (sj.jump_held && y < 0.4f) {
                sj.jump_held = false;
            }
            if (centered) {
                sj.jump_armed   = true;
                sj.crouch_armed = true;
            } else if (sj.jump_armed && y > 0.7f && std::abs(x) < 0.5f) {
                sj.jump_armed = false;
                sj.jump_held  = true;
                if (sj.logs < 20) {
                    ++sj.logs;
                    spdlog::info("[Buttons] (fix208) the right stick pushed up: jump (the game's Y, held while pushed)");
                }
            } else if (sj.crouch_armed && y < -0.7f && std::abs(x) < 0.5f) {
                sj.crouch_armed = false;
                sj.crouch_until = now + kShiftTap;
                if (sj.logs < 20) {
                    ++sj.logs;
                    spdlog::info("[Buttons] (fix208) the right stick pushed down: crouch (a tap of the game's B)");
                }
            }
        }
        if (sj.jump_held) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_Y;
        }
        if (place && now < sj.crouch_until) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_B;
        }
    }

    if (combo_dpad_now) { // (fix208: worked out above the turning, which it stops with Swap Controller Inputs)

        float ty{0.0f};
        float tx{0.0f};
        //SHORT ThumbY{0};
        //SHORT ThumbX{0};
        // If someone is accidentally touching both thumbrests while also moving a joystick, this will default to left joystick.

        ty = true_left_joystick_axis.y; // ? wants_swap
        tx = true_left_joystick_axis.x;

        if (ty >= 0.5f) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
        }

        if (ty <= -0.5f) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
        }

        if (tx >= 0.5f) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
        }

        if (tx <= -0.5f) {
            pXinputGamepad->wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
        }

        if (wants_swap) {
            pXinputGamepad->sThumbRY = 0;
            pXinputGamepad->sThumbRX = 0;
        } else {
            pXinputGamepad->sThumbLY = 0;
            pXinputGamepad->sThumbLX = 0;
        }
    }

    // (fix143) Climbing a ladder with the hands: a squeezed grip pulled down is the stick pushed up for the game (the climb reads the
    // left stick past half way), pushed up the stick back; the stick itself still climbs when the hands do not.
    if (on_ladder) {
        if (const int climb = LadderClimb::StickY(); climb != 0) {
            pXinputGamepad->sThumbLY = climb > 0 ? 32767 : -32767;
        }
    }

    // (fix179) Holding on to a wall with a hand (Climbing): the hands move you, the game's walking stick does nothing meanwhile (its air
    // control would push you off where the hands hold you).
    if (Climbing::Active()) {
        pXinputGamepad->sThumbLX = 0;
        pXinputGamepad->sThumbLY = 0;
    }

    // (fix173) The grips' taps in the hand scanner and the star map (grip_shoulders, above): a fresh squeeze of the left grip taps LB, of the
    // right grip RB, kGripTap each, put in the report after the menu pointer's filter below so the star map gets them while you point. Never
    // both at once: a tap waits while the other button is in the report or was in the last ones (kShoulderGap), at most a second. A squeeze
    // with the mode off (in play) is no tap, and a tap under way ends whole after the mode ends (the left grip's LB closes the scanner).
    // Each squeeze told to HandActions (its grip is that button's until let go), and to the menu pointer before its filter (as a face button:
    // the game goes to gamepad mode while it is held, so no mode key meanwhile; the review).
    constexpr WORD kLane[2]{ XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER };
    {
        const bool grips[2]{ left_grip_raw, right_grip_raw };
        for (int h = 0; h < 2; ++h) {
            const bool fresh = grips[h] && !sh.grip_was[h];
            sh.grip_was[h]   = grips[h];
            if (fresh && grip_shoulders) {
                sh.grip_queued[h]    = true;
                sh.grip_queued_at[h] = now;
                HandActions::NoteGripTap(h == 0);
                if (h == 0) {
                    sh.left_waits = HandActions::LeftGripWaits(); // (fix175)
                }
            }
            if (!grip_shoulders) {
                sh.grip_queued[h] = false;
            }
            if (sh.grip_queued[h] && now - sh.grip_queued_at[h] > kWaitAtMost) {
                sh.grip_queued[h] = false;
                if (sh.wait_logs < 20) {
                    ++sh.wait_logs;
                    spdlog::info("[Buttons] (fix173) the {} grip's {} waited a second for the other to be let go: dropped", h == 0 ? "left" : "right",
                        h == 0 ? "LB" : "RB");
                }
            }
        }
        // (fix175) The left grip's LB in the star map and build mode waits kLeftGripWait from the squeeze: the left trigger, the menu button or a
        // stick click joining it meanwhile (or already held) makes it one of the left grip's combos (the trigger and the stick: the D-pad, the
        // star map's pan and build mode's list and variants; the menu button: View, the star map's missions and build mode's view; the right
        // stick's click: the eyes' mode switch; the left's: the flat screen), and no LB goes to the game. Before (fix173's trade-off), each
        // combo tapped LB first: the planet's resources view, a change of build category. The right grip's RB stays at once, and the scanner's
        // LB too (it closes the scanner; no combo means anything there).
        if (sh.grip_queued[0] && sh.left_waits) {
            const bool  trigger = is_action_active(m_action_trigger, left_joystick) && !left_trigger_shift; // (pointing with it or not; fix208: not the shift's)
            const char* joined  = trigger ? "the left trigger" : system_button_down ? "the menu button"
                                : is_left_joystick_click_down || is_right_joystick_click_down ? "a stick click" : nullptr;
            if (joined != nullptr) {
                sh.grip_queued[0] = false;
                if (sh.combo_logs < 40) {
                    ++sh.combo_logs;
                    spdlog::info("[Buttons] (fix175) the left grip in the {}: {} joined it within {} ms: a combo, no LB", HandActions::GripsPlace(), joined,
                        std::chrono::duration_cast<std::chrono::milliseconds>(now - sh.grip_queued_at[0]).count());
                }
            }
        }
        if (sh.grip_queued[0] || sh.grip_queued[1] || now < sh.grip_until[0] || now < sh.grip_until[1]) {
            MenuPointer::HoldModeKey();
        }
    }

    // While the menu pointer is in use: no sticks, triggers or shoulder buttons for the game (they would switch it to gamepad mode,
    // which hides its menu cursor); a stick's up and down scrolls instead.
    // (fix208) The shift's LB and RB (its triggers) are added after the filter, below: as the grips' taps, no mode key meanwhile.
    const bool shift_shoulders = (shift_lb || shift_rb) && !grenade_button_owned && !wheel.open;
    if (shift_shoulders) {
        MenuPointer::HoldModeKey();
    } else if (shift_lb || shift_rb) {
        // (The review) Skipped (a grenade owns RB, or the favorites wheel is open): done, not sent later without a fresh pull.
        g_shift.rb_by[0] = g_shift.rb_by[1] = false;
        g_shift.lb_until = {};
    }
    const bool rb_before_filter = (pXinputGamepad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0; // (fix192)
    const bool lb_before_filter = (pXinputGamepad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0;  // (fix192, the review)
    MenuPointer::FilterGamepad(pXinputGamepad, true_left_joystick_axis.y, true_right_joystick_axis.y);
    // (fix192) The right thumbrest's RB kept from the game by that filter (you point at a menu, or the left stick navigates it): that touch is
    // done, taken away as the scanner's is, not back until the thumb leaves its rest and touches again. Before, it reached the game later with
    // the thumb still resting: the menu's next tab once the hand had been still 2 s, or the grenade as a fresh press in play once the panel
    // went. A touch made while you do not point still reaches the menu (its next tab) as before.
    // (The review: only while a menu or a conversation is shown. The filter runs on a moment after they go (the pointer's last 150 ms): a
    // touch made in play then is play's RB, as before; one carried from the menu is taken away as the menu closes, above.)
    const bool pointer_place = GameFlow::isShowingMenu() || GameFlow::isDialogueDrawnNow();
    if (pointer_place && sh.rb_on && rb_before_filter && (pXinputGamepad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) == 0) {
        sh.rb_on   = false;
        sh.rb_cut  = true;
        sh.rb_menu = false;
        if (sh.filter_cut_logs < 20) {
            ++sh.filter_cut_logs;
            spdlog::info("[Buttons] (fix192) the right thumbrest's RB kept from the game by the menu pointer: this touch gives no RB later (not until "
                         "the thumb leaves its rest and touches again)");
        }
    }
    // (fix192, the review) The left thumbrest's LB tap likewise: kept from the game by the filter, it ends there (the rest of it would have
    // reached the game once the filter stopped: in play a fresh LB, the scanner). A tap made while you do not point is the menu's as before.
    if (pointer_place && sh.lb_on && lb_before_filter && (pXinputGamepad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) == 0) {
        sh.lb_on   = false;
        sh.lb_menu = false;
        if (sh.lb_cut_logs < 20) {
            ++sh.lb_cut_logs;
            spdlog::info("[Buttons] (fix192) the left thumbrest's LB tap kept from the game by the menu pointer: ended there (none of it later)");
        }
    }
    // (fix147, fix169) The menus that move sideways only on the D-pad or LB and RB: the left stick's left and right make those moves.
    MenuPointer::StickSideways(pXinputGamepad, true_left_joystick_axis.x);
    // (fix175) The star map: the right stick's up and down zoom there whether you point or not (pointing: the mouse wheel, above; else RT/LT).
    MenuPointer::StarMapZoom(pXinputGamepad);
    // (fix208) The shift's triggers: LB tapped, RB held, after the pointer's filter (in a menu they are its tabs, also while you point). The
    // rule at the end keeps them from being handed over together in play.
    if (shift_shoulders) {
        WORD add = static_cast<WORD>((shift_lb ? XINPUT_GAMEPAD_LEFT_SHOULDER : 0) | (shift_rb ? XINPUT_GAMEPAD_RIGHT_SHOULDER : 0));
        // (The review) Both at once in play (the alternative layout lets them through the rule at the end): only the one already in the last
        // report (LB if both are new), never the game's power.
        if (shift_lb && shift_rb && !GameFlow::isShowingMenu()) {
            add &= static_cast<WORD>(~((sh.rb_in_last && !sh.lb_in_last) ? XINPUT_GAMEPAD_LEFT_SHOULDER : XINPUT_GAMEPAD_RIGHT_SHOULDER));
        }
        pXinputGamepad->wButtons |= add;
    }
    // (fix209) B's RB (the grenade) and Y's LB tap (the hand scanner) in play (above): not while a grenade from the shoulder owns RB or the
    // favorites wheel is open. Never making LB and RB together with any other lane's (the thumbrests, the Index pads, the Frame bumpers, the
    // shift's triggers, the temples', in any layout): then only the one already in the last report (LB if both are new) is kept.
    if ((b_rb_now || y_lb_now) && !grenade_button_owned && !wheel.open) {
        constexpr WORD kBothShoulders = XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER;
        WORD add = static_cast<WORD>((y_lb_now ? XINPUT_GAMEPAD_LEFT_SHOULDER : 0) | (b_rb_now ? XINPUT_GAMEPAD_RIGHT_SHOULDER : 0));
        if (((pXinputGamepad->wButtons | add) & kBothShoulders) == kBothShoulders && !HandActions::PressPower()) {
            const WORD keep = (sh.rb_in_last && !sh.lb_in_last) ? XINPUT_GAMEPAD_RIGHT_SHOULDER : XINPUT_GAMEPAD_LEFT_SHOULDER;
            add &= static_cast<WORD>(~(kBothShoulders & ~keep));
            if ((pXinputGamepad->wButtons & ~keep & kBothShoulders) != 0) {
                add = 0; // (the other one is already there from another lane: this one waits)
            }
            if (y_lb_now && (add & XINPUT_GAMEPAD_LEFT_SHOULDER) == 0 && !g_face_shoulders.drop_logged) {
                g_face_shoulders.drop_logged = true;
                spdlog::info("[Buttons] (fix209) Y's LB (the scanner) dropped: RB was held (LB and RB together would be your power); logged once");
            }
        }
        pXinputGamepad->wButtons |= add;
    }

    {
        // (A squeeze is meant; a thumb resting on the right thumbrest often is not: its RB, reaching the star map while you neither point nor
        // move the stick, gives way to the left grip's LB, not back until the thumb leaves its rest. In the scanner it is never sent.)
        if (sh.grip_queued[0] && sh.rb_on) {
            sh.rb_on  = false;
            sh.rb_cut = true;
            pXinputGamepad->wButtons &= ~XINPUT_GAMEPAD_RIGHT_SHOULDER;
        }
        // (fix192, the review) The right grip's RB tap only while its place is drawn now: a menu shown (the star map is one), the scanner or build
        // mode drawn within kPlaceDrawnMs. The grips stay LB and RB 150 ms after the place was last drawn, longer than a tap (90 ms): a tap begun
        // or running then reached play, where RB is the grenade. (A tap waiting then starts if the place is drawn again; else it is dropped as
        // the mode ends, as before.)
        const bool rb_place_drawn = GameFlow::isShowingMenu() || GameFlow::isScannerDrawnWithin(kPlaceDrawnMs) || GameFlow::isWorkshopShown(kPlaceDrawnMs);
        for (int h = 0; h < 2; ++h) {
            const auto lane_free = [&](int b) {
                return (pXinputGamepad->wButtons & kLane[b]) == 0 && now - (b == 0 ? sh.lb_sent : sh.rb_sent) >= kShoulderGap && now >= sh.grip_until[b];
            };
            // (fix175: the left grip's LB in the star map and build mode only once kLeftGripWait has passed with no combo, above.)
            const bool waiting = (h == 0 && sh.left_waits && now - sh.grip_queued_at[0] < kLeftGripWait) || (h == 1 && !rb_place_drawn);
            if (sh.grip_queued[h] && !waiting && lane_free(h) && lane_free(1 - h)) {
                sh.grip_queued[h] = false;
                sh.grip_until[h]  = now + kGripTap;
                if (sh.tap_logs < 40) {
                    ++sh.tap_logs;
                    spdlog::info("[Buttons] (fix173) the {} grip squeezed in the {}: {} tapped{}", h == 0 ? "left" : "right", HandActions::GripsPlace(),
                        h == 0 ? "LB" : "RB", h == 0 && sh.left_waits ? " ((fix175) after 0.15 s, no combo joined it)" : "");
                }
            }
            // (fix192) The right grip's RB tap ends at once when the grips stop being LB and RB, or its place is no longer drawn (above): in play
            // RB is the grenade. (The left grip's LB tap still runs whole: it is what closes the scanner, which ends the mode.)
            if (h == 1 && now < sh.grip_until[1] && (!grip_shoulders || !rb_place_drawn)) {
                sh.grip_until[1] = now;
                if (sh.grip_cut_logs < 20) {
                    ++sh.grip_cut_logs;
                    spdlog::info("[Buttons] (fix192) the right grip's RB tap ended early: the grips are no longer LB and RB (no RB into play)");
                }
            }
            if (now < sh.grip_until[h]) {
                pXinputGamepad->wButtons |= kLane[h];
            }
        }
    }
    // (fix173) Last, LB and RB never handed over together outside menus (the game's power) but for the power push (HandActions: both at once,
    // on purpose) and the alternative layout's own LB + RB: the button already in the last report kept, the newcomer held back while both
    // are asked for (LB kept if both are new). (In a menu LB and RB are its tabs, no power: left as they come; the review.)
    {
        constexpr WORD kBoth = XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER;
        if ((pXinputGamepad->wButtons & kBoth) == kBoth && !HandActions::PressPower() && !b_power_now && // (fix211: nor B's power)
            !GameFlow::gStore.internalSettings.alternativeJoyLayout &&
            !GameFlow::isShowingMenu()) {
            const bool keep_rb = sh.rb_in_last && !sh.lb_in_last;
            pXinputGamepad->wButtons &= ~(keep_rb ? XINPUT_GAMEPAD_LEFT_SHOULDER : XINPUT_GAMEPAD_RIGHT_SHOULDER);
            if (sh.guard_logs < 20) {
                ++sh.guard_logs;
                spdlog::info("[Buttons] (fix173) LB and RB asked for together (the game's power): {} held back until {} is let go", keep_rb ? "LB" : "RB",
                    keep_rb ? "RB" : "LB");
            }
        }
        const bool lb_now = (pXinputGamepad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0;
        if (lb_now && !sh.lb_in_last) {
            HandActions::NoteScannerLb(); // (a new LB press: in the scanner, it closes it; the grips are the hand grab's again)
        }
        sh.lb_in_last = lb_now;
        sh.rb_in_last = (pXinputGamepad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
        if (sh.lb_in_last) {
            sh.lb_sent = now;
        }
        if (sh.rb_in_last) {
            sh.rb_sent = now;
        }
    }
    // (fix209, the review) B's RB sent last time and missing from this report (taken by a rule above): that press is done (a fresh RB later
    // would ready a second grenade), nothing more until B is let go.
    {
        auto&      fs = g_face_shoulders;
        const bool rb = (pXinputGamepad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
        if (fs.b_sent && !rb && fs.b_rb) {
            fs.b_cut = true;
        }
        fs.b_sent = b_rb_now && rb;
    }
    // (fix165) What the game gets, counted for the seat log.
    GameFlow::noteButtonsSent(pXinputGamepad->wButtons);
    // (fix175) And for build mode's log.
    GameFlow::noteWorkshopPad(pXinputGamepad->wButtons, pXinputGamepad->bLeftTrigger, pXinputGamepad->bRightTrigger);
    // (fix203) And for character creation's.
    GameFlow::noteChargenPad(pXinputGamepad->wButtons, pXinputGamepad->bLeftTrigger, pXinputGamepad->bRightTrigger, pXinputGamepad->sThumbLX,
        pXinputGamepad->sThumbLY, pXinputGamepad->sThumbRX, pXinputGamepad->sThumbRY);
}

