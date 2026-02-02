#include "PriceLevel.h"
#include <algorithm>  // for std::min
#include <stdexcept>
#include <numeric>    // for std::accumulate (optional, see totalQuantity)

// ============================================================================
// PriceLevel.cpp - Implementation
// ============================================================================


// ----------------------------------------------------------------------------
// Constructor
// ----------------------------------------------------------------------------
// TODO: Initialize price_ from the parameter.
//       orders_ and order_map_ default-construct to empty containers,
//       so you only need price_ in the initializer list.
//
//       The `explicit` keyword (in the header) prevents implicit conversion:
//         PriceLevel pl = 100.0;  // ERROR -- good, this is confusing code
//         PriceLevel pl(100.0);   // OK
//
PriceLevel::PriceLevel(double price)
    : price_(price)
{
}


// ----------------------------------------------------------------------------
// price()
// ----------------------------------------------------------------------------
// TODO: Return price_. One-liner.
//
double PriceLevel::price() const {
    return price_;
}


// ----------------------------------------------------------------------------
// totalQuantity()
// ----------------------------------------------------------------------------
// TODO: Sum remaining_qty() across all orders in orders_.
//
//   Option A (range-based for loop):
//       uint64_t total = 0;
//       for (const auto& order : orders_) {
//           total += order.remaining_qty();
//       }
//       return total;
//
//   Option B (std::accumulate -- more "STL style"):
//       return std::accumulate(orders_.begin(), orders_.end(), uint64_t{0},
//           [](uint64_t sum, const Order& o) { return sum + o.remaining_qty(); });
//
//   Either approach is fine. Option A is clearer for learning.
//   Note: uint64_t{0} as the initial value ensures the accumulation
//   happens in 64-bit arithmetic, preventing overflow.
//
uint64_t PriceLevel::totalQuantity() const {
    uint64_t total = 0;
    for (const auto& order : orders_) {
        total += order.remaining_qty();
    }
    return total;
}


// ----------------------------------------------------------------------------
// orderCount()
// ----------------------------------------------------------------------------
// TODO: Return orders_.size(). One-liner.
//
size_t PriceLevel::orderCount() const {
    return orders_.size();
}


// ----------------------------------------------------------------------------
// isEmpty()
// ----------------------------------------------------------------------------
// TODO: Return orders_.empty(). One-liner.
//
bool PriceLevel::isEmpty() const {
    return orders_.empty();
}


// ----------------------------------------------------------------------------
// addOrder()
// ----------------------------------------------------------------------------
// TODO: Add an order to this price level.
//
//   Step 1: Validate that order.price() matches price_.
//           For floating-point comparison, an exact == check is fine here
//           because these prices originate from the same source (parsed from
//           data), not from arithmetic that could introduce rounding.
//           If mismatch: throw std::invalid_argument("Order price does not match level price")
//
//   Step 2: Capture the order's ID before moving it (because after
//           std::move, the order object is in a "moved-from" state and
//           you shouldn't read from it).
//             OrderId id = order.id();
//
//   Step 3: Check for duplicate ID in order_map_. If found, throw
//           std::invalid_argument("Duplicate order ID")
//
//   Step 4: Move the order into the list:
//             orders_.push_back(std::move(order));
//
//   Step 5: Get an iterator to the element you just added:
//             auto it = std::prev(orders_.end());
//           Why std::prev(end) instead of back()? Because back() returns
//           a reference, not an iterator. We need the iterator to store
//           in our map for O(1) lookup later.
//
//   Step 6: Record the mapping:
//             order_map_[id] = it;
//
void PriceLevel::addOrder(Order order) {
    if (order.price() != price_) {
        throw std::invalid_argument("Order price does not match level price");
    }

    OrderId id = order.id();

    if (order_map_.contains(id)) {
        throw std::invalid_argument("Duplicate order ID");
    }

    orders_.push_back(std::move(order));

    auto it = std::prev(orders_.end());

    order_map_[id] = it;
    
}


// ----------------------------------------------------------------------------
// cancelOrder()
// ----------------------------------------------------------------------------
// TODO: Cancel and remove an order by ID.
//
//   Step 1: Look up the ID in order_map_.
//             auto it = order_map_.find(id);
//           If it == order_map_.end(), the order isn't here. Return false.
//
//   Step 2: Get the list iterator from the map entry:
//             auto list_it = it->second;
//           (it->first is the OrderId key, it->second is the list iterator)
//
//   Step 3: Call cancel() on the Order object:
//             list_it->cancel();
//           This updates the order's status (useful if we logged it).
//
//   Step 4: Erase from both containers:
//             orders_.erase(list_it);   // remove from list
//             order_map_.erase(it);     // remove from map
//           Order of these two erases doesn't matter since they're
//           independent data structures.
//
//   Step 5: Return true (order was found and cancelled).
//
bool PriceLevel::cancelOrder(OrderId id) {
    auto it = order_map_.find(id);
    if (it == order_map_.end()) {
        return false;
    }

    auto list_it = it->second;

    list_it->cancel();

    orders_.erase(list_it);
    order_map_.erase(it);

    return true;
}


// ----------------------------------------------------------------------------
// matchOrders()
// ----------------------------------------------------------------------------
// TODO: Fill orders from the front, FIFO style.
//
//   uint32_t filled = 0;
//
//   while (qty > 0 && !orders_.empty()) {
//       Step 1: Get a reference to the front order.
//                 Order& front = orders_.front();
//
//       Step 2: Calculate how much to fill from this order.
//                 uint32_t fill_qty = std::min(qty, front.remaining_qty());
//
//       Step 3: Fill the order.
//                 front.fill(fill_qty);
//
//       Step 4: Update counters.
//                 qty -= fill_qty;
//                 filled += fill_qty;
//
//       Step 5: If the front order is fully filled, remove it.
//                 if (front.isClosed()) {
//                     order_map_.erase(front.id());
//                     orders_.pop_front();
//                 }
//   }
//
//   return filled;
//
//   THINK ABOUT: Why do we check isClosed() rather than
//   remaining_qty() == 0? Because isClosed() is the semantic check --
//   it's the order telling us it's done. This keeps the logic consistent
//   with the Order class's own lifecycle management.
//
uint32_t PriceLevel::matchOrders(uint32_t qty) {
    uint32_t filled = 0;

    while (qty > 0 && !orders_.empty()) {
        Order& front = orders_.front();

        uint32_t fill_qty = std::min(qty, front.remaining_qty());

        front.fill(fill_qty);
        qty -= fill_qty;
        filled += fill_qty;

        if (front.isClosed()) {
            order_map_.erase(front.id());
            orders_.pop_front();
        }
    }

    return filled;
}


// ----------------------------------------------------------------------------
// frontOrder()
// ----------------------------------------------------------------------------
// TODO: Return a const reference to the front order.
//
//   Step 1: If orders_ is empty, throw std::out_of_range("No orders at this level")
//   Step 2: Return orders_.front()
//
const Order& PriceLevel::frontOrder() const {
    if (orders_.empty()) {
        throw std::out_of_range("No orders at this level");
    }
    return orders_.front();
}
