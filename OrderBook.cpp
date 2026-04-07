#include "OrderBook.h"

void OrderBook::addOrder(int id, Side side, int price, int quantity) {
    if (price <= 0) {
        if (verbose) {
        std::cout << "ADD FAILED: Price must be positive\n";
        }
        return;
    }

    if (quantity <= 0) {
        if (verbose){
        std::cout << "ADD FAILED: Quantity must be positive\n";
        }
        return;
    }

    if (activeOrderIds.count(id)) {
        if (verbose){
            std::cout << "ADD FAILED: Duplicate order ID " << id << "\n";
        }
        return;
    }

    Order order{id, side, price, quantity};

    if (side == Side::Buy) {
        matchBuyOrder(order);
        if (order.quantity > 0) {
            bids[price].push_back(order);
            activeOrderIds.insert(id);
            orderLookup[id] = {Side::Buy, price};
        }
    }   else {
            matchSellOrder(order);
            if (order.quantity > 0) {
                asks[price].push_back(order);
                activeOrderIds.insert(id);
                orderLookup[id] = {Side::Sell, price};
            }
    }
}

void OrderBook::matchBuyOrder(Order& order) {
    while (order.quantity > 0 && !asks.empty()) {
        auto bestAskIt = asks.begin();    //lowest ask price
        int bestAskPrice = bestAskIt ->first;

        if (order.price < bestAskPrice) {
            break;          //cannot match
        }

        auto& queue = bestAskIt->second;

        while (order.quantity > 0 && !queue.empty()) {
            Order& restingOrder = queue.front();

            int tradedQty = std::min(order.quantity, restingOrder.quantity);

            if (verbose) {
                std::cout << "TRADE: Buy order " << order.id
                      << " matched with Sell order " << restingOrder.id
                      << " for " << tradedQty
                      << " shares at price " << bestAskPrice << "\n";
            }
            order.quantity -= tradedQty;
            restingOrder.quantity -= tradedQty;

            if (restingOrder.quantity == 0) {
                removeFilledFrontOrder(queue);
            }
        }
        if (queue.empty()) {
            asks.erase(bestAskIt);
        }
    }
}

void OrderBook::matchSellOrder(Order& order) {
    while (order.quantity > 0 && !bids.empty()) {
        auto bestBidIt = bids.begin();      // highest bid price
        int bestBidPrice = bestBidIt->first;

        if (order.price > bestBidPrice) {
            break;      // cannot match 
        }
        
        auto& queue = bestBidIt->second;

        while (order.quantity > 0 && !queue.empty()) {
            Order& restingOrder = queue.front();

            int tradedQty = std::min(order.quantity, restingOrder.quantity);

            if (verbose) {
                std::cout << "TRADE: Sell order " << order.id
                      << " matched with Buy Order " << restingOrder.id
                      << " for " << tradedQty
                      << " shares at price " << bestBidPrice << "\n";
            }
            order.quantity -= tradedQty;
            restingOrder.quantity -= tradedQty;

            if (restingOrder.quantity == 0) {
                removeFilledFrontOrder(queue);
            }
        }

        if (queue.empty()) {
            bids.erase(bestBidIt);
        }
    }
}

void OrderBook::printBook() const {
    std::cout << "\n===== ORDER BOOK =====\n";

    std::cout << "\nASKS:\n";
    for (const auto& [price, orders] : asks) {
        int totalQty = 0; 
        for (const auto& order : orders) {
            totalQty += order.quantity;
        }
        std::cout << "Price: " << price << " | Qty: " << totalQty << "\n";
    }

    std::cout << "\nBIDS:\n";
    for (const auto& [price, orders] : bids) {
        int totalQty = 0;
        for (const auto& order : orders) {
            totalQty += order.quantity;
        }
        std::cout << "Price: " << price << " | Qty: " << totalQty << "\n";

    }

    std::cout << "====================\n";

}

void OrderBook::printBestBidAsk() const {
    std::cout << "\n--- TOP OF BOOK ---\n";

    if (!bids.empty()) {
        const auto& [price, orders] = *bids.begin();
        int totalQty = 0; 
        for (const auto& order : orders) {
            totalQty += order.quantity;
        }
        std::cout << "Best Bid: " << price << " | Qty: " << totalQty << "\n";
    } else {
        std::cout << "Best Bid: None\n";
    }

    if (!asks.empty()) {
        const auto& [price, orders] = *asks.begin();
        int totalQty = 0;
        for (const auto& order : orders) {
            totalQty += order.quantity;
        }
        std::cout << "Best Ask: " << price << " | Qty: " << totalQty << "\n";
    } else {
        std::cout << "Best Ask: None\n";
    }

    std::cout << "--------------------\n";
}

