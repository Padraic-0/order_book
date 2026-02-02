#include "OrderBook.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "=== Order Book Tests ===\n\n";

    OrderBook book;
    auto now = Clock::now();

    // Test 1: Add bids and asks that don't cross
    std::cout << "Test 1: Adding non-crossing orders\n";
    book.addOrder(Order(1, Side::Buy, 100.00, 100, now));   // Bid at 100
    book.addOrder(Order(2, Side::Buy, 99.50, 200, now));    // Bid at 99.50
    book.addOrder(Order(3, Side::Sell, 101.00, 150, now));  // Ask at 101
    book.addOrder(Order(4, Side::Sell, 101.50, 250, now));  // Ask at 101.50

    assert(book.bestBid().value() == 100.00);
    assert(book.bestAsk().value() == 101.00);
    assert(book.spread().value() == 1.00);
    std::cout << "  Best bid: " << book.bestBid().value() << "\n";
    std::cout << "  Best ask: " << book.bestAsk().value() << "\n";
    std::cout << "  Spread: " << book.spread().value() << "\n";
    std::cout << "  PASSED\n\n";

    // Test 2: Volume at price
    std::cout << "Test 2: Volume at price\n";
    assert(book.volumeAtPrice(Side::Buy, 100.00) == 100);
    assert(book.volumeAtPrice(Side::Sell, 101.00) == 150);
    assert(book.volumeAtPrice(Side::Buy, 50.00) == 0);  // Price doesn't exist
    std::cout << "  Volume at bid 100.00: " << book.volumeAtPrice(Side::Buy, 100.00) << "\n";
    std::cout << "  Volume at ask 101.00: " << book.volumeAtPrice(Side::Sell, 101.00) << "\n";
    std::cout << "  PASSED\n\n";

    // Test 3: Cancel an order
    std::cout << "Test 3: Cancel order\n";
    bool cancelled = book.cancelOrder(1);  // Cancel the bid at 100
    assert(cancelled == true);
    assert(book.bestBid().value() == 99.50);  // Now best bid is 99.50
    std::cout << "  Cancelled order 1, new best bid: " << book.bestBid().value() << "\n";
    std::cout << "  PASSED\n\n";

    // Test 4: Matching - buy order crosses the spread
    std::cout << "Test 4: Buy order crosses spread (partial fill)\n";
    book.addOrder(Order(5, Side::Buy, 101.25, 100, now));  // Crosses ask at 101, partial fill
    // Should match 100 against the ask at 101, leaving 50 at 101
    assert(book.volumeAtPrice(Side::Sell, 101.00) == 50);
    std::cout << "  Remaining volume at ask 101.00: " << book.volumeAtPrice(Side::Sell, 101.00) << "\n";
    std::cout << "  PASSED\n\n";

    // Test 5: Matching - sell order crosses the spread
    std::cout << "Test 5: Sell order crosses spread\n";
    book.addOrder(Order(6, Side::Sell, 99.00, 150, now));  // Crosses bid at 99.50
    // Should match 150 against bid at 99.50 (200 qty), leaving 50 at 99.50
    assert(book.volumeAtPrice(Side::Buy, 99.50) == 50);
    std::cout << "  Remaining volume at bid 99.50: " << book.volumeAtPrice(Side::Buy, 99.50) << "\n";
    std::cout << "  PASSED\n\n";

    // Test 6: Complete fill removes price level
    std::cout << "Test 6: Complete fill removes price level\n";
    book.addOrder(Order(7, Side::Buy, 101.00, 50, now));  // Exactly fills remaining 50 at 101
    assert(book.volumeAtPrice(Side::Sell, 101.00) == 0);
    assert(book.bestAsk().value() == 101.50);  // Next ask level
    std::cout << "  Ask at 101.00 fully filled, new best ask: " << book.bestAsk().value() << "\n";
    std::cout << "  PASSED\n\n";

    std::cout << "=== All tests passed! ===\n";
    return 0;
}
