#pragma once

#include <cstdint>
#include <chrono>
#include <string>

// ============================================================================
// Order.h - Represents a single limit order in the order book
// ============================================================================
//
// DESIGN DECISIONS:
//
// 1. enum class vs plain enum:
//    We use `enum class` for Side and OrderStatus. This gives us:
//    - Type safety: can't accidentally mix Side with an int
//    - Scoping: must write Side::Buy, not just Buy (avoids name collisions)
//
// 2. Data types:
//    - uint64_t for OrderId: supports billions of unique orders
//    - double for price: simple for a learning project. In production systems
//      you'd use fixed-point arithmetic (e.g., int64_t representing price in
//      "ticks" or tenths of a cent) to avoid floating-point comparison issues.
//    - uint32_t for quantity: supports up to ~4 billion shares per order
//    - std::chrono::steady_clock for timestamps: monotonic clock that never
//      goes backwards, which matters for ordering events correctly.
//      (system_clock can jump due to NTP adjustments)
//
// 3. Const correctness:
//    Fields that are fixed at order creation (id, side, price, timestamp)
//    are stored as private members with getter-only access.
//    Only `remaining_qty_` and `status_` can change after construction
//    (partial fills, cancellations).
//
// 4. No dynamic allocation:
//    This struct is entirely value-typed. It can be cheaply copied and moved
//    without any special move constructor -- the compiler-generated defaults
//    are optimal. No need for custom copy/move/destructor (Rule of Zero).
//
// ============================================================================

// Unique identifier for each order
using OrderId = uint64_t;

// Alias for the clock we use throughout the project.
// steady_clock is monotonic -- it never goes backwards.
using Clock = std::chrono::steady_clock;
using Timestamp = Clock::time_point;

// Buy or Sell. Using enum class for type safety.
enum class Side : uint8_t {
    Buy,
    Sell
};

// Lifecycle states of an order.
// An order moves through these states in one direction only:
//   New -> PartiallyFilled -> Filled
//   New -> Cancelled
//   New -> PartiallyFilled -> Cancelled
enum class OrderStatus : uint8_t {
    New,
    PartiallyFilled,
    Filled,
    Cancelled
};

class Order {
public:
    // ========================================================================
    // Constructor
    // ========================================================================
    // Takes all the immutable properties of an order.
    // `remaining_qty` starts equal to `quantity`, and `status` starts as New.
    //
    // GUIDANCE:
    //   - Use a member initializer list (not assignments in the body).
    //     This is more efficient because members are constructed in place
    //     rather than default-constructed then reassigned.
    //   - Initialize remaining_qty_ to quantity and status_ to OrderStatus::New.
    //
    Order(OrderId id, Side side, double price, uint32_t quantity, Timestamp timestamp);

    // ========================================================================
    // Getters -- const member functions
    // ========================================================================
    // Mark these `const` because they don't modify the object.
    // Return cheap-to-copy types by value (not by const ref).
    //
    // GUIDANCE:
    //   - Each getter simply returns the corresponding private member.
    //   - Returning by value is correct here since all types are small
    //     primitives or trivially-copyable (including Timestamp).
    //
    [[nodiscard]] OrderId id() const;
    [[nodiscard]] Side side() const;
    [[nodiscard]] double price() const;
    [[nodiscard]] uint32_t quantity() const;         // original quantity
    [[nodiscard]] uint32_t remaining_qty() const;    // how much is still live
    [[nodiscard]] Timestamp timestamp() const;
    [[nodiscard]] OrderStatus status() const;

    // ========================================================================
    // fill()  -- Execute a trade against this order
    // ========================================================================
    // Called when this order gets matched. Reduces remaining_qty_ by `qty`.
    //
    // GUIDANCE:
    //   - If qty > remaining_qty_, this is a logic error in YOUR matching
    //     engine. You have two options: throw std::invalid_argument, or
    //     assert(). For a learning project, throw -- it makes bugs loud.
    //   - After reducing remaining_qty_, update status_:
    //       remaining == 0  -> OrderStatus::Filled
    //       remaining > 0   -> OrderStatus::PartiallyFilled
    //   - Think about: should this function accept qty == 0? Probably not.
    //
    void fill(uint32_t qty);

    // ========================================================================
    // cancel()  -- Mark the order as cancelled
    // ========================================================================
    // Called when the order is pulled from the book.
    //
    // GUIDANCE:
    //   - Set status_ to OrderStatus::Cancelled.
    //   - Think about: should you be able to cancel an already-Filled order?
    //     That's a logic error -- consider throwing if status_ == Filled.
    //   - remaining_qty_ stays as-is (it records how much was unfilled).
    //
    void cancel();

    // ========================================================================
    // isClosed()  -- Is this order no longer active?
    // ========================================================================
    // Returns true if the order is Filled or Cancelled.
    //
    // GUIDANCE:
    //   - Simple one-liner checking status_.
    //   - Mark [[nodiscard]] so the compiler warns if someone calls this
    //     but ignores the return value (likely a bug).
    //
    [[nodiscard]] bool isClosed() const;

private:
    // --- Immutable after construction ---
    OrderId     id_;
    Side        side_;
    double      price_;
    uint32_t    quantity_;      // original quantity, never changes
    Timestamp   timestamp_;

    // --- Mutable state ---
    uint32_t    remaining_qty_; // decremented on fills
    OrderStatus status_;        // tracks lifecycle
};

// ============================================================================
// Free (non-member) utility function
// ============================================================================
// Converts Side enum to a human-readable string.
// Declared as a free function rather than a member because it doesn't need
// access to private data -- it only operates on the enum value.
//
// GUIDANCE:
//   - Use a switch statement. Handle both cases + a default that throws
//     or returns "Unknown" (defensive programming).
//   - Return std::string_view instead of std::string to avoid allocation.
//     std::string_view is a non-owning view of a string literal -- perfect
//     here since we're returning compile-time constant strings.
//
[[nodiscard]] std::string_view sideToString(Side side);

// Same idea for OrderStatus.
[[nodiscard]] std::string_view statusToString(OrderStatus status);
