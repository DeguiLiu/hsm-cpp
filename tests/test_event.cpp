#include <catch2/catch.hpp>
#include <hsm/state_machine.hpp>

TEST_CASE("Event construction and ID", "[event]") {
  hsm::Event e(42U);
  REQUIRE(e.id() == 42U);
}

TEST_CASE("Event constexpr construction", "[event]") {
  constexpr hsm::Event e(100U);
  static_assert(e.id() == 100U, "Event ID mismatch");
  REQUIRE(e.id() == 100U);
}

TEST_CASE("Event zero ID", "[event]") {
  hsm::Event e(0U);
  REQUIRE(e.id() == 0U);
}
