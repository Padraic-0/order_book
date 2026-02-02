#include "OrderBook.h"
#include <iomanip>  // for std::setw, std::fixed, std::setprecision

// ============================================================================
// OrderBook.cpp - Implementation
// ============================================================================


// ----------------------------------------------------------------------------
// addOrder()
// ----------------------------------------------------------------------------
// Steps:
//   1. Try matching against the opposite side (call matchOrder)
//   2. If order still has remaining qty, place it on the correct side:
//      - Get a reference to the right map (bids_ or asks_) based on side
//      - If no PriceLevel exists at that price, create one. Look up
//        std::map::emplace() or try/emplace -- they construct in-place.
//      - Add the order to the PriceLevel
//      - Record in order_lookup_ so we can cancel it later
//
// Think about: what if the order is fully filled during matching?
// Then there's nothing left to place in the book.
//
void OrderBook::addOrder(Order order) {
    matchOrder(order);
    if (order.remaining_qty() > 0) {
        OrderId id = order.id();
        double price = order.price();
        Side side = order.side();
        if (order.side() == Side::Buy) {
            auto [it, inserted] = bids_.try_emplace(order.price(), order.price());
            it->second.addOrder(std::move(order));
            
        }
        else {
            auto [it, inserted] = asks_.try_emplace(order.price(), order.price());
            it->second.addOrder(std::move(order));
            
        }

        order_lookup_[id] = {side, price};

    }
}


// ----------------------------------------------------------------------------
// cancelOrder()
// ----------------------------------------------------------------------------
// Steps:
//   1. Look up the order in order_lookup_. Not found -> return false.
//   2. From the lookup entry, get the Side and price.
//   3. Find the PriceLevel in the correct map (bids_ or asks_).
//   4. Call PriceLevel::cancelOrder(id)
//   5. If the PriceLevel is now empty, erase it from the map.
//      (Empty levels waste memory and confuse bestBid/bestAsk.)
//   6. Remove from order_lookup_.
//   7. Return true.
//
bool OrderBook::cancelOrder(OrderId id) {
    auto it = order_lookup_.find(id);
    if (it == order_lookup_.end()) {
        return false;
    }

    Side side = it->second.first;
    double price = it->second.second;

    if (side == Side::Buy) {
        auto level_it = bids_.find(price);
        level_it->second.cancelOrder(id);
        if (level_it->second.isEmpty()) {
            bids_.erase(price);
        }
        order_lookup_.erase(id);
        return true;
    } else {
        auto level_it = asks_.find(price);
        level_it->second.cancelOrder(id);
        if (level_it->second.isEmpty()) {
            asks_.erase(price);
        }
        order_lookup_.erase(id);
        return true;
    }
}


// ----------------------------------------------------------------------------
// bestBid()
// ----------------------------------------------------------------------------
// If bids_ is empty, return std::nullopt.
// Otherwise, begin()->first is the best (highest) bid price.
// (See how PriceLevel checks isEmpty() -- similar pattern here.)
//
std::optional<double> OrderBook::bestBid() const {
    if (bids_.empty()) {
        return std::nullopt;
    }

    return bids_.begin()->first;
}


// ----------------------------------------------------------------------------
// bestAsk()
// ----------------------------------------------------------------------------
// Same pattern as bestBid but for asks_.
//
std::optional<double> OrderBook::bestAsk() const {
    if (asks_.empty()) {
        return std::nullopt;
    }

    return asks_.begin()->first;
}


// ----------------------------------------------------------------------------
// spread()
// ----------------------------------------------------------------------------
// If both sides exist, return bestAsk - bestBid.
// std::optional has a has_value() method, or you can check with if(opt).
//
std::optional<double> OrderBook::spread() const {
    auto bid = bestBid();
    auto ask = bestAsk();

    if (bid && ask) {
        return *ask - *bid;
    }
    return std::nullopt;
}


// ----------------------------------------------------------------------------
// volumeAtPrice()
// ----------------------------------------------------------------------------
// Find the price in the correct map. Use map::find(), not map::operator[]
// (operator[] would insert a default entry if the key is missing, and
// doesn't work on const maps anyway).
//
uint64_t OrderBook::volumeAtPrice(Side side, double price) const {
    if (side == Side::Buy) {
        auto it = bids_.find(price);
        if (it == bids_.end()) {
            return 0;
        }
        return it->second.totalQuantity();
    } else {
        auto it = asks_.find(price);
        if (it == asks_.end()) {
            return 0;
        }
        return it->second.totalQuantity();
    }
}


// ----------------------------------------------------------------------------
// printBook()
// ----------------------------------------------------------------------------
// Display `depth` levels from each side.
//
// For asks: iterate normally (lowest first) but only take `depth` levels,
// then print them in reverse so the highest ask appears at the top.
// Consider: collect the first `depth` entries into a vector, then print
// the vector in reverse.
//
// For bids: iterate normally (highest first), print the first `depth`.
//
// Formatting hint:
//   std::cout << std::fixed << std::setprecision(2) << std::setw(10)
//             << price << "  |  " << quantity << "\n";
//
void OrderBook::printBook(size_t depth) const {
    // TODO
}


// ----------------------------------------------------------------------------
// matchOrder() -- private helper
// ----------------------------------------------------------------------------
// This is the most complex function so far. Take it step by step.
//
// Determine which map to match against:
//   - Buy order  -> match against asks_
//   - Sell order -> match against bids_
//
// Iterate from begin() (best opposing price):
//   - Check the price is acceptable:
//       Buy:  ask price <= order.price()
//       Sell: bid price >= order.price()
//   - Call PriceLevel::matchOrders(order.remaining_qty())
//   - Fill the incoming order with the matched amount
//   - If the PriceLevel is now empty, erase it from the map
//
// IMPORTANT: erasing while iterating a std::map.
//   DON'T do: for (auto it = map.begin(); ...) { map.erase(it); ++it; }
//   DO:       it = map.erase(it);  // erase returns the next valid iterator
//
//   Or: check after matching, and erase + reassign:
//     if (level.isEmpty()) {
//         it = map.erase(it);
//     } else {
//         ++it;
//     }
//
void OrderBook::matchOrder(Order& order) {
    if (order.side() == Side::Buy) {
        auto it = asks_.begin();
        while (it != asks_.end() && order.remaining_qty() > 0 && it->first <= order.price()) {
            uint32_t filled = it->second.matchOrders(order.remaining_qty());
            order.fill(filled);

            if (it->second.isEmpty()) {
                it = asks_.erase(it);
            } else {
                ++it;
            }
        }
    } else {
        auto it = bids_.begin();
        while (it != bids_.end() && order.remaining_qty() > 0 && it->first >= order.price()) {
            uint32_t filled = it->second.matchOrders(order.remaining_qty());
            order.fill(filled);
            
            if (it->second.isEmpty()) {
                it = bids_.erase(it);
            } else {
                ++it;
            }
        }
    }
}
