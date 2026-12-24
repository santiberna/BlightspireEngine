#pragma once
#include "module_interface.hpp"

#include <glm/vec2.hpp>
#include <memory>
#include <string>
#include <bitset>
#include <unordered_set>
#include <SDL3/SDL_keycode.h>

#include "multicast_delegate.hpp"

class InputDeviceManager;
class ActionManager;

struct SDL_Window;

class ApplicationModule : public ModuleInterface
{
    ModuleTickOrder Init(Engine& engine) override;
    void Shutdown(Engine& engine) override;
    void Tick(Engine& engine) override;

public:
    ApplicationModule();

    [[nodiscard]] SDL_Window* GetWindowHandle() const { return _window; }
    [[nodiscard]] InputDeviceManager& GetInputDeviceManager() const { return *_inputDeviceManager; }
    [[nodiscard]] ActionManager& GetActionManager() const { return *_actionManager; }

    [[nodiscard]] bool GetMouseHidden() const { return _mouseHidden; }
    void SetMouseHidden(bool val);

    void OpenExternalBrowser(const std::string& url);

    [[nodiscard]] glm::uvec2 DisplaySize() const;
    [[nodiscard]] bool isMinimized() const;

    struct WindowResize
    {
        glm::uvec2 size;
    };

    struct ViewportResize
    {
        glm::uvec2 topLeft;
        glm::uvec2 size;
    };

    // called when the OS window is resized
    MulticastDelegate<const WindowResize&> _onWindowResized; 
    // Called when the viewport is resized, equivalent to _onWindowResized on distribution builds
    // In editor builds this will be broadcast by the InspectorModule::UpdateViewportSize method
    MulticastDelegate<const ViewportResize&> _onViewportResized;

private:
    std::unique_ptr<InputDeviceManager> _inputDeviceManager {};
    std::unique_ptr<ActionManager> _actionManager {};
    SDL_Window* _window = nullptr;

    std::bitset<8> _mouseButtonsOwnedByGame{};
    std::unordered_set<SDL_Keycode> _keysOwnedByGame{};

    std::string _windowName = "Blightspire";
    bool _isFullscreen = true;
    bool _mouseHidden = true;
};