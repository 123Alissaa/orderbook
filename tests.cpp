#include "OrderBook.h"
#include <cassert>
#include <iostream>

// -------------------------------------------------------
void testBasicMatch() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Buy,  100, 10);
    book.addOrder(2, Side::Sell, 100,  4);  // should match 4 shares immediately

    // order 2 fully filled, order 1 has 6 remaining
    assert(!book.hasOrder(2));              // sell fully consumed
    assert( book.hasOrder(1));              // buy still resting
    assert( book.getBidQty(100) == 6);      // 10 - 4 = 6 remaining

    // add a sell that partially fills
    book.addOrder(3, Side::Sell, 100, 8);   // 6 available at 100, 2 left over rests
    assert(!book.hasOrder(1));              // buy fully consumed now
    assert( book.hasOrder(3));              // sell has remainder resting
    assert( book.getAskQty(100) == 2);      // 8 - 6 = 2 remaining

    std::cout << "testBasicMatch passed\n";
}

// -------------------------------------------------------
void testNoMatchWhenPricesDontCross() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Buy,   99, 5);
    book.addOrder(2, Side::Sell, 101, 5);   // spread = 2, no match

    assert(book.hasOrder(1));
    assert(book.hasOrder(2));
    assert(book.getBestBid() == 99);
    assert(book.getBestAsk() == 101);

    std::cout << "testNoMatchWhenPricesDontCross passed\n";
}

// -------------------------------------------------------
void testCancel() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Buy, 100, 5);
    book.addOrder(2, Side::Buy,  99, 3);

    assert( book.hasOrder(1));
    assert( book.cancelOrder(1));           // should succeed
    assert(!book.hasOrder(1));              // now gone
    assert( book.getBestBid() == 99);       // next best bid takes over

    assert(!book.cancelOrder(999));         // should fail gracefully

    std::cout << "testCancel passed\n";
}

// -------------------------------------------------------
void testModify() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Buy, 100, 5);
    book.modifyOrder(1, 102, 8);

    // old price level should be gone, new one exists
    assert(book.getBidQty(100) == 0);
    assert(book.getBidQty(102) == 8);
    assert(book.hasOrder(1));

    // modify to a price that crosses — should trigger a match
    book.addOrder(2, Side::Sell, 105, 4);
    book.modifyOrder(2, 101, 4);            // sell at 101 crosses bid at 102

    assert(!book.hasOrder(2));              // sell fully matched
    assert( book.getBidQty(102) == 4);      // 8 - 4 = 4 remaining

    std::cout << "testModify passed\n";
}

// -------------------------------------------------------
void testMarketOrder() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Sell, 101, 5);
    book.addOrder(2, Side::Sell, 102, 5);

    book.addMarketBuyOrder(3, 7);           // should consume 5 @ 101, 2 @ 102

    assert(!book.hasOrder(1));              // fully consumed
    assert( book.hasOrder(2));              // partially consumed
    assert( book.getAskQty(102) == 3);      // 5 - 2 = 3 remaining

    std::cout << "testMarketOrder passed\n";
}

// -------------------------------------------------------
void testIOC() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Sell, 101, 5);

    // partial fill — remainder cancelled, never rests in book
    book.addIOCOrder(2, Side::Buy, 101, 8);
    assert(!book.hasOrder(1));              // resting sell consumed
    assert(!book.hasOrder(2));              // IOC never rests

    // no fill at all — cancelled entirely
    book.addOrder(3, Side::Sell, 105, 5);
    book.addIOCOrder(4, Side::Buy, 100, 3); // price too low, no match
    assert(!book.hasOrder(4));              // still never rests
    assert( book.hasOrder(3));              // resting sell untouched

    std::cout << "testIOC passed\n";
}

// -------------------------------------------------------
void testFOK() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Sell, 101, 5);
    book.addOrder(2, Side::Sell, 102, 5);

    // not enough liquidity — book untouched
    book.addFOKOrder(3, Side::Buy, 101, 8); // only 5 available at 101
    assert( book.hasOrder(1));              // resting sell untouched
    assert(!book.hasOrder(3));              // FOK never rests

    // exactly enough — should fully fill
    book.addFOKOrder(4, Side::Buy, 102, 10); // 5 @ 101 + 5 @ 102 = 10
    assert(!book.hasOrder(1));
    assert(!book.hasOrder(2));
    assert(!book.hasOrder(4));              // FOK never rests either way

    std::cout << "testFOK passed\n";
}

// -------------------------------------------------------
void testSpreadAndMidPrice() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Buy,  100, 5);
    book.addOrder(2, Side::Sell, 104, 5);

    assert(book.getSpread()   == 4);
    assert(book.getMidPrice() == 102.0);

    // one side empty
    book.cancelOrder(1);
    assert(book.getSpread()   == -1);
    assert(book.getMidPrice() == -1.0);

    std::cout << "testSpreadAndMidPrice passed\n";
}

// -------------------------------------------------------
void testDuplicateId() {
    OrderBook book;
    book.setVerbose(false);

    book.addOrder(1, Side::Buy, 100, 5);
    book.addOrder(1, Side::Sell, 101, 3);   // duplicate — should be rejected

    assert( book.hasOrder(1));
    assert( book.getBidQty(100) == 5);      // original untouched
    assert( book.getAskQty(101) == 0);      // duplicate never added

    std::cout << "testDuplicateId passed\n";
}

// -------------------------------------------------------
int main() {
    testBasicMatch();
    testNoMatchWhenPricesDontCross();
    testCancel();
    testModify();
    testMarketOrder();
    testIOC();
    testFOK();
    testSpreadAndMidPrice();
    testDuplicateId();

    std::cout << "\n✓ All tests passed.\n";
    return 0;
}