#pragma once

#include "platform/GameEvent.hpp"
#include "sdl_raii.hpp"
#include <atomic>
#include <map>

class SdlEventSource : public EventSource
{
    // How often to check for events while waiting in waitForForeground()
    static constexpr Uint32 BACKGROUND_POLL_INTERVAL_MS = 50;
    std::uint32_t ticks_per_frame;
    Uint32 next_frame;
    std::optional<Uint32> timer_expiration;
    std::optional<sdl::JoystickPtr> joystick;
    std::optional<sdl::GamepadPtr> gamepad;
    std::map<SDL_FingerID, GameEvent> finger_state;
    // SDL does not queue the events about the app going to the background and coming back:
    // they are delivered to an event watch (see watchAppEvents()) while SDL handles the
    // notification from the OS. The watch only updates these flags. They are atomic because
    // SDL documents that event watches may run in any thread (in SDL 3.4 these events are
    // sent from the thread that checks for events, on both iOS and Android).
    // The app went to the background, and collectEvents() has not reported it yet
    std::atomic<bool> background_pending = false;
    // The app is in the background
    std::atomic<bool> in_background = false;
    std::atomic<bool> terminating = false;
    static bool SDLCALL watchAppEvents(void *userdata, SDL_Event *event);

    static bool checkKeymod(Uint16 keymod, Uint16 mask)
    {
        return (keymod & ~mask) == 0 && (mask == 0 || (keymod & mask) != 0);
    }

    std::optional<GameEvent> getTouchEvent(Controller const &virtual_controller,
                                           SDL_TouchFingerEvent const &tfinger);
    void tryAddJoystick(SDL_JoystickID device_id);
    void tryRemoveJoystick(SDL_JoystickID instance_id);
    static void getJoystickHatEvent(EventMask &event_mask, Uint8 hat_position);
    static void getJoystickButtonEvent(EventMask &event_mask, Uint8 button);
    static void getAxisEvent(EventMask &event_mask, Sint16 x, Sint16 y);
    void getJoystickAxisEvent(EventMask &event_mask);
    void getGamepadButtonEvent(EventMask &event_mask);
    void getGamepadAxisEvent(EventMask &event_mask);

public:
    explicit SdlEventSource(std::uint32_t ticks_per_frame);
    ~SdlEventSource() override;
    SdlEventSource(SdlEventSource const &) = delete;
    SdlEventSource &operator=(SdlEventSource const &) = delete;
    EventMask collectEvents(std::optional<Controller> const &virtual_controller) override;
    void setTimer(std::uint32_t ticks) override
    {
        timer_expiration = static_cast<Uint32>(SDL_GetTicks()) + ticks;
    }
    EventMask waitForForeground() override;
};
