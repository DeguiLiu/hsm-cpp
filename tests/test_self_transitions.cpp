#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>
#include <vector>

struct SelfCtx {
  std::vector<std::string> log;
};

TEST_CASE("Self-transition triggers exit then entry", "[self]") {
  SelfCtx ctx;
  hsm::State<SelfCtx> a("A");

  a.set_on_entry([](SelfCtx& c, const hsm::Event&) {
        c.log.push_back("entry");
      })
      .set_on_exit([](SelfCtx& c, const hsm::Event&) {
        c.log.push_back("exit");
      })
      .AddTransition(1, a);  // Self-transition

  hsm::StateMachine<SelfCtx> sm(a, ctx);
  ctx.log.clear();

  sm.Dispatch(hsm::Event(1));

  REQUIRE(ctx.log.size() == 2);
  REQUIRE(ctx.log[0] == "exit");
  REQUIRE(ctx.log[1] == "entry");
  REQUIRE(sm.current_state_name() == std::string("A"));
}

TEST_CASE("Self-transition with action", "[self]") {
  SelfCtx ctx;
  hsm::State<SelfCtx> a("A");

  a.AddTransition(1, a, [](SelfCtx& c, const hsm::Event&) {
    c.log.push_back("action");
  });

  hsm::StateMachine<SelfCtx> sm(a, ctx);
  ctx.log.clear();

  sm.Dispatch(hsm::Event(1));

  // Action first, then exit+entry
  REQUIRE(ctx.log[0] == "action");
}

TEST_CASE("Self-transition updates context", "[self]") {
  struct CountCtx { int count = 0; };
  CountCtx ctx;
  hsm::State<CountCtx> a("A");

  a.AddTransition(1, a, [](CountCtx& c, const hsm::Event&) { c.count++; });

  hsm::StateMachine<CountCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));
  sm.Dispatch(hsm::Event(1));
  sm.Dispatch(hsm::Event(1));

  REQUIRE(ctx.count == 3);
}
