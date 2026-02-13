/**
 * @file hsm_example.cpp
 * @brief Hierarchical state machine example.
 *
 * Hierarchy:
 *   Off
 *   On (parent)
 *   +-- Idle (child of On)
 *   +-- Running (child of On)
 *       +-- Normal (child of Running)
 *       +-- Degraded (child of Running)
 *   Error
 */

#include <hsm/state_machine.hpp>
#include <cstdio>

namespace Events {
constexpr uint32_t kPowerOn = 1;
constexpr uint32_t kStart = 2;
constexpr uint32_t kStop = 3;
constexpr uint32_t kPowerOff = 4;
constexpr uint32_t kError = 5;
constexpr uint32_t kReset = 6;
constexpr uint32_t kDegrade = 7;
constexpr uint32_t kRecover = 8;
}  // namespace Events

struct RobotContext {
  int error_count = 0;
  int processed = 0;
};

int main() {
  RobotContext ctx;

  // Define states
  hsm::State<RobotContext> off("Off");
  hsm::State<RobotContext> on("On");
  hsm::State<RobotContext> idle("Idle");
  hsm::State<RobotContext> running("Running");
  hsm::State<RobotContext> normal("Normal");
  hsm::State<RobotContext> degraded("Degraded");
  hsm::State<RobotContext> error("Error");

  // Set hierarchy
  idle.set_parent(on);
  running.set_parent(on);
  normal.set_parent(running);
  degraded.set_parent(running);

  // Configure entry/exit
  off.set_on_entry([](RobotContext&, const hsm::Event&) {
    std::printf("  [Off] Powered down\n");
  });
  on.set_on_entry([](RobotContext&, const hsm::Event&) {
    std::printf("  [On] System powered up\n");
  }).set_on_exit([](RobotContext&, const hsm::Event&) {
    std::printf("  [On] System shutting down\n");
  });
  idle.set_on_entry([](RobotContext&, const hsm::Event&) {
    std::printf("  [Idle] Waiting for command\n");
  });
  running.set_on_entry([](RobotContext&, const hsm::Event&) {
    std::printf("  [Running] Motors engaged\n");
  }).set_on_exit([](RobotContext&, const hsm::Event&) {
    std::printf("  [Running] Motors disengaged\n");
  });
  normal.set_on_entry([](RobotContext&, const hsm::Event&) {
    std::printf("  [Normal] Full speed operation\n");
  });
  degraded.set_on_entry([](RobotContext&, const hsm::Event&) {
    std::printf("  [Degraded] Reduced speed mode\n");
  });
  error.set_on_entry([](RobotContext& c, const hsm::Event&) {
    c.error_count++;
    std::printf("  [Error] Error #%d detected\n", c.error_count);
  });

  // Configure transitions
  off.AddTransition(Events::kPowerOn, idle);

  // "On" parent handles common events for all children
  on.AddTransition(Events::kPowerOff, off);
  on.AddTransition(Events::kError, error);

  idle.AddTransition(Events::kStart, normal);

  // Internal transition: process data without state change
  normal.AddInternalTransition(Events::kStart,
      [](RobotContext& c, const hsm::Event&) {
        c.processed++;
        std::printf("  Action: Processed frame #%d\n", c.processed);
      });
  normal.AddTransition(Events::kDegrade, degraded);
  normal.AddTransition(Events::kStop, idle);

  degraded.AddTransition(Events::kRecover, normal);
  degraded.AddTransition(Events::kStop, idle);

  // Error recovery with guard
  error.AddTransition(Events::kReset, idle,
      [](const RobotContext& c, const hsm::Event&) {
        return c.error_count < 3;
      },
      [](RobotContext&, const hsm::Event&) {
        std::printf("  Action: Error cleared, resetting\n");
      });

  // Unhandled event handler
  hsm::StateMachine<RobotContext> sm(off, ctx);
  sm.set_unhandled_event_handler(
      [](RobotContext&, const hsm::Event& e) {
        std::printf("  [Unhandled] Event %u ignored\n", e.id());
      });

  // --- Scenario ---
  std::printf("\n=== Power On ===\n");
  sm.Dispatch(hsm::Event(Events::kPowerOn));

  std::printf("\n=== Start (Off->On->Idle->Normal) ===\n");
  sm.Dispatch(hsm::Event(Events::kStart));

  std::printf("\n=== Process (internal) ===\n");
  sm.Dispatch(hsm::Event(Events::kStart));

  std::printf("\n=== Degrade ===\n");
  sm.Dispatch(hsm::Event(Events::kDegrade));

  std::printf("\n=== Recover ===\n");
  sm.Dispatch(hsm::Event(Events::kRecover));

  std::printf("\n=== Error (from any On child) ===\n");
  sm.Dispatch(hsm::Event(Events::kError));

  std::printf("\n=== Reset (guarded) ===\n");
  sm.Dispatch(hsm::Event(Events::kReset));

  std::printf("\nIsInState(On): %s\n", sm.IsInState(on) ? "Yes" : "No");
  std::printf("IsInState(Idle): %s\n", sm.IsInState(idle) ? "Yes" : "No");
  std::printf("Current: %s\n", sm.current_state_name());

  return 0;
}
