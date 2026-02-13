#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>

struct TestCtx {
  int value = 0;
};

TEST_CASE("State default construction", "[state]") {
  hsm::State<TestCtx> s;
  REQUIRE(std::string(s.name()) == "");
  REQUIRE(s.parent() == nullptr);
  REQUIRE(s.has_parent() == false);
  REQUIRE(s.has_default_handler() == false);
  REQUIRE(s.has_entry_action() == false);
  REQUIRE(s.has_exit_action() == false);
  REQUIRE(s.transition_count() == 0U);
}

TEST_CASE("State named construction", "[state]") {
  hsm::State<TestCtx> s("Idle");
  REQUIRE(std::string(s.name()) == "Idle");
}

TEST_CASE("State parent relationship", "[state]") {
  hsm::State<TestCtx> parent("Parent");
  hsm::State<TestCtx> child("Child");
  child.set_parent(parent);

  REQUIRE(child.has_parent() == true);
  REQUIRE(child.parent() == &parent);
  REQUIRE(parent.has_parent() == false);
}

TEST_CASE("State depth calculation", "[state]") {
  hsm::State<TestCtx> root("Root");
  hsm::State<TestCtx> child("Child");
  hsm::State<TestCtx> grandchild("Grandchild");

  child.set_parent(root);
  grandchild.set_parent(child);

  REQUIRE(root.depth() == 1);
  REQUIRE(child.depth() == 2);
  REQUIRE(grandchild.depth() == 3);
}

TEST_CASE("State entry action", "[state]") {
  hsm::State<TestCtx> s("S");
  int called = 0;
  s.set_on_entry([&](TestCtx&, const hsm::Event&) { ++called; });

  TestCtx ctx;
  hsm::Event e(1);
  s.ExecuteEntry(ctx, e);
  REQUIRE(called == 1);
}

TEST_CASE("State exit action", "[state]") {
  hsm::State<TestCtx> s("S");
  int called = 0;
  s.set_on_exit([&](TestCtx&, const hsm::Event&) { ++called; });

  TestCtx ctx;
  hsm::Event e(1);
  s.ExecuteExit(ctx, e);
  REQUIRE(called == 1);
}

TEST_CASE("State no entry/exit action is safe", "[state]") {
  hsm::State<TestCtx> s("S");
  TestCtx ctx;
  hsm::Event e(1);
  // Should not crash
  s.ExecuteEntry(ctx, e);
  s.ExecuteExit(ctx, e);
  REQUIRE(true);
}

TEST_CASE("State fluent API chaining", "[state]") {
  hsm::State<TestCtx> parent("P");
  hsm::State<TestCtx> target("T");
  hsm::State<TestCtx> s("S");

  auto& result = s.set_parent(parent)
                    .set_on_entry([](TestCtx&, const hsm::Event&) {})
                    .set_on_exit([](TestCtx&, const hsm::Event&) {})
                    .AddTransition(1, target);

  REQUIRE(&result == &s);
  REQUIRE(s.has_parent() == true);
  REQUIRE(s.has_entry_action() == true);
  REQUIRE(s.has_exit_action() == true);
  REQUIRE(s.transition_count() == 1U);
}

TEST_CASE("State transition_count tracks additions", "[state]") {
  hsm::State<TestCtx> s("S");
  hsm::State<TestCtx> t1("T1");
  hsm::State<TestCtx> t2("T2");

  REQUIRE(s.transition_count() == 0U);
  s.AddTransition(1, t1);
  REQUIRE(s.transition_count() == 1U);
  s.AddTransition(2, t2);
  REQUIRE(s.transition_count() == 2U);
  s.AddInternalTransition(3, [](TestCtx&, const hsm::Event&) {});
  REQUIRE(s.transition_count() == 3U);
}
