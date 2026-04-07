#include "OrderBook.h"
#include <iostream>
#include <chrono>
#include <vector>

int main() {
    OrderBook book; 
    book.setVerbose(false);

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 1; i <= 100000; i++) {
        if (i % 2 == 0)
            book.addOrder(i, Side::Buy, 100 + (i % 10), 10);
        else
            book.addOrder(i, Side::Sell, 101 + (i % 10), 10);
    }

    auto end = std::chrono::high_resolution_clock::now();

    std::cout << "Time take: "
              << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
              << "ms\n";


    {
        std::cout << "\n=== BASIC MATCHING TEST ===\n";

        OrderBook book;

        book.addOrder(1, Side::Buy, 100, 10);
        book.addOrder(2, Side::Buy, 99, 5);
        book.addOrder(3, Side::Sell, 101, 8);

        book.printBook();
        book.printBestBidAsk();

        book.addOrder(4, Side::Sell, 100, 6);

        book.printBook();
        book.printBestBidAsk();

        book.addOrder(5, Side::Buy, 101, 12);

        book.printBook();
        book.printBestBidAsk();
    }

    {
        std::cout << "\n=== CANCEL TEST ===\n";

        OrderBook book;

        book.addOrder(1, Side::Buy, 101, 4);
        book.addOrder(2, Side::Buy, 100, 5);
        book.addOrder(3, Side::Sell, 103, 6);

        book.printBook();
        book.printBestBidAsk();
        book.printLookupTable();

        book.cancelOrder(2);
        book.printBook();
        book.printBestBidAsk();
        book.printLookupTable();

        book.cancelOrder(999); // failure case
    }

    {
        std::cout << "\n=== VALIDATION TEST ===\n";

        OrderBook book;

        book.addOrder(6, Side::Buy, -10, 5);   // bad price
        book.addOrder(7, Side::Sell, 102, 0);  // bad quantity

        book.addOrder(8, Side::Buy, 103, 7);   // valid
        book.addOrder(8, Side::Sell, 104, 3);  // duplicate ID

        book.printBook();
        book.printBestBidAsk();
    }

    {
        std::cout << "\n=== MARKET ORDER TEST ===\n";

        OrderBook book;

        // Build a clean book
        book.addOrder(1, Side::Buy, 101, 4);
        book.addOrder(2, Side::Buy, 100, 4);
        book.addOrder(3, Side::Sell, 102, 6);
        book.addOrder(4, Side::Sell, 103, 4);

        book.printBook();
        book.printBestBidAsk();

        // Market buy: should consume 6 @ 102, then 2 @ 103
        book.addMarketBuyOrder(5, 8);
        book.printBook();
        book.printBestBidAsk();

        // Market sell: should consume 4 @ 101, then 2 @ 100
        book.addMarketSellOrder(6, 6);
        book.printBook();
        book.printBestBidAsk();

        // Large market buy: should fail partially because not enough asks
        book.addMarketBuyOrder(7, 20);
        book.printBook();
        book.printBestBidAsk();
    }

    {
        std::cout << "\n=== MODIFY ORDER TEST ===\n";

        OrderBook book;

        book.addOrder(1, Side::Buy, 100, 5);
        book.addOrder(2, Side::Sell, 105, 6);
        book.addOrder(3, Side::Buy, 99, 4);

        book.printBook();
        book.printBestBidAsk();
        book.printLookupTable();

        // Modify resting buy order 1 -> move to better price
        book.modifyOrder(1, 101, 7);
        book.printBook();
        book.printBestBidAsk();
        book.printLookupTable();

        // Modify sell order 2 -> make it aggressive enough to match
        book.modifyOrder(2, 100, 3);
        book.printBook();
        book.printBestBidAsk();
        book.printLookupTable();

        // Failure cases
        book.modifyOrder(999, 101, 2);
        book.modifyOrder(3, -1, 5);
        book.modifyOrder(3, 98, 0);
    }

    {
        std::cout << "\n=== BENCHMARK TEST ===\n";

        OrderBook book;
        book.setVerbose(false);
        const int N = 10000;

        std::vector<int> ids;
        ids.reserve(N);

        // -----------------------------
        // Benchmark: Add many orders
        // -----------------------------
        auto startAdd = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < N; ++i) {
            int id = 1000 + i;
            int price = 100 + (i % 50);   // prices from 100 to 149
            int qty = 10 + (i % 10);      // quantities from 10 to 19

            // All buys, so they mostly rest in the book
            book.addOrder(id, Side::Buy, price, qty);
            ids.push_back(id);
        }

        auto endAdd = std::chrono::high_resolution_clock::now();
        auto addDuration = std::chrono::duration_cast<std::chrono::microseconds>(endAdd - startAdd);

        std::cout << "Inserted " << N << " limit buy orders in "
                  << addDuration.count() << " microseconds\n";

        // -----------------------------
        // Benchmark: Cancel many orders
        // -----------------------------
        auto startCancel = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < N; i += 2) {   // cancel half the orders
            book.cancelOrder(ids[i]);
        }

        auto endCancel = std::chrono::high_resolution_clock::now();
        auto cancelDuration = std::chrono::duration_cast<std::chrono::microseconds>(endCancel - startCancel);

        std::cout << "Canceled " << (N / 2) << " orders in "
                  << cancelDuration.count() << " microseconds\n";

        // -----------------------------
        // Benchmark: Modify many orders
        // -----------------------------
        auto startModify = std::chrono::high_resolution_clock::now();

        for (int i = 1; i < N; i += 2) {   // modify remaining half
            int newPrice = 200 + (i % 20);
            int newQty = 20 + (i % 5);
            book.modifyOrder(ids[i], newPrice, newQty);
        }

        auto endModify = std::chrono::high_resolution_clock::now();
        auto modifyDuration = std::chrono::duration_cast<std::chrono::microseconds>(endModify - startModify);

        std::cout << "Modified " << (N / 2) << " orders in "
                  << modifyDuration.count() << " microseconds\n";
    }

    {
    std::cout << "\n=== IOC ORDER TEST ===\n";
    OrderBook book;

    book.addOrder(1, Side::Sell, 101, 5);
    book.addOrder(2, Side::Sell, 102, 5);
    book.printBook();

    // IOC buy for 8 shares @ 101 — only 5 available at that price, rest cancelled
    book.addIOCOrder(3, Side::Buy, 101, 8);
    book.printBook();
    book.printBestBidAsk();

    // IOC buy @ 100 — no asks at or below 100, fully cancelled immediately
    book.addIOCOrder(4, Side::Buy, 100, 5);
    book.printBook();
    book.printBestBidAsk();
}

