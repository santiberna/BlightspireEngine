#pragma once
#include "engine.hpp"

// Engine subclass meant to run and exit the application
class MainEngine : public Engine
{
public:
    MainEngine(bb::ProgramArgs args)
        : Engine(std::move(args))
    {
    }

    virtual ~MainEngine() = default;
    // Executes tick loop once. Returns exit code if exit was requested, nullptr otherwise
    int* Tick();
};