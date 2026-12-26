#pragma once

// declared as in Death Defiance System's include/DeathDefianceSystemAPI.h (Apache-2.0); the vtables must match its
// own, so keep the order, overloads included
namespace DDS
{
enum struct MortalState
{
    Death,
    Downed,
    Immortal,
};

// the start of it, as Death Defiance System lays it out; size grows when fields are added at the end
struct DeathDefianceData
{
    std::size_t size;
    RE::Actor* target;
    RE::Actor* attacker;
};

struct DeathRegisterBase
{
    virtual ~DeathRegisterBase() = default;
    virtual bool AllowDelete() { return false; }
    virtual MortalState GetDeathState(RE::Actor* a_target, RE::Actor* a_attacker, bool a_instant) = 0;
    virtual void OnDefyDeath(DeathDefianceData&) {}
    virtual RE::BSString GetEventName(DeathDefianceData&) = 0;
};

using DeathFunction    = MortalState (*)(RE::Actor*, RE::Actor*, bool);
using OnDefyDeathEvent = void (*)(DeathDefianceData&);

enum Version
{
    Version1,
};

struct InterfaceVersion1
{
    virtual ~InterfaceVersion1()                                                                             = default;
    virtual Version GetVersion()                                                                             = 0;
    virtual void Register(DeathFunction, OnDefyDeathEvent, float a_priority, const std::string_view& a_name) = 0;
    virtual void Register(DeathRegisterBase* a_register, float a_priority)                                   = 0;
    virtual bool RegisterListener(OnDefyDeathEvent)                                                          = 0;
    virtual bool RegisterListener(RE::BSTEventSink<DeathDefianceData>*)                                      = 0;
};

using RequestInterface_t = void* (*)(Version a_version);
} // namespace DDS
