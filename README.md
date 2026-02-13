[中文](README_zh.md) | **English**

# HSM - Hierarchical State Machine (C++14)

Lightweight, header-only hierarchical state machine for embedded systems.

![C++](https://img.shields.io/badge/C%2B%2B-14-blue)
![License](https://img.shields.io/badge/License-MIT-yellow)
![Platform](https://img.shields.io/badge/Platform-ARM%20%7C%20x86-green)
![Header Only](https://img.shields.io/badge/Header--Only-yes-brightgreen)

## Features

- **Header-only**: Single file `hsm/state_machine.hpp`, zero external dependencies
- **C++14 standard**: No C++17 required
- **Hierarchical states**: LCA-based state transitions with proper entry/exit ordering
- **Guard conditions**: Conditionally allow or block transitions
- **Internal transitions**: Execute actions without triggering entry/exit
- **Self-transitions**: Re-enter the current state (exit + entry)
- **Default handlers**: HSM parent states can handle unmatched events
- **Type-safe context**: Template parameter eliminates `void*` casting
- **`-fno-exceptions`, `-fno-rtti` compatible**
- **MISRA C++ compliant** subset (Rules 5-0-13, 6-3-1, 12-8-1)

## Quick Start

### FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    hsm
    GIT_REPOSITORY https://gitee.com/liudegui/hsm-cpp.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(hsm)
target_link_libraries(your_target PRIVATE hsm)
```

### Copy Header

Copy `include/hsm/state_machine.hpp` into your project.

### Minimal Example

```cpp
#include <hsm/state_machine.hpp>
#include <cstdio>

struct AppContext { int count = 0; };

int main() {
    AppContext ctx;

    hsm::State<AppContext> idle("Idle");
    hsm::State<AppContext> running("Running");

    idle.set_on_entry([](AppContext&, const hsm::Event&) {
            std::printf("[Idle]\n");
        })
        .AddTransition(1, running);

    running.set_on_entry([](AppContext&, const hsm::Event&) {
              std::printf("[Running]\n");
           })
           .AddTransition(2, idle);

    hsm::StateMachine<AppContext> sm(idle, ctx);  // Enters Idle
    sm.Dispatch(hsm::Event(1));                   // Idle -> Running
    sm.Dispatch(hsm::Event(2));                   // Running -> Idle

    return 0;
}
```

## API Reference

### Event

```cpp
class Event final {
    explicit constexpr Event(uint32_t id) noexcept;
    constexpr uint32_t id() const noexcept;
};
```

### State\<Context\>

```cpp
// Configuration (fluent API, returns *this)
State& set_parent(State& parent) noexcept;
State& set_on_entry(ActionFn action);
State& set_on_exit(ActionFn action);
State& set_default_handler(DefaultHandlerFn handler);

// Transitions
State& AddTransition(uint32_t event_id, State& target, ActionFn action = nullptr);
State& AddTransition(uint32_t event_id, State& target, GuardFn guard, ActionFn action);
State& AddInternalTransition(uint32_t event_id, ActionFn action);
State& AddInternalTransition(uint32_t event_id, GuardFn guard, ActionFn action);

// Query
const char* name() const noexcept;
State* parent() const noexcept;
bool has_parent() const noexcept;
bool has_entry_action() const noexcept;
bool has_exit_action() const noexcept;
bool has_default_handler() const noexcept;
uint8_t depth() const noexcept;
size_t transition_count() const noexcept;
```

### StateMachine\<Context\>

```cpp
explicit StateMachine(StateType& initial_state, Context& context, uint32_t max_depth = 16U);

bool Dispatch(const Event& event) noexcept;
void Reset() noexcept;
bool IsInState(const StateType& state) const noexcept;

StateType& current_state() const noexcept;
const char* current_state_name() const noexcept;
StateType& initial_state() const noexcept;
StateType* previous_state() const noexcept;      // nullptr before first transition
Context& context() noexcept;

// Statistics
uint32_t dispatch_count() const noexcept;         // total Dispatch() calls
uint32_t transition_count() const noexcept;       // total state transitions
uint32_t unhandled_count() const noexcept;        // total unhandled events

void set_unhandled_event_handler(UnhandledEventFn fn) noexcept;
```

### Callback Types

```cpp
using ActionFn         = std::function<void(Context&, const Event&)>;
using GuardFn          = std::function<bool(const Context&, const Event&)>;
using DefaultHandlerFn = std::function<bool(Context&, const Event&)>;
using UnhandledEventFn = std::function<void(Context&, const Event&)>;
```

## Hierarchical State Machine

```
        Off
        On (parent)
        +-- Idle
        +-- Running
            +-- Normal
            +-- Degraded
        Error
```

**Event dispatch order:**
1. Try specific transitions on current state, bubble up to root
2. Try default handlers on current state, bubble up to root
3. Call unhandled event handler

**Transition execution order:**
1. Exit actions from source to LCA (leaf-to-root)
2. Execute transition action
3. Entry actions from LCA to target (root-to-leaf)

## Examples

| Example | Description |
|---------|-------------|
| [basic_example.cpp](examples/basic_example.cpp) | Minimal flat state machine: Off/Idle/Running |
| [hsm_example.cpp](examples/hsm_example.cpp) | Hierarchical state machine with guards, internal transitions |

## Build & Test

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
ctest --output-on-failure
./examples/hsm_basic_example
./examples/hsm_example
```

## Related Projects

- [state_machine](https://gitee.com/liudegui/state_machine) -- C language version of this library
- [mccc](https://github.com/DeguiLiu/mccc) -- Lock-free MPSC message bus with HSM integration

## License

MIT
