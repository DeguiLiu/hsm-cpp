#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>
#include <vector>

struct InternalCtx {
  std::vector<std::string> log;
  int action_count = 0;
};

TEST_CASE("Internal transition does not change state", "[internal]") {
  InternalCtx ctx;
  hsm::State<InternalCtx> a("A");

  a.AddInternalTransition(1,
      [](InternalCtx& c, const hsm::Event&) { c.action_count++; });

  hsm::StateMachine<InternalCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));

  REQUIRE(sm.current_state_name() == std::string("A"));
  REQUIRE(ctx.action_count == 1);
}

TEST_CASE("Internal transition does not trigger entry/exit", "[internal]") {
  InternalCtx ctx;
  hsm::State<InternalCtx> a("A");

  a.set_on_entry([](InternalCtx& c, const hsm::Event&) {
        c.log.push_back("entry");
      })
      .set_on_exit([](InternalCtx& c, const hsm::Event&) {
        c.log.push_back("exit");
      })
      .AddInternalTransition(1, [](InternalCtx& c, const hsm::Event&) {
        c.log.push_back("action");
      });

  hsm::StateMachine<InternalCtx> sm(a, ctx);
  ctx.log.clear();  // Clear initial entry

  sm.Dispatch(hsm::Event(1));

  // Only action, no entry/exit
  REQUIRE(ctx.log.size() == 1);
  REQUIRE(ctx.log[0] == "action");
}

TEST_CASE("Guarded internal transition", "[internal]") {
  InternalCtx ctx;
  ctx.action_count = 0;

  hsm::State<InternalCtx> a("A");
  a.AddInternalTransition(1,
      [](const InternalCtx& c, const hsm::Event&) {
        return c.action_count < 2;
      },
      [](InternalCtx& c, const hsm::Event&) { c.action_count++; });

  hsm::StateMachine<InternalCtx> sm(a, ctx);

  REQUIRE(sm.Dispatch(hsm::Event(1)) == true);
  REQUIRE(ctx.action_count == 1);

  REQUIRE(sm.Dispatch(hsm::Event(1)) == true);
  REQUIRE(ctx.action_count == 2);

  // Guard now blocks (action_count >= 2)
  REQUIRE(sm.Dispatch(hsm::Event(1)) == false);
  REQUIRE(ctx.action_count == 2);
}

TEST_CASE("Internal transition coexists with external", "[internal]") {
  InternalCtx ctx;
  hsm::State<InternalCtx> a("A");
  hsm::State<InternalCtx> b("B");

  // Event 1: internal action
  a.AddInternalTransition(1,
      [](InternalCtx& c, const hsm::Event&) { c.action_count++; });
  // Event 2: external transition
  a.AddTransition(2, b);

  hsm::StateMachine<InternalCtx> sm(a, ctx);

  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.current_state_name() == std::string("A"));
  REQUIRE(ctx.action_count == 1);

  sm.Dispatch(hsm::Event(2));
  REQUIRE(sm.current_state_name() == std::string("B"));
}
