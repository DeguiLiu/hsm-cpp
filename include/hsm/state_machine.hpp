/**
 * @file state_machine.hpp
 * @brief Lightweight C++14 header-only hierarchical state machine (HSM).
 * @version 1.0.0
 *
 * Design principles:
 * - Template for type-safe user context (no void* casting)
 * - const char* for state names (zero heap allocation)
 * - std::function for flexible callbacks
 * - Minimal inheritance, maximum composition
 * - -fno-exceptions, -fno-rtti compatible
 *
 * MISRA C++ Compliance:
 * - Rule 5-0-13: Explicit boolean comparisons
 * - Rule 6-3-1: All if statements have braces
 * - Rule 12-8-1: Copy operations properly defined
 *
 * Naming convention (Google C++ Style Guide):
 * - Accessors: lowercase (e.g., id(), name(), parent())
 * - Mutators: set_xxx() (e.g., set_parent(), set_on_entry())
 * - Regular functions: PascalCase (e.g., Dispatch(), Reset())
 */

#ifndef HSM_STATE_MACHINE_HPP_
#define HSM_STATE_MACHINE_HPP_

#include <cassert>
#include <cstdint>

#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

namespace hsm {

// ============================================================================
// Event System
// ============================================================================

/**
 * @brief Event class - simple value type.
 *
 * Events are identified by a uint32_t ID. They are lightweight value types
 * intended to be passed by const reference. Event-specific data should be
 * passed through the Context object (template parameter of State/StateMachine).
 */
class Event final {
 public:
  explicit constexpr Event(uint32_t id) noexcept : id_(id) {}

  /** @brief Get event identifier. */
  constexpr uint32_t id() const noexcept { return id_; }

 private:
  uint32_t id_;
};

// ============================================================================
// Internal utilities
// ============================================================================

namespace detail {

/** @brief Dummy event used for initial state entry. */
inline const Event& DummyEvent() noexcept {
  static const Event kDummyEvent(0U);
  return kDummyEvent;
}

}  // namespace detail

/**
 * @brief Transition type enumeration.
 */
enum class TransitionType : uint8_t {
  kExternal = 0, /**< Exit source, execute action, enter target */
  kInternal      /**< Execute action only, no state change */
};

// Forward declaration
template <typename Context>
class StateMachine;

// ============================================================================
// State
// ============================================================================

/**
 * @brief State class template.
 * @tparam Context User-defined context type for type-safe data access.
 *
 * States are configured using a fluent builder API. Each state can have:
 * - Entry/exit actions executed on state transitions
 * - A transition table mapping events to target states
 * - Guard conditions to conditionally allow transitions
 * - A default handler for events not matched by transitions (HSM bubbling)
 * - A parent state for hierarchical nesting
 */
template <typename Context>
class State final {
 public:
  using ActionFn = std::function<void(Context&, const Event&)>;
  using GuardFn = std::function<bool(const Context&, const Event&)>;
  using DefaultHandlerFn = std::function<bool(Context&, const Event&)>;

  /**
   * @brief Transition definition.
   */
  struct Transition {
    uint32_t event_id;
    State* target;  // nullptr for internal transitions
    GuardFn guard;
    ActionFn action;
    TransitionType type;

    Transition(uint32_t id, State* tgt, GuardFn g, ActionFn a, TransitionType t)
        : event_id(id), target(tgt), guard(std::move(g)),
          action(std::move(a)), type(t) {}
  };

  /**
   * @brief Construct a state with an optional name.
   * @param name State name for debugging (must be a string literal or
   *             pointer with static lifetime).
   */
  explicit State(const char* name = "") noexcept : name_(name) {}

  // Non-copyable, movable
  State(const State&) = delete;
  State& operator=(const State&) = delete;
  State(State&&) noexcept = default;
  State& operator=(State&&) noexcept = default;

  // --- Configuration API (Mutators: set_xxx) ---

  /** @brief Set the parent (super) state for hierarchical nesting. */
  State& set_parent(State& parent) noexcept {
    parent_ = &parent;
    return *this;
  }

