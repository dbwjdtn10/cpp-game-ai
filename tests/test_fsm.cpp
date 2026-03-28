#include "fsm/fsm.h"
#include "fsm/enemy_states.h"
#include <cassert>
#include <iostream>
#include <sstream>

using namespace gameai::fsm;

void test_fsm_basics() {
    FSM fsm;

    struct SimpleState : State {
        int updates = 0;
        bool entered = false;
        bool exited = false;
        SimpleState(std::string name) : State(std::move(name)) {}
        void on_enter() override { entered = true; }
        void on_update(float) override { updates++; }
        void on_exit() override { exited = true; }
    };

    auto s1 = std::make_unique<SimpleState>("StateA");
    auto s2 = std::make_unique<SimpleState>("StateB");
    auto* s1p = s1.get();
    auto* s2p = s2.get();

    fsm.add_state(std::move(s1));
    fsm.add_state(std::move(s2));

    // First state should be entered.
    assert(fsm.current_state_name() == "StateA");
    assert(s1p->entered);

    // Update.
    fsm.update(0.1f);
    assert(s1p->updates == 1);

    // Add transition.
    bool should_transition = false;
    fsm.add_transition("StateA", "StateB", [&]() { return should_transition; });

    fsm.update(0.1f);
    assert(fsm.current_state_name() == "StateA");

    should_transition = true;
    fsm.update(0.1f);
    assert(fsm.current_state_name() == "StateB");
    assert(s1p->exited);
    assert(s2p->entered);

    std::cout << "[PASS] test_fsm_basics\n";
}

void test_enemy_fsm_melee() {
    EnemyContext ctx;
    ctx.x = 0.0f;
    ctx.y = 0.0f;
    ctx.player_x = 20.0f;
    ctx.player_y = 0.0f;

    FSM fsm = EnemyFSMBuilder::build(ctx, EnemyFSMBuilder::EnemyType::Melee);

    // Should start in Idle.
    assert(fsm.current_state_name() == "Idle");

    // Update a few times — should transition to Patrol after idle duration.
    for (int i = 0; i < 10; ++i) fsm.update(0.5f);
    assert(fsm.current_state_name() == "Patrol");

    // Move player close — should transition to Chase.
    ctx.player_x = 5.0f;
    ctx.facing_angle = 0.0f; // Face right toward player
    fsm.update(0.1f);
    assert(fsm.current_state_name() == "Chase");

    // Move player very close — should attack.
    ctx.player_x = ctx.x + 1.0f;
    for (int i = 0; i < 5; ++i) fsm.update(0.1f);
    assert(fsm.current_state_name() == "Attack");

    // Drop HP — should flee.
    ctx.hp = 5.0f;
    fsm.update(0.1f);
    assert(fsm.current_state_name() == "Flee");

    // Kill — should die.
    ctx.hp = 0.0f;
    fsm.update(0.1f);
    assert(fsm.current_state_name() == "Dead");

    std::cout << "[PASS] test_enemy_fsm_melee\n";
}

void test_enemy_fsm_ranged() {
    EnemyContext ctx;
    ctx.player_x = 20.0f;

    FSM fsm = EnemyFSMBuilder::build(ctx, EnemyFSMBuilder::EnemyType::Ranged);
    assert(fsm.current_state_name() == "Idle");
    assert(ctx.attack_range == 8.0f); // ranged has longer range

    std::cout << "[PASS] test_enemy_fsm_ranged\n";
}

void test_enemy_fsm_boss() {
    EnemyContext ctx;
    ctx.player_x = 20.0f;

    FSM fsm = EnemyFSMBuilder::build(ctx, EnemyFSMBuilder::EnemyType::Boss);
    assert(fsm.current_state_name() == "Idle");
    assert(ctx.max_hp == 300.0f);
    assert(ctx.fov_angle == 360.0f);

    std::cout << "[PASS] test_enemy_fsm_boss\n";
}

void test_enemy_context() {
    EnemyContext ctx;
    ctx.x = 0.0f;
    ctx.y = 0.0f;
    ctx.player_x = 3.0f;
    ctx.player_y = 4.0f;

    // Distance should be 5.
    float dist = ctx.distance_to_player();
    assert(dist > 4.99f && dist < 5.01f);

    // FOV test.
    ctx.facing_angle = 0.0f; // facing right
    ctx.fov_angle = 90.0f;
    ctx.detection_range = 10.0f;
    // Player is at angle ~53 degrees, which is within 90/2 = 45... hmm, actually 53 > 45.
    // So player should NOT be in FOV.
    assert(!ctx.player_in_fov());

    ctx.fov_angle = 120.0f; // Now 53 < 60, so in FOV.
    assert(ctx.player_in_fov());

    std::cout << "[PASS] test_enemy_context\n";
}

void test_fsm_debug_output() {
    std::ostringstream oss;
    FSM fsm;

    struct DummyState : State {
        DummyState(std::string name) : State(std::move(name)) {}
        void on_update(float) override {}
    };

    fsm.add_state(std::make_unique<DummyState>("A"));
    fsm.add_state(std::make_unique<DummyState>("B"));
    fsm.add_transition("A", "B", []() { return true; });
    fsm.set_debug(true, oss);

    fsm.update(0.1f);
    assert(oss.str().find("[FSM] A -> B") != std::string::npos);

    std::cout << "[PASS] test_fsm_debug_output\n";
}

int main() {
    std::cout << "=== FSM Tests ===\n";
    test_fsm_basics();
    test_enemy_context();
    test_enemy_fsm_melee();
    test_enemy_fsm_ranged();
    test_enemy_fsm_boss();
    test_fsm_debug_output();
    std::cout << "All FSM tests passed!\n";
    return 0;
}
