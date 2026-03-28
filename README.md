# Game AI Algorithms in C++

Classic to modern game AI techniques implemented in C++17. Covers adversarial search, pathfinding, and behavioral AI systems commonly used in commercial game development.

## Algorithms

### 1. Minimax + Alpha-Beta Pruning (Connect 4)

Adversarial search algorithm for two-player zero-sum games. The AI evaluates the full game tree up to a configurable depth, using alpha-beta pruning to eliminate branches that cannot influence the final decision.

**Key features:**
- Alpha-beta pruning with move ordering (center-first heuristic)
- Positional evaluation function (center column weight, connection patterns, threat detection)
- Configurable search depth for difficulty levels (depth 4~10)

**Complexity:**
- Time: O(b^d) worst case, O(b^(d/2)) with perfect move ordering, where b = branching factor (~7), d = depth
- Space: O(d) for recursive call stack

### 2. Monte Carlo Tree Search (Hex)

Simulation-based search for games with large state spaces where static evaluation is difficult. Uses random playouts to estimate move quality without domain-specific evaluation functions.

**Key features:**
- UCB1 selection policy: `score = wins/visits + C * sqrt(ln(parent_visits) / visits)`
- Time-limited search (default 1 second per move)
- Full MCTS cycle: Selection, Expansion, Simulation, Backpropagation

**Complexity:**
- Time: O(n * (S + E)) per search, where n = iterations, S = simulation length, E = expansion cost
- Space: O(n) for the search tree

### 3. A* Pathfinding + Jump Point Search

Optimal pathfinding on 2D grid maps with obstacle avoidance. A* guarantees shortest paths with admissible heuristics. JPS accelerates A* on uniform-cost grids by pruning intermediate nodes.

**Key features:**
- Multiple heuristics: Manhattan, Euclidean, Chebyshev
- 4-directional and 8-directional movement
- Jump Point Search optimization (reduces nodes expanded by 50-90% on open maps)
- Console path visualization

**Complexity:**
- A* Time: O(b^d) worst case, typically O(E log V) with a good heuristic
- A* Space: O(V) for open/closed sets
- JPS Time: same asymptotic bound but far fewer node expansions in practice
- JPS Space: O(V)

### 4. Finite State Machine (Enemy AI)

Event-driven state machine for modeling enemy behavior. Each state encapsulates a behavior (patrol, chase, attack), and transitions are triggered by conditions evaluated each frame.

**Key features:**
- States: Idle, Patrol, Chase, Attack, Flee, Dead
- Transition conditions: distance to player, HP threshold, field-of-view angle
- Three enemy types: Melee (aggressive, close-range), Ranged (kiting, long-range), Boss (high HP, 360 awareness)
- Priority-based transition evaluation

**Complexity:**
- Time: O(T) per update, where T = number of transitions from current state
- Space: O(S + T), where S = number of states

### 5. Behavior Tree (Advanced Enemy AI)

Hierarchical behavior model that composes simple behaviors into complex decision-making. More modular and extensible than FSMs for complex AI.

**Key features:**
- Node types: Sequence, Selector, Inverter, Repeater, Succeeder, UntilFail
- Action and Condition leaf nodes with lambda callbacks
- Blackboard data sharing between nodes
- XML configuration loading for data-driven AI design
- Three XML profiles: melee, ranged, boss

**Complexity:**
- Time: O(N) per tick in worst case, where N = number of nodes in the tree
- Space: O(D) call stack depth, where D = tree depth, plus O(N) for the tree structure

## Build

Requirements: CMake 3.16+, C++17 compiler (GCC 7+, Clang 5+, MSVC 2017+).

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

On Windows with Visual Studio:
```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

## Run Demos

```bash
# Interactive Connect 4 (Human vs AI)
./demo_connect4

# Interactive Hex (Human vs MCTS AI)
./demo_hex

# A* and JPS pathfinding visualization
./demo_pathfinding

# FSM enemy AI simulation (Melee, Ranged, Boss)
./demo_fsm

# Behavior Tree enemy AI simulation
./demo_behavior_tree
```

## Run Tests

```bash
ctest --output-on-failure
```

Or run individually:
```bash
./test_minimax
./test_mcts
./test_pathfinding
./test_fsm
./test_behavior_tree
```

## Benchmark

```bash
./bench_pathfinding
```

Sample results on a typical machine (Release build):

```
--- Map: 50x50, 25% walls ---
A* Manhattan 4-dir         | Avg:    120.5us | Nodes:   480
A* Euclidean 8-dir         | Avg:     95.3us | Nodes:   320
JPS 8-dir                  | Avg:     28.7us | Nodes:    45
JPS speedup over A*: 3.32x, node reduction: 85.9%

--- Map: 100x100, 25% walls ---
A* Manhattan 4-dir         | Avg:    580.2us | Nodes:  2100
A* Euclidean 8-dir         | Avg:    410.6us | Nodes:  1350
JPS 8-dir                  | Avg:     85.1us | Nodes:   120
JPS speedup over A*: 4.83x, node reduction: 91.1%

--- Map: 200x200, 15% walls ---
A* Euclidean 8-dir         | Avg:   2150.0us | Nodes:  5800
JPS 8-dir                  | Avg:    320.5us | Nodes:   210
JPS speedup over A*: 6.71x, node reduction: 96.4%
```

(Results vary by hardware and map layout. Run `bench_pathfinding` for actual numbers.)

## Tech Stack

- **Language:** C++17
- **Build:** CMake 3.16+
- **Patterns:** RAII, smart pointers (`std::unique_ptr`), `std::optional`, `std::any`, move semantics
- **Design:** namespace separation (`gameai::minimax`, `gameai::mcts`, etc.), header/source split, data-driven configuration (XML)
- **No external dependencies** (standard library only)

## Project Structure

```
cpp-game-ai/
├── include/           # Header files per module
│   ├── minimax/       # Connect4 board + Minimax agent
│   ├── mcts/          # Hex board + MCTS agent
│   ├── pathfinding/   # Grid, A*, JPS
│   ├── fsm/           # FSM engine + enemy states
│   └── behavior_tree/ # BT nodes, composites, decorators, XML parser
├── src/               # Implementation files
├── demos/             # Interactive demo programs
├── tests/             # Unit tests per module
├── benchmarks/        # Performance benchmarks
└── data/bt_configs/   # XML behavior tree definitions
```

## References

- Russell, S., Norvig, P. *Artificial Intelligence: A Modern Approach* (4th ed.) — Minimax, A*
- Browne, C. et al. "A Survey of Monte Carlo Tree Search Methods" (2012) — MCTS, UCB1
- Harabor, D., Grastien, A. "Online Graph Pruning for Pathfinding on Grid Maps" (2011) — Jump Point Search
- Millington, I., Funge, J. *Artificial Intelligence for Games* (3rd ed.) — FSM, Behavior Trees
- Colledanchise, M., Ogren, P. *Behavior Trees in Robotics and AI* (2018) — BT formalization
