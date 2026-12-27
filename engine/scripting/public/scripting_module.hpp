#pragma once
#include "common.hpp"

#include "wren_engine.hpp"
#include "wren_include.hpp"

#include <memory>
#include <string>
#include <filesystem>

class ScriptingContext;
class MainScript;

class ScriptingModule : public ModuleInterface
{
    ModuleTickOrder Init(Engine& engine) override;
    void Tick(Engine& engine) override;
    void Shutdown([[maybe_unused]] Engine& engine) override { };

public:
    NON_COPYABLE(ScriptingModule);
    NON_MOVABLE(ScriptingModule);

    ScriptingModule();
    ~ScriptingModule() override;

    void ResetVM();

    // Used for tests, stick with default
    void SetEngineBindingsOutputPath(std::filesystem::path path) { _engineBindingsOutputPath = std::move(path); }

    // Generates the Engine API file, that contains all foreign definitions
    void GenerateEngineBindingsFile();

    // Sets the main entry point script
    void SetMainScript(Engine& e, const std::string& path);

    std::string GetMainScriptPath() const
    {
        return _mainEngineScript;
    }

    wren::ForeignModule& GetForeignAPI() const;
    ScriptingContext& GetContext() const
    {
        return *_context;
    }

    wren::ForeignKlassImpl<WrenEngine>& GetEngineClass() const
    {
        return GetForeignAPI().klass<WrenEngine>("Engine");
    }

    void HotReload(Engine& e);

private:
    std::string _mainEngineScript {};
    std::string _engineBindingsPath {};
    std::filesystem::path _engineBindingsOutputPath{};

    std::unique_ptr<ScriptingContext> _context {};
    std::unique_ptr<MainScript> _mainModule {};
};