bool OrderBook::cancelOrder(int id){
    auto lookupIt = orderLookup.find(id);

    if (lookupIt == orderLookup.end()) {
        if (verbose) {
            std::cout << "CANCEL FAILED: Order " << id << " not found\n";
        }
        return false;
    }
    Side side = lookupIt->second.side;
    int price = lookupIt->second.price;

    if (side == Side::Buy) {
        auto bidIt = bids.find(price);
        if (bidIt != bids.end()) {
            auto& queue = bidIt->second;
            
            for (auto orderIt = queue.begin(); orderIt != queue.end(); ++orderIt) {
                if (orderIt->id == id) {
                    if (verbose) {
                        std::cout << "CANCEL: Removed buy order " << id
                              << " at price " << orderIt->price
                              << " for qty " << orderIt->quantity << "\n";
                    }

                    activeOrderIds.erase(orderIt->id);
                    orderLookup.erase(orderIt->id);
                    queue.erase(orderIt);

                    if (queue.empty()) {
                        bids.erase(bidIt);
                    }
                    return true;
                }
            }
        }
            
    } else {
        auto askIt = asks.find(price);
        if (askIt != asks.end()) {
            auto& queue = askIt->second;

            for (auto orderIt = queue.begin(); orderIt != queue.end(); ++orderIt) {
                if (orderIt->id == id) {
                    if (verbose) {
                        std::cout << "CANCEL: Removed Sell order " << id 
                              << " at price " << orderIt->price
                              << " for qty " << orderIt->quantity << "\n";
                    }

                    activeOrderIds.erase(orderIt->id);
                    orderLookup.erase(orderIt->id);
                    queue.erase(orderIt);

                    if (queue.empty()) {
                            asks.erase(askIt);
                    }
                    return true;
                }
            }
        }
    }
    if (verbose) {
        std::cout << "CANCEL FAILED: Order " << id << " not found\n";
    }
    return false;
}
    


void OrderBook::addMarketBuyOrder(int id, int quantity) {
    if (quantity <= 0) {
        if (verbose) {
            std::cout << "MARKET BUY FAILED: Quantity must be positive\n";
        }
        return;
    }
    if (activeOrderIds.count(id)) {
        if (verbose) {
            std::cout << "MARKET BUY FAILED: Duplicate order ID " << id << "\n";
        }
        return;
    }

    Order order{id, Side::Buy, 0, quantity};

    while (order.quantity > 0 && !asks.empty()) {
        auto bestAskIt = asks.begin();
        int bestAskPrice = bestAskIt->first;
        auto& queue = bestAskIt->second;

        while (order.quantity > 0 && !queue.empty()) {
            Order& restingOrder = queue.front();

            int tradedQty = std::min(order.quantity, restingOrder.quantity);

            if (verbose) {
                std::cout << "TRADE: Market Buy Order " << order.id
                      << " matched with Sell Order " << restingOrder.id
                      << " for " << tradedQty
                      << " shares at price " << bestAskPrice << "\n";
            }
            order.quantity -= tradedQty;
            restingOrder.quantity -= tradedQty;

            if (restingOrder.quantity == 0) {
                removeFilledFrontOrder(queue);
            }
        }

        if (queue.empty()) {
            asks.erase(bestAskIt);
        }
    }

    if (order.quantity > 0) {
        if (verbose) {
            std::cout << "MARKET BUY UNFILLED: " << order.quantity
                  << " shares could not be filled\n";
        }
    }
}

void OrderBook::addMarketSellOrder(int id, int quantity) {
    if (quantity <= 0) {
        if (verbose) {
            std::cout << "MARKET SELL FAILED: Quantity must be positive\n";
        }
        return; 
    }

    if (activeOrderIds.count(id)) {
        if (verbose) {
            std::cout << "MARKET SELL FAILED: Duplicate order ID " << id <<"\n";
        }
        return;
    }

    Order order{id, Side::Sell, 0, quantity};

    while (order.quantity > 0 && !bids.empty()) {
        auto bestBidIt = bids.begin();
        int bestBidPrice = bestBidIt->first;
        auto& queue = bestBidIt->second;

        while (order.quantity > 0 && !queue.empty()) {
            Order& restingOrder = queue.front();

            int tradedQty = std::min(order.quantity, restingOrder.quantity);

            if (verbose) {
                std::cout << "TRADE: Market Sell Order " << order.id
                      << " matched with Buy Order " << restingOrder.id
                      << " for " << tradedQty
                      << " shares at price " << bestBidPrice << "\n";
            }

            order.quantity -= tradedQty;
            restingOrder.quantity -= tradedQty;

            if (restingOrder.quantity == 0) {
                removeFilledFrontOrder(queue);
            }
        }
        if (queue.empty()) {
            bids.erase(bestBidIt);
        }
    }
    if (order.quantity > 0) {
        if (verbose) {
            std::cout << "MARKET SELL UNFILLED: " << order.quantity
                  << " shares could not be filled\n";
        }
    }
}

void OrderBook::printLookupTable() const {
    std::cout << "\n--- ORDER LOOKUP TABLE ---\n";

    if (orderLookup.empty()) {
        std::cout << "Lookup table is empty\n";
    } else {
        for (const auto& [id, location] : orderLookup) {
            std::cout << "Order ID: " << id
                      << " | Side: " << (location.side == Side::Buy ? "Buy" : "Sell")
                      << " | Price: " << location.price << "\n";
        }
    }

    std::cout << "--------------------------\n";
}

