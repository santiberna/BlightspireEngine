#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>

#include "common.hpp"

template <typename... Args>
class MulticastDelegate
{
    struct Slot
    {
        bb::u32 id {};
        std::function<void(Args...)> callback {};
        bool alive = true;
    };

    struct State
    {
        std::vector<std::shared_ptr<Slot>> slots {};
        bb::u32 nextId = 1;
    };

public:
    // RAII connection. There's no internal validation of owning object
    // Should be stored in the owning object for implicit cleanup on destruction
    class Connection
    {
    public:
        Connection() = default;
        ~Connection() { Disconnect(); }

        Connection(const Connection&) = delete;
        Connection& operator=(const Connection&) = delete;

        Connection(Connection&& other) noexcept
            : _state(std::move(other._state))
        {
        }

        Connection& operator=(Connection&& other) noexcept
        {
            if (this != &other)
            {
                Disconnect();
                _state = std::move(other._state);
                _id = std::exchange(other._id, 0);
            }
            return *this;
        }

        void Disconnect()
        {
            if (_id != 0)
            {
                if (const auto state = _state.lock())
                {
                    Remove(*state, _id);
                }
            }

            _state.reset();
            _id = 0;
        }

    private:
        friend class MulticastDelegate;
        Connection(std::weak_ptr<State> state, bb::u32 id)
            : _state(std::move(state))
            , _id(id)
        {
        }

        std::weak_ptr<State> _state {};
        bb::u32 _id = 0;
    };

    [[nodiscard]] Connection Add(std::function<void(Args...)> callback)
    {
        const bb::u32 id = _state->nextId++;
        _state->slots.push_back(std::make_shared<Slot>(Slot { .id = id, .callback = std::move(callback) }));
        return Connection { _state, id };
    }

    // Allows for binding methods on class objects without manually wrapping in lambda.
    // Returned object is RAII. Object must be stored for implicit deletion on destruction
    template <typename T>
    [[nodiscard]] Connection Add(T* instance, void (T::*method)(Args...))
    {
        return Add([instance, method](Args... args)
            { (instance->*method)(args...); });
    }

    // Allows for binding methods on class objects without manually wrapping in lambda.
    // Returned object is RAII. Object must be stored for implicit deletion on destruction
    // Const method
    template <typename T>
    [[nodiscard]] Connection Add(const T* instance, void (T::*method)(Args...) const)
    {
        return Add([instance, method](Args... args)
            { (instance->*method)(args...); });
    }

    void Broadcast(Args... args)
    {
        const auto snapshot = _state->slots;
        for (const auto& slot : snapshot)
        {
            if (slot->alive)
            {
                slot->callback(args...);
            }
        }
    }

private:
    static void Remove(State& state, bb::u32 id)
    {
        const auto it = std::find_if(state.slots.begin(), state.slots.end(), [id](const auto& slot)
            { return slot->id == id; });

        if (it != state.slots.end())
        {
            (*it)->alive = false;
            state.slots.erase(it);
        }
    }

    std::shared_ptr<State> _state = std::make_shared<State>();
};