  /** @brief Set the action executed upon entering this state. */
  State& set_on_entry(ActionFn action) {
    entry_action_ = std::move(action);
    return *this;
  }

  /** @brief Set the action executed upon exiting this state. */
  State& set_on_exit(ActionFn action) {
    exit_action_ = std::move(action);
    return *this;
  }

  /**
   * @brief Set a default event handler for this state (HSM parent handler).
   *
   * This handler is called when an event is not handled by specific
   * transitions. In HSM, parent states typically define this to handle events
   * that child states don't handle.
   *
   * @param handler Function to handle unmatched events, returns true if handled.
   */
  State& set_default_handler(DefaultHandlerFn handler) {
    default_event_handler_ = std::move(handler);
    return *this;
  }

  // --- Transition API (Regular functions: PascalCase) ---

  /** @brief Add an external transition triggered by event_id. */
  State& AddTransition(uint32_t event_id, State& target,
                        ActionFn action = nullptr) {
    transitions_.emplace_back(event_id, &target, nullptr, std::move(action),
                              TransitionType::kExternal);
    return *this;
  }

  /** @brief Add a guarded external transition. */
  State& AddTransition(uint32_t event_id, State& target, GuardFn guard,
                        ActionFn action) {
    transitions_.emplace_back(event_id, &target, std::move(guard),
                              std::move(action), TransitionType::kExternal);
    return *this;
  }

  /** @brief Add an internal transition (action only, no state change). */
  State& AddInternalTransition(uint32_t event_id, ActionFn action) {
    transitions_.emplace_back(event_id, nullptr, nullptr, std::move(action),
                              TransitionType::kInternal);
    return *this;
  }

  /** @brief Add a guarded internal transition. */
  State& AddInternalTransition(uint32_t event_id, GuardFn guard,
                                ActionFn action) {
    transitions_.emplace_back(event_id, nullptr, std::move(guard),
                              std::move(action), TransitionType::kInternal);
    return *this;
  }

  // --- Query API (Accessors: lowercase) ---

  /** @brief Get state name. */
  const char* name() const noexcept { return name_; }

  /** @brief Get parent state pointer, nullptr if root. */
  State* parent() const noexcept { return parent_; }

  /** @brief Check if this state has a parent. */
  bool has_parent() const noexcept { return parent_ != nullptr; }

  /** @brief Check if this state has a default handler. */
  bool has_default_handler() const noexcept {
    return default_event_handler_ != nullptr;
  }

  /** @brief Check if this state has an entry action. */
  bool has_entry_action() const noexcept { return entry_action_ != nullptr; }

  /** @brief Check if this state has an exit action. */
  bool has_exit_action() const noexcept { return exit_action_ != nullptr; }

  /**
   * @brief Get the depth of this state in the hierarchy.
   * @return Depth count (1 for root, 2 for child of root, etc.)
   */
  uint8_t depth() const noexcept {
    uint8_t d = 0U;
    for (const State* s = this; s != nullptr; s = s->parent_) {
      ++d;
      if (d >= kMaxSafeDepth) {
        break;
      }
    }
    return d;
  }

  /** @brief Get the number of transitions configured on this state. */
  size_t transition_count() const noexcept { return transitions_.size(); }

  // --- Internal API (used by StateMachine) ---

  /** @brief Execute entry action if set. */
  void ExecuteEntry(Context& ctx, const Event& event) const noexcept {
    if (entry_action_ != nullptr) {
      entry_action_(ctx, event);
    }
  }

  /** @brief Execute exit action if set. */
  void ExecuteExit(Context& ctx, const Event& event) const noexcept {
    if (exit_action_ != nullptr) {
      exit_action_(ctx, event);
    }
  }

  /**
   * @brief Find the first matching transition for the given event.
   * @return Pointer to matching transition, or nullptr if none found.
   */
  const Transition* FindTransition(const Context& ctx,
                                   const Event& event) const noexcept {
    for (const auto& t : transitions_) {
      if (t.event_id == event.id()) {
        if (t.guard != nullptr) {
          if (t.guard(ctx, event) == true) {
            return &t;
          }
        } else {
          return &t;
        }
      }
    }
    return nullptr;
  }

