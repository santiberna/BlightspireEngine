#pragma once
#include "common.hpp"

#include "input/input_codes/gamepad.hpp"
#include "input_codes/keys.hpp"
#include "input_codes/mousebuttons.hpp"
#include <unordered_map>
#include <glm/vec2.hpp>

union SDL_Event;

// Abstract class which manages SDL mouse and keyboard input devices.
// Inherit to manage gamepad devices.
class InputDeviceManager
{
public:
    InputDeviceManager();
    virtual ~InputDeviceManager() = default;

    NON_COPYABLE(InputDeviceManager);
    NON_MOVABLE(InputDeviceManager);

    virtual void Update();
    virtual void UpdateEvent(const SDL_Event& event);

    [[nodiscard]] bool IsKeyPressed(KeyboardCode key) const;
    [[nodiscard]] bool IsKeyHeld(KeyboardCode key) const;
    [[nodiscard]] bool IsKeyReleased(KeyboardCode key) const;

    [[nodiscard]] bool IsMouseButtonPressed(MouseButton button) const;
    [[nodiscard]] bool IsMouseButtonHeld(MouseButton button) const;
    [[nodiscard]] bool IsMouseButtonReleased(MouseButton button) const;

    void SetMousePositionToAbsoluteMousePosition();

    void GetMousePosition(bb::i32& x, bb::i32& y) const;

    [[nodiscard]] virtual bool IsGamepadAvailable() const = 0;
    [[nodiscard]] virtual GamepadType GetGamepadType() const = 0;
    float ClampGamepadAxisDeadzone(float input) const;

    struct MouseRemap
    {
        bool active = false;
        glm::vec2 origin{ 0.f };
        glm::vec2 scale{ 1.f };
    };
    void SetMouseRemap(const MouseRemap& remap) { _mouseRemap = remap; }

protected:
    template <typename T>
    struct InputDevice
    {
        std::unordered_map<T, bool> inputPressed {};
        std::unordered_map<T, bool> inputHeld {};
        std::unordered_map<T, bool> inputReleased {};
    };

private:
    static constexpr float MIN_GAMEPAD_AXIS = -1.0f;
    static constexpr float MAX_GAMEPAD_AXIS = 1.0f;
    static constexpr float INNER_GAMEPAD_DEADZONE = 0.1f;
    static constexpr float OUTER_GAMEPAD_DEADZONE = 0.95f;

    struct Mouse : InputDevice<MouseButton>
    {
        float positionX {}, positionY {};
    } _mouse {};

    MouseRemap _mouseRemap{};

    InputDevice<KeyboardCode> _keyboard {};
};
