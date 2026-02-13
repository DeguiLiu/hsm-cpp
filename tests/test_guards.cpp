#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>

struct GuardCtx {
  int counter = 0;
  bool allow = true;
};

TEST_CASE("Guard allows transition when true", "[guard]") {
  GuardCtx ctx;
  ctx.allow = true;

  hsm::State<GuardCtx> a("A");
  hsm::State<GuardCtx> b("B");

  a.AddTransition(1, b,
      [](const GuardCtx& c, const hsm::Event&) { return c.allow; },
      [](GuardCtx& c, const hsm::Event&) { c.counter++; });

  hsm::StateMachine<GuardCtx> sm(a, ctx);
  bool handled = sm.Dispatch(hsm::Event(1));

  REQUIRE(handled == true);
  REQUIRE(sm.current_state_name() == std::string("B"));
  REQUIRE(ctx.counter == 1);
}

TEST_CASE("Guard blocks transition when false", "[guard]") {
  GuardCtx ctx;
  ctx.allow = false;

  hsm::State<GuardCtx> a("A");
  hsm::State<GuardCtx> b("B");

  a.AddTransition(1, b,
      [](const GuardCtx& c, const hsm::Event&) { return c.allow; },
      [](GuardCtx& c, const hsm::Event&) { c.counter++; });

  hsm::StateMachine<GuardCtx> sm(a, ctx);
  bool handled = sm.Dispatch(hsm::Event(1));

  REQUIRE(handled == false);
  REQUIRE(sm.current_state_name() == std::string("A"));
  REQUIRE(ctx.counter == 0);
}

TEST_CASE("Multiple guarded transitions - first match wins", "[guard]") {
  GuardCtx ctx;
  ctx.counter = 5;

  hsm::State<GuardCtx> a("A");
  hsm::State<GuardCtx> b("B");
  hsm::State<GuardCtx> c("C");

  // First guard: counter < 3 -> go to B
  a.AddTransition(1, b,
      [](const GuardCtx& c, const hsm::Event&) { return c.counter < 3; },
      nullptr);

  // Second guard: counter >= 3 -> go to C
  a.AddTransition(1, c,
      [](const GuardCtx& c, const hsm::Event&) { return c.counter >= 3; },
      nullptr);

  hsm::StateMachine<GuardCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));

  // counter=5, first guard fails, second guard passes -> C
  REQUIRE(sm.current_state_name() == std::string("C"));
}

TEST_CASE("Guard with event ID check", "[guard]") {
  GuardCtx ctx;

  hsm::State<GuardCtx> a("A");
  hsm::State<GuardCtx> b("B");

  a.AddTransition(1, b,
      [](const GuardCtx&, const hsm::Event& e) { return e.id() == 1; },
      nullptr);

  hsm::StateMachine<GuardCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.current_state_name() == std::string("B"));
}

TEST_CASE("No guard means always pass", "[guard]") {
  GuardCtx ctx;

  hsm::State<GuardCtx> a("A");
  hsm::State<GuardCtx> b("B");

  a.AddTransition(1, b);  // no guard, no action

  hsm::StateMachine<GuardCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.current_state_name() == std::string("B"));
}
