#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>
#include <vector>

struct FlatCtx {
  std::vector<std::string> log;
};

namespace FlatEvents {
constexpr uint32_t kStart = 1;
constexpr uint32_t kStop = 2;
constexpr uint32_t kReset = 3;
}  // namespace FlatEvents

TEST_CASE("Simple two-state transition", "[flat]") {
  FlatCtx ctx;
  hsm::State<FlatCtx> idle("Idle");
  hsm::State<FlatCtx> running("Running");

  idle.set_on_entry([](FlatCtx& c, const hsm::Event&) {
        c.log.push_back("enter_idle");
      })
      .set_on_exit([](FlatCtx& c, const hsm::Event&) {
        c.log.push_back("exit_idle");
      })
      .AddTransition(FlatEvents::kStart, running);

  running.set_on_entry([](FlatCtx& c, const hsm::Event&) {
             c.log.push_back("enter_running");
           })
         .set_on_exit([](FlatCtx& c, const hsm::Event&) {
             c.log.push_back("exit_running");
           })
         .AddTransition(FlatEvents::kStop, idle);

  hsm::StateMachine<FlatCtx> sm(idle, ctx);

  // Initial entry
  REQUIRE(ctx.log.size() == 1);
  REQUIRE(ctx.log[0] == "enter_idle");

  ctx.log.clear();
  sm.Dispatch(hsm::Event(FlatEvents::kStart));

  REQUIRE(sm.current_state_name() == std::string("Running"));
  REQUIRE(ctx.log.size() == 2);
  REQUIRE(ctx.log[0] == "exit_idle");
  REQUIRE(ctx.log[1] == "enter_running");
}

TEST_CASE("Three-state cycle A->B->C->A", "[flat]") {
  FlatCtx ctx;
  hsm::State<FlatCtx> a("A");
  hsm::State<FlatCtx> b("B");
  hsm::State<FlatCtx> c("C");

  a.AddTransition(1, b);
  b.AddTransition(2, c);
  c.AddTransition(3, a);

  hsm::StateMachine<FlatCtx> sm(a, ctx);
  REQUIRE(sm.current_state_name() == std::string("A"));

  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.current_state_name() == std::string("B"));

  sm.Dispatch(hsm::Event(2));
  REQUIRE(sm.current_state_name() == std::string("C"));

  sm.Dispatch(hsm::Event(3));
  REQUIRE(sm.current_state_name() == std::string("A"));
}

TEST_CASE("Transition action is executed", "[flat]") {
  FlatCtx ctx;
  hsm::State<FlatCtx> a("A");
  hsm::State<FlatCtx> b("B");

  a.AddTransition(1, b, [](FlatCtx& c, const hsm::Event&) {
    c.log.push_back("action_a_to_b");
  });

  hsm::StateMachine<FlatCtx> sm(a, ctx);
  ctx.log.clear();

  sm.Dispatch(hsm::Event(1));

  // Action should be executed before exit/entry
  REQUIRE(ctx.log.size() >= 1);
  REQUIRE(ctx.log[0] == "action_a_to_b");
}

TEST_CASE("Unhandled event returns false", "[flat]") {
  FlatCtx ctx;
  hsm::State<FlatCtx> a("A");
  hsm::StateMachine<FlatCtx> sm(a, ctx);

  bool handled = sm.Dispatch(hsm::Event(999));
  REQUIRE(handled == false);
  REQUIRE(sm.current_state_name() == std::string("A"));
}

TEST_CASE("Unhandled event handler is called", "[flat]") {
  FlatCtx ctx;
  hsm::State<FlatCtx> a("A");
  hsm::StateMachine<FlatCtx> sm(a, ctx);

  bool hook_called = false;
  sm.set_unhandled_event_handler(
      [&](FlatCtx&, const hsm::Event& e) {
        hook_called = true;
        REQUIRE(e.id() == 999);
      });

  sm.Dispatch(hsm::Event(999));
  REQUIRE(hook_called == true);
}