  /**
   * @brief Try to handle event with default handler (HSM parent handler).
   * @return true if event was handled by default handler.
   */
  bool TryDefaultHandler(Context& ctx, const Event& event) const noexcept {
    if (default_event_handler_ != nullptr) {
      return default_event_handler_(ctx, event);
    }
    return false;
  }

 private:
  static constexpr uint8_t kMaxSafeDepth = 32U;

  const char* name_ = "";
  State* parent_ = nullptr;
  ActionFn entry_action_;
  ActionFn exit_action_;
  std::vector<Transition> transitions_;
  DefaultHandlerFn default_event_handler_;
};

// ============================================================================
// StateMachine
// ============================================================================

/**
 * @brief Hierarchical State Machine template.
 * @tparam Context User-defined context type.
 *
 * The state machine manages state transitions, executing entry/exit actions
 * and transition actions in the correct order. It supports hierarchical states
 * with LCA (Lowest Common Ancestor) based transition paths.
 *
 * Event dispatch bubbles up through the state hierarchy:
 * 1. Try specific transitions from current state to root
 * 2. Try default handlers from current state to root
 * 3. Call unhandled event handler if set
 */
template <typename Context>
class StateMachine final {
 public:
  using StateType = State<Context>;
  using UnhandledEventFn = std::function<void(Context&, const Event&)>;

  /**
   * @brief Construct a state machine.
   * @param initial_state The initial state to enter.
   * @param context Reference to user context (must outlive the state machine).
   * @param max_depth Maximum hierarchy depth (used for entry path buffer).
   */
  explicit StateMachine(StateType& initial_state, Context& context,
                        uint32_t max_depth = 16U)
      : current_state_(&initial_state),
        previous_state_(nullptr),
        initial_state_(&initial_state),
        context_(context),
        max_depth_(max_depth),
        dispatch_count_(0U),
        transition_count_(0U),
        unhandled_count_(0U) {
    entry_path_.reserve(max_depth);
    EnterInitialState();
  }

  // Non-copyable, movable
  StateMachine(const StateMachine&) = delete;
  StateMachine& operator=(const StateMachine&) = delete;
  StateMachine(StateMachine&&) noexcept = default;
  StateMachine& operator=(StateMachine&&) noexcept = default;

  // --- Public API (Regular functions: PascalCase) ---

  /**
   * @brief Dispatch an event to the state machine.
   * @param event The event to process.
   * @return true if the event was handled, false otherwise.
   */
  bool Dispatch(const Event& event) noexcept {
    ++dispatch_count_;

    // Phase 1: Bubble up through hierarchy - try specific transitions
    for (StateType* s = current_state_; s != nullptr; s = s->parent()) {
      const typename StateType::Transition* t =
          s->FindTransition(context_, event);
      if (t != nullptr) {
        ExecuteTransition(*t, event);
        return true;
      }
    }

    // Phase 2: Bubble up again - try default event handlers
    for (StateType* s = current_state_; s != nullptr; s = s->parent()) {
      if (s->TryDefaultHandler(context_, event)) {
        return true;
      }
    }

    // Phase 3: Unhandled
    ++unhandled_count_;
    if (unhandled_event_fn_ != nullptr) {
      unhandled_event_fn_(context_, event);
    }
    return false;
  }

  /** @brief Reset the state machine to its initial state. */
  void Reset() noexcept { TransitionTo(*initial_state_, nullptr); }

  /**
   * @brief Check if the current state is a specific state or a child of it.
   * @param state The state to check against.
   * @return true if currently in the given state or one of its descendants.
   */
  bool IsInState(const StateType& state) const noexcept {
    for (const StateType* s = current_state_; s != nullptr; s = s->parent()) {
      if (s == &state) {
        return true;
      }
    }
    return false;
  }

  // --- Accessors (lowercase) ---

  /** @brief Get current state reference. */
  StateType& current_state() const noexcept { return *current_state_; }

  /** @brief Get current state name. */
  const char* current_state_name() const noexcept {
    return current_state_->name();
  }

  /** @brief Get initial state reference. */
  StateType& initial_state() const noexcept { return *initial_state_; }

