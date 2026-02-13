/**
 * @file basic_example.cpp
 * @brief Minimal flat state machine example.
 *
 * States: Off -> Idle -> Running -> Off
 */

#include <hsm/state_machine.hpp>
#include <cstdio>

// Event IDs
namespace Events {
constexpr uint32_t kPowerOn = 1;
constexpr uint32_t kStart = 2;
constexpr uint32_t kStop = 3;
constexpr uint32_t kPowerOff = 4;
}  // namespace Events

// User context
struct AppContext {
  int tasks_completed = 0;
};

int main() {
  AppContext ctx;

  // Define states
  hsm::State<AppContext> off("Off");
  hsm::State<AppContext> idle("Idle");
  hsm::State<AppContext> running("Running");

  // Configure states
  off.set_on_entry([](AppContext&, const hsm::Event&) {
        std::printf("[Off] Entered\n");
      })
      .AddTransition(Events::kPowerOn, idle);

  idle.set_on_entry([](AppContext&, const hsm::Event&) {
          std::printf("[Idle] Entered\n");
        })
      .set_on_exit([](AppContext&, const hsm::Event&) {
          std::printf("[Idle] Exited\n");
        })
      .AddTransition(Events::kStart, running)
      .AddTransition(Events::kPowerOff, off);

  running.set_on_entry([](AppContext&, const hsm::Event&) {
             std::printf("[Running] Entered\n");
           })
         .set_on_exit([](AppContext&, const hsm::Event&) {
             std::printf("[Running] Exited\n");
           })
         .AddTransition(Events::kStop, idle,
             [](AppContext& c, const hsm::Event&) {
               c.tasks_completed++;
               std::printf("  Action: Task done. Total: %d\n",
                           c.tasks_completed);
             });

  // Create state machine
  hsm::StateMachine<AppContext> sm(off, ctx);
  std::printf("Current: %s\n\n", sm.current_state_name());

  // Dispatch events
  std::printf("--- Power On ---\n");
  sm.Dispatch(hsm::Event(Events::kPowerOn));
  std::printf("Current: %s\n\n", sm.current_state_name());

  std::printf("--- Start ---\n");
  sm.Dispatch(hsm::Event(Events::kStart));
  std::printf("Current: %s\n\n", sm.current_state_name());

  std::printf("--- Stop ---\n");
  sm.Dispatch(hsm::Event(Events::kStop));
  std::printf("Current: %s\n\n", sm.current_state_name());

  std::printf("--- Power Off ---\n");
  sm.Dispatch(hsm::Event(Events::kPowerOff));
  std::printf("Current: %s\n\n", sm.current_state_name());

  return 0;
}
