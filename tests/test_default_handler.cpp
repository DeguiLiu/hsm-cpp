#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>
#include <vector>

struct DhCtx {
  std::vector<std::string> log;
};

TEST_CASE("Default handler called when no transition matches", "[default]") {
  DhCtx ctx;
  hsm::State<DhCtx> a("A");

  a.set_default_handler([](DhCtx& c, const hsm::Event& e) -> bool {
    c.log.push_back("default_" + std::to_string(e.id()));
    return true;
  });

  hsm::StateMachine<DhCtx> sm(a, ctx);
  bool handled = sm.Dispatch(hsm::Event(99));

  REQUIRE(handled == true);
  REQUIRE(ctx.log.size() == 1);
  REQUIRE(ctx.log[0] == "default_99");
}

TEST_CASE("Default handler returning false propagates to unhandled", "[default]") {
  DhCtx ctx;
  hsm::State<DhCtx> a("A");
  bool unhandled_called = false;

  a.set_default_handler([](DhCtx&, const hsm::Event&) -> bool {
    return false;
  });

  hsm::StateMachine<DhCtx> sm(a, ctx);
  sm.set_unhandled_event_handler(
      [&](DhCtx&, const hsm::Event&) { unhandled_called = true; });

  sm.Dispatch(hsm::Event(99));
  REQUIRE(unhandled_called == true);
}

TEST_CASE("Default handler bubbles up in HSM", "[default]") {
  DhCtx ctx;
  hsm::State<DhCtx> parent("Parent");
  hsm::State<DhCtx> child("Child");

  child.set_parent(parent);

  // Child has no default handler, parent does
  parent.set_default_handler([](DhCtx& c, const hsm::Event&) -> bool {
    c.log.push_back("parent_default");
    return true;
  });

  hsm::StateMachine<DhCtx> sm(child, ctx);
  bool handled = sm.Dispatch(hsm::Event(99));

  REQUIRE(handled == true);
  REQUIRE(ctx.log.size() == 1);
  REQUIRE(ctx.log[0] == "parent_default");
}

TEST_CASE("Default handler child handles before parent", "[default]") {
  DhCtx ctx;
  hsm::State<DhCtx> parent("Parent");
  hsm::State<DhCtx> child("Child");

  child.set_parent(parent);

  child.set_default_handler([](DhCtx& c, const hsm::Event&) -> bool {
    c.log.push_back("child_default");
    return true;
  });
  parent.set_default_handler([](DhCtx& c, const hsm::Event&) -> bool {
    c.log.push_back("parent_default");
    return true;
  });

  hsm::StateMachine<DhCtx> sm(child, ctx);
  sm.Dispatch(hsm::Event(99));

  // Child's handler should be called, not parent's
  REQUIRE(ctx.log.size() == 1);
  REQUIRE(ctx.log[0] == "child_default");
}

TEST_CASE("Transition takes priority over default handler", "[default]") {
  DhCtx ctx;
  hsm::State<DhCtx> a("A");
  hsm::State<DhCtx> b("B");

  a.AddTransition(1, b);
  a.set_default_handler([](DhCtx& c, const hsm::Event&) -> bool {
    c.log.push_back("should_not_be_called");
    return true;
  });

  hsm::StateMachine<DhCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));

  REQUIRE(sm.current_state_name() == std::string("B"));
  REQUIRE(ctx.log.empty());
}
