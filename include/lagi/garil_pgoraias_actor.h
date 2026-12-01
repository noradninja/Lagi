#pragma once
#include <array>
#include <cstdint>

struct s_workAreaCopy;
struct npcFileDeleter;

// Formation-owned mailbox. A scheduled actor may retire before its controller.
struct LagiPgoraiasActorLink {
    enum class State : std::uint8_t { Empty, Ready, Failed, Retired, Defeated };
    s_workAreaCopy* task{};
    State state=State::Empty;
    std::array<std::int32_t,3> world{};
    bool alive{};
    // Native slot +18: bit 8 signals lethal damage before retirement.
    bool defeatPending{};
    // Controller publishes the selected OLD-row descriptor and Requested.
    // Actor acknowledges the authored slot's attack-active transition.
    enum class AttackState : std::uint8_t { Idle, Requested, Running, Complete, Failed };
    AttackState attackState=AttackState::Idle;
    std::uint32_t attackDescriptor{};
    // 0607C550 consumes the shared group row only when the actor is idle
    // and the engine freeze flag is clear. Selected attack remains separate.
    std::uint8_t row{},orientation{2};
};

// BTL_A5 0607E6C8 creates the actor under the NPC resource task. The caller
// retains both the resource and mailbox until all six actors are retired.
bool lagiCreatePgoraiasActor(s_workAreaCopy* formation,
    npcFileDeleter* resources,LagiPgoraiasActorLink& link,
    unsigned actorIndex,const std::array<std::int32_t,3>& position,
    std::int32_t facing);

// BTL_A5 06080106. Compiled for native battle builds; encounter dispatch is
// connected after the actor's authored attack and death modes are complete.
s_workAreaCopy* lagiCreatePgoraiasFormation(s_workAreaCopy* owner,
    std::int32_t argument);


