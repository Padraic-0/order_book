#pragma once

#include "PriceLevel.h"
#include <map>
#include <optional>
#include <iostream>

// ============================================================================
// OrderBook.h - The full limit order book (bid + ask sides)
// ============================================================================
//
// STRUCTURE:
//   An order book has two sides:
//     - Bids (buy orders):  sorted HIGHEST price first (best bid = highest)
//     - Asks (sell orders): sorted LOWEST price first  (best ask = lowest)
//
//   The "spread" is the gap between best bid and best ask.
//   When a new order's price crosses the spread, trades happen.
//
// DATA STRUCTURE CHOICE - std::map:
//
//   std::map is a red-black tree (balanced BST), sorted by key.
//   - Sorted iteration: O(1) to get best price via begin()
//   - Insert/erase/find: O(log n) where n = number of price levels
//   - Stable iterators: inserting/erasing other nodes doesn't invalidate
//
//   For bids, we use std::greater<double> so begin() gives the HIGHEST
//   price. For asks, default std::less<double> so begin() gives the LOWEST.
//   This way, begin() is always the "best" price on both sides.
//
//   WHY NOT std::unordered_map?
//     We need sorted order to iterate from best price outward during
//     matching. Hash maps have no ordering.
//
// ORDER ROUTING FOR CANCEL:
//   When cancelling by OrderId, we need to know which side and price level
//   the order is in. We store a lightweight lookup: OrderId -> (Side, price).
//   Then we can find the right PriceLevel in O(log n).
//
// ============================================================================

class OrderBook {
public:
    OrderBook() = default;

    // ========================================================================
    // addOrder() - Add a limit order, matching if it crosses the spread
    // ========================================================================
    // This is the main entry point. It must:
    //   1. Check if the order can match against the opposite side
    //      - Buy order with price >= best ask  -> match against asks
    //      - Sell order with price <= best bid  -> match against bids
    //   2. Match as much as possible (call matchOrder helper)
    //   3. If quantity remains after matching, rest the order in the book
    //      on the appropriate side
    //   4. Record the order in order_lookup_ for cancel support
    //
    // Look at how PriceLevel::addOrder() and PriceLevel::matchOrders() work.
    // This function orchestrates those at a higher level.
    //
    // Hint: you'll want a private helper matchOrder() to keep this clean.
    //
    void addOrder(Order order);

    // ========================================================================
    // cancelOrder() - Cancel an order by ID from either side
    // ========================================================================
    // Use order_lookup_ to find which side and price the order is at,
    // then delegate to PriceLevel::cancelOrder().
    // Clean up empty price levels after cancellation.
    // Return true if found and cancelled, false if not found.
    //
    bool cancelOrder(OrderId id);

    // ========================================================================
    // bestBid() / bestAsk() - Best prices on each side
    // ========================================================================
    // Return std::optional<double> -- empty if that side has no orders.
    // std::optional is C++17's way of saying "there might not be a value"
    // instead of using magic numbers like -1.0 or NaN.
    //
    // Hint: begin() on the map gives the best price (due to sort order).
    //
    [[nodiscard]] std::optional<double> bestBid() const;
    [[nodiscard]] std::optional<double> bestAsk() const;

    // ========================================================================
    // spread() - Difference between best ask and best bid
    // ========================================================================
    // Returns empty if either side is missing.
    //
    [[nodiscard]] std::optional<double> spread() const;

    // ========================================================================
    // volumeAtPrice() - Total quantity at a given price on a given side
    // ========================================================================
    // Find the PriceLevel in the appropriate map, return totalQuantity().
    // Return 0 if the price level doesn't exist.
    //
    [[nodiscard]] uint64_t volumeAtPrice(Side side, double price) const;

    // ========================================================================
    // printBook() - Display the order book (for debugging)
    // ========================================================================
    // Print top N levels of asks (in reverse so highest is on top),
    // then a separator, then top N bids.
    //
    // Example output:
    //   === ASK ===
    //   100.05  |  200
    //   100.04  |  350
    //   --- SPREAD: 0.03 ---
    //   100.01  |  400
    //   100.00  |  500
    //   === BID ===
    //
    // Use std::cout. Iterate over the maps.
    // For asks: you want to display highest-first, but the map iterates
    // lowest-first. Think about how to reverse the display order.
    // (Hint: rbegin/rend, or collect into a vector first.)
    //
    void printBook(size_t depth = 5) const;

private:
    // ========================================================================
    // matchOrder() - Private helper to match an incoming order
    // ========================================================================
    // Walks the opposite side's price levels and fills as much as possible.
    //
    // For a buy order: iterate asks from lowest price upward.
    //   Keep matching while:
    //     - There are ask levels left
    //     - The ask price <= incoming order's price
    //     - The incoming order still has remaining quantity
    //
    // For a sell order: iterate bids from highest price downward.
    //   Keep matching while:
    //     - There are bid levels left
    //     - The bid price >= incoming order's price
    //     - The incoming order still has remaining quantity
    //
    // After matching at a level, if the PriceLevel is empty, erase it
    // from the map. (Don't erase map entries while iterating --
    // erase returns the next valid iterator. See PriceLevel.cpp for
    // a similar pattern with list+map.)
    //
    void matchOrder(Order& order);

    // Bids sorted highest-first: begin() = best bid
    std::map<double, PriceLevel, std::greater<double>> bids_;

    // Asks sorted lowest-first: begin() = best ask
    std::map<double, PriceLevel> asks_;

    // Quick lookup: OrderId -> (side, price) for cancel routing
    // Lets us find which map and which price level an order lives in.
    std::unordered_map<OrderId, std::pair<Side, double>> order_lookup_;
};
