#include "Order.h"
#include <stdexcept>

// ============================================================================
// Order.cpp - Implementation of the Order class
// ============================================================================
//
// IMPLEMENTATION NOTES:
//
// Member initializer list syntax (used in the constructor):
//
//   Order::Order(int x, int y) : x_(x), y_(y) { }
//                                ^^^^^^^^^^^^^
//                                This is the initializer list.
//
//   Members are initialized in the ORDER THEY ARE DECLARED in the class,
//   NOT the order they appear in the initializer list. Compilers will warn
//   if these differ (-Wreorder). So keep the initializer list in the same
//   order as the member declarations in Order.h.
//
// ============================================================================


// ----------------------------------------------------------------------------
// Constructor
// ----------------------------------------------------------------------------

Order::Order(OrderId id, Side side, double price, uint32_t quantity, Timestamp timestamp)
    : id_(id), side_(side), price_(price), quantity_(quantity), timestamp_(timestamp), remaining_qty_(quantity), status_(OrderStatus::New)
{
}


// ----------------------------------------------------------------------------
// Getters
// ----------------------------------------------------------------------------

OrderId Order::id() const {
    return id_;
}

Side Order::side() const {
    return side_;
}

double Order::price() const {
    return price_;
}

uint32_t Order::quantity() const {
    return quantity_;
}

uint32_t Order::remaining_qty() const {
    return remaining_qty_;
}

Timestamp Order::timestamp() const {
    return timestamp_;
}

OrderStatus Order::status() const {
    return status_;
}


// ----------------------------------------------------------------------------
// fill()
// ----------------------------------------------------------------------------
//
//   Step 1: Validate input.
//           - qty == 0?  -> throw std::invalid_argument("Fill quantity must be positive")
//           - qty > remaining_qty_? -> throw std::invalid_argument("Fill quantity exceeds remaining")
//
//   Step 2: Subtract qty from remaining_qty_.
//
//   Step 3: Update status_.
//           - If remaining_qty_ == 0 -> Filled
//           - Otherwise              -> PartiallyFilled
//
void Order::fill(uint32_t qty) {
    if (qty == 0) {
        throw std::invalid_argument("Fill quantity must be positive");
    }

    if (qty > remaining_qty_) {
        throw std::invalid_argument("Fill quantity exceeds remaining");
    }

    remaining_qty_ -= qty;

    if (remaining_qty_ == 0) {
        status_ = OrderStatus::Filled;
    } else {
        status_ = OrderStatus::PartiallyFilled;
    }
}


// ----------------------------------------------------------------------------
// cancel()
// ----------------------------------------------------------------------------
//
//   Step 1: Check if already Filled. If so, throw std::logic_error
//           ("Cannot cancel a filled order") -- this would indicate a bug
//           in the calling code.
//
//   Step 2: Set status_ to Cancelled.
//
//   Note: Do NOT zero out remaining_qty_. Keeping the unfilled amount
//         is useful for analytics (how much was left when cancelled?).
//
void Order::cancel() {
    if (status_ == OrderStatus::Filled) {
        throw std::logic_error("Cannot cancel a filled order");
    }

    status_ = OrderStatus::Cancelled;
}


// ----------------------------------------------------------------------------
// isClosed()
// ----------------------------------------------------------------------------
//
//   Hint: You can use || to check both conditions, or you can check
//         that status is NOT one of the active states (New, PartiallyFilled).
//         Either approach is fine.
//
bool Order::isClosed() const {
     return status_ == OrderStatus::Filled || status_ == OrderStatus::Cancelled;
}

// ----------------------------------------------------------------------------
// sideToString()
// ----------------------------------------------------------------------------
//
//   Use a switch statement:
//     case Side::Buy:  return "Buy";
//     case Side::Sell: return "Sell";
//
//   For the default case, you can either:
//     - throw std::invalid_argument("Unknown side")
//     - return "Unknown"
//   Throwing is safer: it makes impossible states impossible to ignore.
//
std::string_view sideToString(Side side) {
    switch (side) {
        case Side::Buy:
            return "Buy";
        case Side::Sell:
            return "Sell";
        default:
            throw std::invalid_argument("Unknown side");
    }
}


// ----------------------------------------------------------------------------
// statusToString()
// ----------------------------------------------------------------------------
// TODO: Convert OrderStatus enum to a string_view.
//
//   Handle all four cases: New, PartiallyFilled, Filled, Cancelled.
//   Same default-case strategy as sideToString.
//
std::string_view statusToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::New:
            return "New";
        case OrderStatus::PartiallyFilled:
            return "PartiallyFilled";
        case OrderStatus::Filled:
            return "Filled";
        case OrderStatus::Cancelled:
            return "Cancelled";
        default:
            throw std::invalid_argument("Unknown status");
    }
}