  /** @brief Get previous state pointer, nullptr before first transition. */
  StateType* previous_state() const noexcept { return previous_state_; }

  /** @brief Get mutable context reference. */
  Context& context() noexcept { return context_; }

  /** @brief Get const context reference. */
  const Context& context() const noexcept { return context_; }

  /** @brief Get total number of Dispatch() calls. */
  uint32_t dispatch_count() const noexcept { return dispatch_count_; }

  /** @brief Get total number of state transitions executed. */
  uint32_t transition_count() const noexcept { return transition_count_; }

  /** @brief Get total number of unhandled events. */
  uint32_t unhandled_count() const noexcept { return unhandled_count_; }

  // --- Mutator (set_xxx) ---

  /** @brief Set handler for unhandled events. */
  void set_unhandled_event_handler(UnhandledEventFn fn) noexcept {
    unhandled_event_fn_ = std::move(fn);
  }

 private:
  void EnterInitialState() noexcept {
    // Build path from initial state to root
    BuildEntryPath(*initial_state_, nullptr);

    // Execute entry actions from root to initial state
    const Event& dummy = detail::DummyEvent();
    for (auto it = entry_path_.rbegin(); it != entry_path_.rend(); ++it) {
      if (*it != nullptr) {
        (*it)->ExecuteEntry(context_, dummy);
      }
    }
  }

  void ExecuteTransition(const typename StateType::Transition& t,
                         const Event& event) noexcept {
    // Execute transition action
    if (t.action != nullptr) {
      t.action(context_, event);
    }

    // For external transitions, change state
    if ((t.type == TransitionType::kExternal) && (t.target != nullptr)) {
      TransitionTo(*t.target, &event);
    }
  }

  void TransitionTo(StateType& target, const Event* event) noexcept {
    StateType* source = current_state_;
    previous_state_ = source;
    ++transition_count_;

    // Self-transition
    if (source == &target) {
      if (event != nullptr) {
        source->ExecuteExit(context_, *event);
        source->ExecuteEntry(context_, *event);
      }
      return;
    }

    // Find LCA (Lowest Common Ancestor)
    StateType* lca = FindLCA(*source, target);

    // Exit from source to LCA
    if (event != nullptr) {
      for (StateType* s = source; s != nullptr && s != lca; s = s->parent()) {
        s->ExecuteExit(context_, *event);
      }
    }

    // Build entry path from target to LCA
    BuildEntryPath(target, lca);

    // Update current state
    current_state_ = &target;

    // Enter from LCA to target
    if (event != nullptr) {
      for (auto it = entry_path_.rbegin(); it != entry_path_.rend(); ++it) {
        if (*it != nullptr) {
          (*it)->ExecuteEntry(context_, *event);
        }
      }
    }
  }

  StateType* FindLCA(StateType& s1, StateType& s2) const noexcept {
    StateType* p1 = &s1;
    StateType* p2 = &s2;
    uint8_t d1 = p1->depth();
    uint8_t d2 = p2->depth();

    // Normalize depths
    while (d1 > d2) {
      p1 = p1->parent();
      --d1;
    }
    while (d2 > d1) {
      p2 = p2->parent();
      --d2;
    }

    // Walk up until common ancestor found
    while (p1 != p2) {
      p1 = p1->parent();
      p2 = p2->parent();
    }
    return p1;
  }

  void BuildEntryPath(StateType& target, StateType* lca) noexcept {
    entry_path_.clear();
    for (StateType* s = &target; s != nullptr && s != lca; s = s->parent()) {
      entry_path_.push_back(s);
    }
    assert(entry_path_.size() <= max_depth_);
  }

  StateType* current_state_;
  StateType* previous_state_;
  StateType* initial_state_;
  Context& context_;
  uint32_t max_depth_;
  std::vector<StateType*> entry_path_;
  UnhandledEventFn unhandled_event_fn_;
  uint32_t dispatch_count_;
  uint32_t transition_count_;
  uint32_t unhandled_count_;
};

}  // namespace hsm

#endif  // HSM_STATE_MACHINE_HPP_
