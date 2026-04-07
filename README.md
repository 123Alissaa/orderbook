# C++ Limit Order Book

A low-latency limit order book engine implemented in C++17, modelled after real exchange matching systems.

## Features

- **Price-time priority matching** — orders at the same price level are filled in FIFO order
- **Order types:** Limit, Market, IOC (Immediate-Or-Cancel), FOK (Fill-Or-Kill)
- **Order management:** add, cancel, modify
- **Market analytics:** bid-ask spread, mid-price
- **Fast cancel:** O(log n) via direct price-level lookup instead of linear scan
- **Verbose mode:** toggle trade/event output on or off
- **Unit tested:** 9 assertion-based tests covering all order types and edge cases

## Architecture
```
OrderBook
├── bids  → std::map<int, std::deque<Order>, std::greater<int>>
│           sorted highest → lowest for O(log n) best bid access
├── asks  → std::map<int, std::deque<Order>>
│           sorted lowest → highest for O(log n) best ask access
└── orderLookup → std::unordered_map<int, OrderLocation>
                  maps order ID → {side, price} for O(1) lookup
                  enables O(log n) cancel without scanning the book
```

Each price level holds a `std::deque<Order>` — new orders are pushed to the back, fills consume from the front. This naturally enforces price-time priority.

## Order Types

| Type | Behaviour |
|------|-----------|
| Limit | Rest in book if not immediately matchable |
| Market | Fill at best available price, no price constraint |
| IOC | Fill what's available now, cancel the remainder |
| FOK | Fill the entire order now or cancel entirely — no partial fills |

## Performance

Benchmarked on Apple M3 (10,000 orders):

| Operation | Orders | Time |
|-----------|--------|------|
| Insert limit orders | 10,000 | ~9,200 µs |
| Cancel orders | 5,000 | ~6,600 µs |
| Modify orders | 5,000 | ~11,700 µs |

Roughly **~1 million order insertions/second**.

**Known limitation:** `std::map` involves a heap allocation per node and pointer chasing on lookup. A production system would use a flat array indexed by price tick or a pool allocator to improve cache performance. This is a known next step.

## Build & Run
```bash
# Build and run the demo
g++ -std=c++17 main.cpp OrderBook.cpp -o orderbook
./orderbook

# Build and run the tests
g++ -std=c++17 tests.cpp OrderBook.cpp -o tests
./tests
```

## File Structure
```
orderbook/
├── OrderBook.h      # class definition, structs, enums
├── OrderBook.cpp    # matching engine implementation
├── main.cpp         # demo with test scenarios and benchmarks
└── tests.cpp        # unit tests (assert-based)
```