{
    std::cout << "\n=== FOK ORDER TEST ===\n";
    OrderBook book;

    book.addOrder(1, Side::Sell, 101, 5);
    book.addOrder(2, Side::Sell, 102, 5);
    book.printBook();

    // FOK for 4 shares @ 101 — 5 available, so fully fillable
    book.addFOKOrder(3, Side::Buy, 101, 4);
    book.printBook();

    // FOK for 8 shares @ 101 — only 1 left at 101, not enough → killed
    book.addFOKOrder(4, Side::Buy, 101, 8);
    book.printBook();

    // FOK for 8 shares @ 102 — 1 @ 101 + 5 @ 102 = 6, not enough → killed
    book.addFOKOrder(5, Side::Buy, 102, 8);
    book.printBook();

    // FOK for 6 shares @ 102 — exactly enough → fills
    book.addFOKOrder(6, Side::Buy, 102, 6);
    book.printBook();
}

{
    std::cout << "\n=== SPREAD & MID-PRICE TEST ===\n";
    OrderBook book;

    book.addOrder(1, Side::Buy,  100, 5);
    book.addOrder(2, Side::Buy,   99, 3);
    book.addOrder(3, Side::Sell, 102, 4);
    book.addOrder(4, Side::Sell, 103, 2);

    book.printBestBidAsk();

    int spread = book.getSpread();
    if (spread == -1)
        std::cout << "Spread:    Unavailable\n";
    else
        std::cout << "Spread:    " << spread << "\n";

    double mid = book.getMidPrice();
    if (mid == -1.0)
        std::cout << "Mid-price: Unavailable\n";
    else
        std::cout << "Mid-price: " << mid << "\n";

    // Consume best ask — spread widens
    book.addMarketBuyOrder(5, 4);
    book.printBestBidAsk();

    spread = book.getSpread();
    if (spread == -1)
        std::cout << "Spread:    Unavailable\n";
    else
        std::cout << "Spread:    " << spread << "\n";

    mid = book.getMidPrice();
    if (mid == -1.0)
        std::cout << "Mid-price: Unavailable\n";
    else
        std::cout << "Mid-price: " << mid << "\n";

    // Cancel all bids — spread becomes undefined
    book.cancelOrder(1);
    book.cancelOrder(2);
    book.printBestBidAsk();

    spread = book.getSpread();
    if (spread == -1)
        std::cout << "Spread:    Unavailable\n";
    else
        std::cout << "Spread:    " << spread << "\n";

    mid = book.getMidPrice();
    if (mid == -1.0)
        std::cout << "Mid-price: Unavailable\n";
    else
        std::cout << "Mid-price: " << mid << "\n";
}
    return 0;
}