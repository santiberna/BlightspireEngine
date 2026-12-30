#include "main_engine.hpp"
#include <gtest/gtest.h>

namespace
{

class TestModule : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eFirst;
    };

    void Tick([[maybe_unused]] Engine& engine) override { };
    void Shutdown([[maybe_unused]] Engine& engine) override { };
};

class DependentModule : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        engine.GetModule<TestModule>();
        return ModuleTickOrder::eFirst;
    };

    void Tick([[maybe_unused]] Engine& engine) override { };
    void Shutdown([[maybe_unused]] Engine& engine) override { };
};

class CheckUpdateModule : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eTick;
    };

    void Tick([[maybe_unused]] Engine& engine) override
    {
        _has_updated = true;
    };

    void Shutdown([[maybe_unused]] Engine& engine) override {

    };

public:
    bool _has_updated = false;
};

class CheckUpdateModule2 : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eTick;
    };

    void Tick([[maybe_unused]] Engine& engine) override
    {
        _has_updated = true;
    };

    void Shutdown([[maybe_unused]] Engine& engine) override {

    };

public:
    bool _has_updated = false;
};

class SelfDestructModuleFirst : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eFirst;
    };

    void Tick(Engine& engine) override
    {
        engine.RequestShutdown(-1);
    };

    void Shutdown([[maybe_unused]] Engine& engine) override { };
};

class SelfDestructModule : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eTick;
    };

    void Tick(Engine& engine) override
    {
        engine.RequestShutdown(-1);
    };

    void Shutdown([[maybe_unused]] Engine& engine) override { };
};

class SelfDestructModuleLast : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eLast;
    };

    void Tick(Engine& engine) override
    {
        engine.RequestShutdown(-2);
    };

    void Shutdown([[maybe_unused]] Engine& engine) override { };
};

class SetAtFreeModule : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eFirst;
    }

    void Tick([[maybe_unused]] Engine& engine) override { };

    void Shutdown([[maybe_unused]] Engine& engine) override
    {
        *target = 1;
    };

public:
    bb::u32* target = nullptr;
};

class SetAtFreeModule2 : public ModuleInterface
{
    ModuleTickOrder Init([[maybe_unused]] Engine& engine) override
    {
        return ModuleTickOrder::eFirst;
    }

    void Tick([[maybe_unused]] Engine& engine) override { };

    void Shutdown([[maybe_unused]] Engine& engine) override
    {
        *target = 2;
    };

public:
    bb::u32* target = nullptr;
};

class EngineModuleTests : public ::testing::Test
{
protected:
    MainEngine e { bb::ProgramArgs {} };
};

};

TEST_F(EngineModuleTests, ModuleGetter)
{
    MainEngine e { bb::ProgramArgs {} };
    e.AddModule<TestModule>();

    EXPECT_NE(e.TryGetModule<TestModule>(), nullptr)
        << "Test Module was not added successfully";
}

TEST_F(EngineModuleTests, ModuleDependency)
{
    e.AddModule<DependentModule>();

    EXPECT_NE(e.TryGetModule<TestModule>(), nullptr)
        << "Test Module was not added, even if it was a dependency of DependantModule";
}

TEST_F(EngineModuleTests, EngineExit)
{
    e.AddModule<SelfDestructModuleFirst>();

    int* exit = e.Tick();
    ASSERT_TRUE(exit != nullptr);
    EXPECT_EQ(*exit, -1) << "SelfDestructFirst was not able to set the exit code to -1";
}

TEST_F(EngineModuleTests, EngineReset)
{
    e.AddModule<SelfDestructModuleFirst>();
    e.AddModule<SelfDestructModuleLast>();
    int* exit = e.Tick();

    ASSERT_TRUE(exit != nullptr);
    EXPECT_EQ(*exit, -1);
}

TEST_F(EngineModuleTests, ModuleDeallocation)
{
    bb::u32 target {};
    {
        MainEngine e { {} };
        e.GetModule<SetAtFreeModule2>().target = &target;
        e.GetModule<SetAtFreeModule>().target = &target;
    }
    EXPECT_EQ(target, 2) << "SetAtFreeModule2 was not deleted last";
}

TEST_F(EngineModuleTests, ModuleTick)
{
    e.AddModule<CheckUpdateModule>();
    e.AddModule<SelfDestructModule>();
    e.AddModule<CheckUpdateModule2>();

    e.Tick();

    EXPECT_EQ(e.GetModule<CheckUpdateModule>()._has_updated, true)
        << "CheckUpdateModule should have ticked, SelfDestructLast terminates afterwards";

    EXPECT_EQ(e.GetModule<CheckUpdateModule2>()._has_updated, false)
        << "CheckUpdateModule2 should not have ticked, SelfDestructFirst terminates before";
}