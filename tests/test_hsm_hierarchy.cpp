#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>
#include <string>
#include <vector>

struct HsmCtx {
  std::vector<std::string> log;
};

namespace HsmEvents {
constexpr uint32_t kGo = 1;
constexpr uint32_t kBack = 2;
constexpr uint32_t kCross = 3;
}  // namespace HsmEvents

static void MakeState(hsm::State<HsmCtx>& s, const char* name_str) {
  s.set_on_entry([name_str](HsmCtx& c, const hsm::Event&) {
    c.log.push_back(std::string("enter_") + name_str);
  });
  s.set_on_exit([name_str](HsmCtx& c, const hsm::Event&) {
    c.log.push_back(std::string("exit_") + name_str);
  });
}

TEST_CASE("HSM parent-child entry ordering", "[hsm]") {
  HsmCtx ctx;
  hsm::State<HsmCtx> parent("Parent");
  hsm::State<HsmCtx> child("Child");
  child.set_parent(parent);

  MakeState(parent, "parent");
  MakeState(child, "child");

  hsm::StateMachine<HsmCtx> sm(child, ctx);

  // Entry order: root-to-leaf (parent first, then child)
  REQUIRE(ctx.log.size() == 2);
  REQUIRE(ctx.log[0] == "enter_parent");
  REQUIRE(ctx.log[1] == "enter_child");
}

TEST_CASE("HSM exit ordering leaf-to-root", "[hsm]") {
  HsmCtx ctx;
  hsm::State<HsmCtx> top("Top");
  hsm::State<HsmCtx> parent("Parent");
  hsm::State<HsmCtx> child("Child");
  hsm::State<HsmCtx> other("Other");

  parent.set_parent(top);
  child.set_parent(parent);

  MakeState(top, "top");
  MakeState(parent, "parent");
  MakeState(child, "child");
  MakeState(other, "other");

  // Transition from deep child to top-level other
  child.AddTransition(HsmEvents::kGo, other);

  hsm::StateMachine<HsmCtx> sm(child, ctx);
  ctx.log.clear();

  sm.Dispatch(hsm::Event(HsmEvents::kGo));

  // Exit order: child -> parent -> top (leaf-to-root up to LCA=nullptr)
  // Entry order: other
  REQUIRE(ctx.log[0] == "exit_child");
  REQUIRE(ctx.log[1] == "exit_parent");
  REQUIRE(ctx.log[2] == "exit_top");
  REQUIRE(ctx.log[3] == "enter_other");
}

TEST_CASE("HSM LCA transition between siblings", "[hsm]") {
  HsmCtx ctx;
  hsm::State<HsmCtx> parent("Parent");
  hsm::State<HsmCtx> child_a("ChildA");
  hsm::State<HsmCtx> child_b("ChildB");

  child_a.set_parent(parent);
  child_b.set_parent(parent);

  MakeState(parent, "parent");
  MakeState(child_a, "childA");
  MakeState(child_b, "childB");

  child_a.AddTransition(HsmEvents::kGo, child_b);

  hsm::StateMachine<HsmCtx> sm(child_a, ctx);
  ctx.log.clear();

  sm.Dispatch(hsm::Event(HsmEvents::kGo));

  // LCA is parent. Exit childA, enter childB. Parent not exited/entered.
  REQUIRE(ctx.log.size() == 2);
  REQUIRE(ctx.log[0] == "exit_childA");
  REQUIRE(ctx.log[1] == "enter_childB");
}

TEST_CASE("HSM event bubbles up to parent transition", "[hsm]") {
  HsmCtx ctx;
  hsm::State<HsmCtx> parent("Parent");
  hsm::State<HsmCtx> child("Child");
  hsm::State<HsmCtx> other("Other");

  child.set_parent(parent);
  // Transition defined on parent, not child
  parent.AddTransition(HsmEvents::kGo, other);

  hsm::StateMachine<HsmCtx> sm(child, ctx);

  bool handled = sm.Dispatch(hsm::Event(HsmEvents::kGo));
  REQUIRE(handled == true);
  REQUIRE(sm.current_state_name() == std::string("Other"));
}

TEST_CASE("HSM IsInState checks parent hierarchy", "[hsm]") {
  HsmCtx ctx;
  hsm::State<HsmCtx> parent("Parent");
  hsm::State<HsmCtx> child("Child");
  hsm::State<HsmCtx> other("Other");

  child.set_parent(parent);

  hsm::StateMachine<HsmCtx> sm(child, ctx);

  REQUIRE(sm.IsInState(child) == true);
  REQUIRE(sm.IsInState(parent) == true);
  REQUIRE(sm.IsInState(other) == false);
}

TEST_CASE("HSM cross-hierarchy transition", "[hsm]") {
  // Tree:  root -> branch_a -> leaf_a
  //        root -> branch_b -> leaf_b
  HsmCtx ctx;
  hsm::State<HsmCtx> root("Root");
  hsm::State<HsmCtx> branch_a("BranchA");
  hsm::State<HsmCtx> leaf_a("LeafA");
  hsm::State<HsmCtx> branch_b("BranchB");
  hsm::State<HsmCtx> leaf_b("LeafB");

  branch_a.set_parent(root);
  leaf_a.set_parent(branch_a);
  branch_b.set_parent(root);
  leaf_b.set_parent(branch_b);

  MakeState(root, "root");
  MakeState(branch_a, "branchA");
  MakeState(leaf_a, "leafA");
  MakeState(branch_b, "branchB");
  MakeState(leaf_b, "leafB");

  leaf_a.AddTransition(HsmEvents::kCross, leaf_b);

  hsm::StateMachine<HsmCtx> sm(leaf_a, ctx);
  ctx.log.clear();

  sm.Dispatch(hsm::Event(HsmEvents::kCross));

  // LCA = root. Exit: leafA, branchA. Enter: branchB, leafB.
  REQUIRE(ctx.log.size() == 4);
  REQUIRE(ctx.log[0] == "exit_leafA");
  REQUIRE(ctx.log[1] == "exit_branchA");
  REQUIRE(ctx.log[2] == "enter_branchB");
  REQUIRE(ctx.log[3] == "enter_leafB");
}

TEST_CASE("HSM three-level deep hierarchy", "[hsm]") {
  HsmCtx ctx;
  hsm::State<HsmCtx> l0("L0");
  hsm::State<HsmCtx> l1("L1");
  hsm::State<HsmCtx> l2("L2");
  hsm::State<HsmCtx> l3("L3");

  l1.set_parent(l0);
  l2.set_parent(l1);
  l3.set_parent(l2);

  MakeState(l0, "l0");
  MakeState(l1, "l1");
  MakeState(l2, "l2");
  MakeState(l3, "l3");

  hsm::StateMachine<HsmCtx> sm(l3, ctx);

  // Entry from root to leaf: l0, l1, l2, l3
  REQUIRE(ctx.log.size() == 4);
  REQUIRE(ctx.log[0] == "enter_l0");
  REQUIRE(ctx.log[1] == "enter_l1");
  REQUIRE(ctx.log[2] == "enter_l2");
  REQUIRE(ctx.log[3] == "enter_l3");
}
