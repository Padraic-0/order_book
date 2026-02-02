#pragma once

#include "Order.h"
#include <list>
#include <unordered_map>
#include <cstdint>

// ============================================================================
// PriceLevel.h - All orders resting at a single price
// ============================================================================
//
// WHAT THIS REPRESENTS:
//   In a real exchange, the order book shows quantities at each price:
//
//       Price    | Qty
//       ---------|-----
//       100.05   | 500    <-- this is ONE PriceLevel (might be 3 orders)
//       100.04   | 300    <-- this is another PriceLevel
//       100.03   | 800
//
//   A PriceLevel holds ALL the individual orders at that price and manages
//   them in FIFO (first-in, first-out) order. When a trade happens at this
//   price, the oldest order gets filled first. This is called "price-time
//   priority" and is how most exchanges work.
//
// DATA STRUCTURE CHOICE - std::list<Order> + std::unordered_map:
//
//   We need three fast operations:
//     1. Add order to the back           -> O(1)
//     2. Remove/cancel any order by ID   -> O(1)
//     3. Fill from the front (FIFO)      -> O(1)
//
//   std::list (doubly-linked list) gives us:
//     - O(1) push_back (add new order)
//     - O(1) erase from any position (given an iterator)
//     - O(1) access to front (oldest order for FIFO matching)
//     - Stable iterators: erasing one node doesn't invalidate others
//
//   But list alone gives O(n) lookup by OrderId. So we pair it with:
//
//   std::unordered_map<OrderId, iterator> which maps an order's ID directly
//   to its position in the list. This gives us O(1) cancel-by-ID.
//
//   WHY NOT std::vector?
//     vector has O(n) erase from the middle. Cancelling an order in a
//     vector of 1000 orders means shifting up to 999 elements.
//     list erase is O(1) -- just relink two pointers.
//
//   WHY NOT std::deque?
//     deque has O(1) push/pop at both ends but O(n) erase from the middle,
//     same problem as vector for cancellations.
//
//   The list+map combo is the classic data structure for order book levels
//   in production trading systems.
//
// ============================================================================

class PriceLevel {
public:
    // ========================================================================
    // Constructor
    // ========================================================================
    // Takes the price this level represents.
    //
    // GUIDANCE:
    //   - Store the price. Initialize orders_ and order_map_ (they default-
    //     construct to empty, so the initializer list just needs price_).
    //
    explicit PriceLevel(double price);

    // ========================================================================
    // price() -- What price is this level?
    // ========================================================================
    [[nodiscard]] double price() const;

    // ========================================================================
    // totalQuantity() -- Sum of remaining_qty across all orders at this level
    // ========================================================================
    // This is what you'd display in a market data feed: the total visible
    // size at this price.
    //
    // GUIDANCE:
    //   - Iterate over orders_ and sum each order's remaining_qty().
    //   - Return uint64_t (not uint32_t) because the sum of many orders
    //     could exceed a single order's max quantity.
    //   - Alternative design: maintain a running total (update on add/fill/
    //     cancel) for O(1) instead of O(n). For now, iterating is fine --
    //     we'll optimize later if needed. Keep it simple first.
    //
    [[nodiscard]] uint64_t totalQuantity() const;

    // ========================================================================
    // orderCount() -- How many orders at this level?
    // ========================================================================
    //
    // GUIDANCE:
    //   - Return orders_.size(). One-liner.
    //
    [[nodiscard]] size_t orderCount() const;

    // ========================================================================
    // isEmpty() -- Are there any orders at this level?
    // ========================================================================
    //
    // GUIDANCE:
    //   - Return orders_.empty(). One-liner.
    //
    [[nodiscard]] bool isEmpty() const;

    // ========================================================================
    // addOrder() -- Add an order to the back of the queue (FIFO)
    // ========================================================================
    // Takes an Order by value and moves it into the list.
    //
    // GUIDANCE:
    //   - Validate: order.price() should match price_. If not, throw
    //     std::invalid_argument. This catches bugs where an order is
    //     added to the wrong price level.
    //   - Use orders_.push_back(std::move(order)) to move the order into
    //     the list. std::move avoids a copy -- the Order is transferred
    //     into the list node.
    //   - After push_back, get an iterator to the newly added element:
    //       auto it = std::prev(orders_.end());
    //     std::prev(end) gives you the last element (the one you just added).
    //   - Insert into order_map_: map the order's ID to this iterator.
    //   - Think about: what if an order with the same ID already exists?
    //     That's a bug in the caller. Check and throw if duplicate.
    //
    void addOrder(Order order);

    // ========================================================================
    // cancelOrder() -- Remove an order by its ID
    // ========================================================================
    // Returns true if the order was found and cancelled, false if not found.
    //
    // GUIDANCE:
    //   - Look up the OrderId in order_map_. If not found, return false.
    //   - Use the stored iterator to call cancel() on the Order object,
    //     then erase it from orders_ (the list) and order_map_.
    //   - This is O(1) because:
    //       map lookup: O(1) average
    //       list erase by iterator: O(1)
    //       map erase by key: O(1) average
    //
    bool cancelOrder(OrderId id);

    // ========================================================================
    // matchOrders() -- Fill orders from the front of the queue
    // ========================================================================
    // Called when an incoming order crosses this price level.
    // `qty` is how much the incoming order wants to trade.
    // Returns how much was actually filled (could be less than qty if this
    // level doesn't have enough quantity).
    //
    // GUIDANCE:
    //   - Loop while qty > 0 and orders_ is not empty:
    //       1. Get a reference to the front order: orders_.front()
    //       2. Determine fill amount: std::min(qty, front.remaining_qty())
    //       3. Call front.fill(fill_amount)
    //       4. Subtract fill_amount from qty (the incoming order's remaining need)
    //       5. Add fill_amount to a running total of what was matched
    //       6. If front.isClosed(), remove it from orders_ AND order_map_
    //   - Return the total amount filled.
    //   - This implements price-time priority: oldest orders fill first.
    //
    //   IMPORTANT: When erasing the front order, remember to also erase its
    //   entry from order_map_ using the order's ID.
    //
    uint32_t matchOrders(uint32_t qty);

    // ========================================================================
    // frontOrder() -- Peek at the oldest order (for inspection/debugging)
    // ========================================================================
    // Returns a const reference to the front order.
    //
    // GUIDANCE:
    //   - Return orders_.front().
    //   - This is undefined behavior if orders_ is empty. You could either:
    //     (a) throw if empty, or
    //     (b) document that the caller must check isEmpty() first.
    //     Option (a) is safer for a learning project.
    //
    [[nodiscard]] const Order& frontOrder() const;

private:
    double price_;

    // The queue of orders, maintained in FIFO (arrival) order.
    // std::list gives us stable iterators and O(1) erase-by-position.
    std::list<Order> orders_;

    // Maps OrderId -> iterator into orders_.
    // Lets us find and erase any order by ID in O(1) average time.
    // The iterator remains valid even as other orders are added/removed
    // (this is a key property of std::list).
    std::unordered_map<OrderId, std::list<Order>::iterator> order_map_;
};
