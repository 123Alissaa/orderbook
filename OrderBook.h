#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <map>
#include <deque>
#include <functional>
#include <iostream>
#include <string>
#include <algorithm>
#include <unordered_set>
#include <unordered_map>
enum class Side {
    Buy, 
    Sell
}; 

enum class OrderType {
    Limit, 
    Market, 
    IOC,
    FOK
};

struct Order {
    int id; 
    Side side; 
    int price;
    int quantity;
}; 

struct OrderLocation {
    Side side;
    int price;
};

class OrderBook {
private:
    std::map<int, std::deque<Order>, std::greater<int>> bids;   //bids sorted highest to lowest 
    std::map<int, std::deque<Order>> asks;      // sorts ascending, lowest ask is first
    std::unordered_set<int> activeOrderIds;
    std::unordered_map<int, OrderLocation> orderLookup;
    bool verbose = true;

    void matchBuyOrder(Order& order);
    void matchSellOrder(Order& order);
    void removeFilledFrontOrder(std::deque<Order>& queue);
    int simulateBuyFill(int price, int quantity) const;
    int simulateSellFill(int price, int quantity) const;

public:
    void addOrder(int id, Side side, int price, int quantity);
    void addMarketBuyOrder(int id, int quantity);
    void addMarketSellOrder(int id, int quantity);
    bool cancelOrder(int id);
    bool modifyOrder(int id, int newPrice, int newQuantity);
    void printBook() const;
    void printBestBidAsk() const;
    void printLookupTable() const;
    void setVerbose(bool enabled);
    void addIOCOrder(int id, Side side, int price, int quantity);
    void addFOKOrder(int id, Side side, int price, int quantity);
    int getSpread() const;
    double getMidPrice() const;
    int  getBestBid()   const;  
    int  getBestAsk()   const;  
    int  getBidQty(int price) const;   
    int  getAskQty(int price) const;   
    bool hasOrder(int id)     const;   
};

#endif
