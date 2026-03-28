#include "fsm/fsm.h"
#include "fsm/enemy_states.h"
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace gameai::fsm;

void print_status(const EnemyContext& ctx, const FSM& fsm, float time) {
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "[t=" << std::setw(5) << time << "] "
              << "State: " << std::setw(7) << fsm.current_state_name()
              << " | Pos: (" << std::setw(5) << ctx.x << ", " << std::setw(5) << ctx.y << ")"
              << " | HP: " << std::setw(5) << ctx.hp << "/" << ctx.max_hp
              << " | Dist: " << std::setw(5) << ctx.distance_to_player()
              << "\n";
}

void simulate_enemy(const std::string& label, EnemyFSMBuilder::EnemyType type) {
    std::cout << "\n=== " << label << " ===\n";

    EnemyContext ctx;
    ctx.x = 0.0f;
    ctx.y = 0.0f;
    ctx.patrol_x1 = -5.0f;
    ctx.patrol_y1 = 0.0f;
    ctx.patrol_x2 = 5.0f;
    ctx.patrol_y2 = 0.0f;

    FSM fsm = EnemyFSMBuilder::build(ctx, type);
    fsm.set_debug(true);

    float dt = 0.5f;
    float total_time = 0.0f;

    // Scenario: player approaches, enemy detects, chases, attacks, takes damage, flees.

    // Phase 1: Player far away (patrol/idle).
    ctx.player_x = 20.0f;
    ctx.player_y = 0.0f;
    std::cout << "\n--- Phase 1: Player far away ---\n";
    for (int i = 0; i < 10; ++i) {
        fsm.update(dt);
        total_time += dt;
        print_status(ctx, fsm, total_time);
    }

    // Phase 2: Player approaches within detection range.
    ctx.player_x = 5.0f;
    ctx.player_y = 0.0f;
    std::cout << "\n--- Phase 2: Player detected! ---\n";
    for (int i = 0; i < 10; ++i) {
        fsm.update(dt);
        total_time += dt;
        print_status(ctx, fsm, total_time);
    }

    // Phase 3: Enemy takes heavy damage.
    ctx.hp = 10.0f;
    std::cout << "\n--- Phase 3: Enemy wounded, fleeing! ---\n";
    for (int i = 0; i < 10; ++i) {
        fsm.update(dt);
        total_time += dt;
        print_status(ctx, fsm, total_time);
    }

    // Phase 4: Enemy HP reaches 0.
    ctx.hp = 0.0f;
    std::cout << "\n--- Phase 4: Enemy dies ---\n";
    fsm.update(dt);
    total_time += dt;
    print_status(ctx, fsm, total_time);
}

int main() {
    std::cout << "=== FSM Enemy AI Simulation ===\n";

    simulate_enemy("Melee Enemy", EnemyFSMBuilder::EnemyType::Melee);
    simulate_enemy("Ranged Enemy", EnemyFSMBuilder::EnemyType::Ranged);
    simulate_enemy("Boss Enemy", EnemyFSMBuilder::EnemyType::Boss);

    return 0;
}