bool OrderBook::modifyOrder(int id, int newPrice, int newQuantity) {
    auto lookupIt = orderLookup.find(id);

    if (lookupIt == orderLookup.end()) {
        if (verbose) {
            std::cout << "MODIFY FAILED: Order " << id << " not found\n";
        }
        return false;
    }

    if (newPrice <= 0) {
        if (verbose) {
            std::cout << "MODIFY FAILED: Price must be positive\n";
        }
        return false;
    }

    if (newQuantity <= 0) {
        if (verbose) {
            std::cout << "MODIFY FAILED: Quantity must be positive\n";
        }
        return false;
    }

    Side side = lookupIt->second.side;

    if (verbose) {
        std::cout << "MODIFY: Replacing order " << id
              << " with new price " << newPrice
              << " and new quantity " << newQuantity << "\n";
    }

    cancelOrder(id);
    addOrder(id, side, newPrice, newQuantity);

    return true;
}

void OrderBook::removeFilledFrontOrder(std::deque<Order>& queue) {
    if (queue.empty()) {
        return;
    }

    const Order& filledOrder = queue.front();

    activeOrderIds.erase(filledOrder.id);
    orderLookup.erase(filledOrder.id);
    queue.pop_front();
}

void OrderBook::setVerbose(bool enabled) {
    verbose = enabled;
}

void OrderBook::addIOCOrder(int id, Side side, int price, int quantity) {
    if (price <= 0) {
        std::cout << "IOC FAILED: Price must be positive\n";
        return;
    }
    if (quantity <= 0) {
        std::cout << "IOC FAILED: Quantity must be positive\n";
        return;
    }
    if (orderLookup.count(id)) {
        std::cout << "IOC FAILED: Duplicate order ID " << id << "\n";
        return;
    }

    Order order{id, side, price, quantity};

    if (side == Side::Buy) matchBuyOrder(order);
    else                   matchSellOrder(order);

    if (side == Side::Buy) matchBuyOrder(order);
    else                   matchSellOrder(order);

    if (order.quantity > 0) {
        int filled = quantity - order.quantity;
        if (filled == 0)
            std::cout << "IOC: Order " << id << " could not be filled. Cancelled entirely.\n";
        else
            std::cout << "IOC: Order " << id << " partially filled "
                      << filled << " shares. Cancelled remaining "
                      << order.quantity << " shares. \n";
        
    }

}

int OrderBook::simulateBuyFill(int price, int quantity) const {
    int canFill = 0;

    for (const auto& [askPrice, queue] : asks) {
        if (askPrice > price) break;

        for (const auto& order : queue) {
            canFill += order.quantity;
            if (canFill >= quantity) return quantity;
        }
    }
    return canFill;
}

int OrderBook::simulateSellFill(int price, int quantity) const {
    int canFill = 0;

    for (const auto& [bidPrice, queue] : bids) {
        if (bidPrice < price) break;

        for (const auto& order : queue) {
            canFill += order.quantity;
            if (canFill >= quantity) return quantity;
        }
    }
    return canFill;
}

void OrderBook::addFOKOrder(int id, Side side, int price, int quantity) {
    if (price <= 0) {
        std::cout << "FOK FAILED: Price must be positive\n";
        return;
    }
    if (quantity <= 0) {
        std::cout << "FOK FAILED: Quantity must be positive\n";
        return;
    }
    if (orderLookup.count(id)) {
        std::cout << "FOK FAILED: Duplicate order ID " << id << "\n";
        return;
    }

    // Check BEFORE touching the book
    int canFill = (side == Side::Buy)
        ? simulateBuyFill(price, quantity)
        : simulateSellFill(price, quantity);

    if (canFill < quantity) {
        std::cout << "FOK: Order " << id
                  << " killed — can only fill " << canFill
                  << " of " << quantity << " shares.\n";
        return;  // touch nothing
    }

    // Full fill guaranteed — now actually match
    Order order{id, side, price, quantity};

    if (side == Side::Buy)  matchBuyOrder(order);
    else                    matchSellOrder(order);

    std::cout << "FOK: Order " << id << " fully filled.\n";

}

// in OrderBook.cpp — just return silently
int OrderBook::getSpread() const {
    if (bids.empty() || asks.empty()) return -1;
    return asks.begin()->first - bids.begin()->first;
}

double OrderBook::getMidPrice() const {
    if (bids.empty() || asks.empty()) return -1.0;
    return (asks.begin()->first + bids.begin()->first) / 2.0;
}

int OrderBook::getBestBid() const {
    if (bids.empty()) return -1;
    return bids.begin()->first;
}

int OrderBook::getBestAsk() const {
    if (asks.empty()) return -1;
    return asks.begin()->first;
}

int OrderBook::getBidQty(int price) const {
    auto it = bids.find(price);
    if (it == bids.end()) return 0;
    int total = 0;
    for (const auto& o : it->second) total += o.quantity;
    return total;
}

int OrderBook::getAskQty(int price) const {
    auto it = asks.find(price);
    if (it == asks.end()) return 0;
    int total = 0;
    for (const auto& o : it->second) total += o.quantity;
    return total;
}

bool OrderBook::hasOrder(int id) const {
    return orderLookup.count(id) > 0;
}