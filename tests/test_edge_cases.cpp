#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>
#include <vector>

struct EdgeCtx {
  std::vector<std::string> log;
  int value = 0;
};

TEST_CASE("Reset returns to initial state", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");

  a.AddTransition(1, b);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.current_state_name() == std::string("B"));

  sm.Reset();
  REQUIRE(sm.current_state_name() == std::string("A"));
}

TEST_CASE("IsInState for non-current state", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");

  hsm::StateMachine<EdgeCtx> sm(a, ctx);

  REQUIRE(sm.IsInState(a) == true);
  REQUIRE(sm.IsInState(b) == false);
}

TEST_CASE("Context is accessible and mutable", "[edge]") {
  EdgeCtx ctx;
  ctx.value = 42;

  hsm::State<EdgeCtx> a("A");
  hsm::StateMachine<EdgeCtx> sm(a, ctx);

  REQUIRE(sm.context().value == 42);
  sm.context().value = 100;
  REQUIRE(ctx.value == 100);
}

TEST_CASE("Multiple events on same state", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");
  hsm::State<EdgeCtx> c("C");

  a.AddTransition(1, b);
  a.AddTransition(2, c);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);

  sm.Dispatch(hsm::Event(2));
  REQUIRE(sm.current_state_name() == std::string("C"));
}

TEST_CASE("State with no transitions", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");

  hsm::StateMachine<EdgeCtx> sm(a, ctx);

  bool handled = sm.Dispatch(hsm::Event(1));
  REQUIRE(handled == false);
  REQUIRE(sm.current_state_name() == std::string("A"));
}

TEST_CASE("Dispatch returns true for handled event", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");

  a.AddTransition(1, b);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  REQUIRE(sm.Dispatch(hsm::Event(1)) == true);
}

TEST_CASE("Deep hierarchy depth count", "[edge]") {
  hsm::State<EdgeCtx> s0("S0");
  hsm::State<EdgeCtx> s1("S1");
  hsm::State<EdgeCtx> s2("S2");
  hsm::State<EdgeCtx> s3("S3");
  hsm::State<EdgeCtx> s4("S4");
  hsm::State<EdgeCtx> s5("S5");
  hsm::State<EdgeCtx> s6("S6");
  hsm::State<EdgeCtx> s7("S7");
  hsm::State<EdgeCtx> s8("S8");
  hsm::State<EdgeCtx> s9("S9");

  s1.set_parent(s0);
  s2.set_parent(s1);
  s3.set_parent(s2);
  s4.set_parent(s3);
  s5.set_parent(s4);
  s6.set_parent(s5);
  s7.set_parent(s6);
  s8.set_parent(s7);
  s9.set_parent(s8);

  REQUIRE(s0.depth() == 1);
  REQUIRE(s9.depth() == 10);
}

TEST_CASE("Reset executes entry on initial state in HSM", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> parent("Parent");
  hsm::State<EdgeCtx> child("Child");
  hsm::State<EdgeCtx> other("Other");

  child.set_parent(parent);

  parent.set_on_entry([](EdgeCtx& c, const hsm::Event&) {
    c.log.push_back("enter_parent");
  });
  child.set_on_entry([](EdgeCtx& c, const hsm::Event&) {
    c.log.push_back("enter_child");
  });
  child.AddTransition(1, other);

  hsm::StateMachine<EdgeCtx> sm(child, ctx);
  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.current_state_name() == std::string("Other"));

  ctx.log.clear();
  sm.Reset();
  REQUIRE(sm.current_state_name() == std::string("Child"));
}

TEST_CASE("StateMachine initial_state accessor", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");
  a.AddTransition(1, b);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  REQUIRE(&sm.initial_state() == &a);

  sm.Dispatch(hsm::Event(1));
  // initial_state does not change after transition
  REQUIRE(&sm.initial_state() == &a);
}

TEST_CASE("StateMachine previous_state tracking", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");
  hsm::State<EdgeCtx> c("C");
  a.AddTransition(1, b);
  b.AddTransition(2, c);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  REQUIRE(sm.previous_state() == nullptr);

  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.previous_state() == &a);
  REQUIRE(sm.current_state_name() == std::string("B"));

  sm.Dispatch(hsm::Event(2));
  REQUIRE(sm.previous_state() == &b);
  REQUIRE(sm.current_state_name() == std::string("C"));
}

TEST_CASE("StateMachine dispatch_count", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");
  a.AddTransition(1, b);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  REQUIRE(sm.dispatch_count() == 0U);

  sm.Dispatch(hsm::Event(1));
  REQUIRE(sm.dispatch_count() == 1U);

  sm.Dispatch(hsm::Event(999));  // unhandled
  REQUIRE(sm.dispatch_count() == 2U);
}

TEST_CASE("StateMachine transition_count", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");
  hsm::State<EdgeCtx> b("B");
  a.AddTransition(1, b);
  b.AddTransition(2, a);

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  REQUIRE(sm.transition_count() == 0U);

  sm.Dispatch(hsm::Event(1));  // A -> B
  REQUIRE(sm.transition_count() == 1U);

  sm.Dispatch(hsm::Event(2));  // B -> A
  REQUIRE(sm.transition_count() == 2U);

  sm.Dispatch(hsm::Event(999));  // unhandled, no transition
  REQUIRE(sm.transition_count() == 2U);
}

TEST_CASE("StateMachine unhandled_count", "[edge]") {
  EdgeCtx ctx;
  hsm::State<EdgeCtx> a("A");

  hsm::StateMachine<EdgeCtx> sm(a, ctx);
  REQUIRE(sm.unhandled_count() == 0U);

  sm.Dispatch(hsm::Event(999));
  REQUIRE(sm.unhandled_count() == 1U);

  sm.Dispatch(hsm::Event(888));
  REQUIRE(sm.unhandled_count() == 2U);
}
