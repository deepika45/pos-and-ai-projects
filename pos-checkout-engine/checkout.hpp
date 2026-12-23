#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

namespace pos {

// All money is held in integer cents to avoid floating point errors.
using Cents = std::int64_t;

struct Item {
    std::string sku;
    Cents unitPrice;
    int quantity;
};

class Promotion {
public:
    virtual ~Promotion() = default;
    virtual Cents discount(const std::vector<Item>& items) const = 0;
};

// Buy `buy` units of a SKU and get one more free.
class BuyNGetOne : public Promotion {
public:
    BuyNGetOne(std::string sku, int buy) : sku_(std::move(sku)), buy_(buy) {
        if (buy_ < 1) throw std::invalid_argument("buy must be positive");
    }
    Cents discount(const std::vector<Item>& items) const override {
        Cents total = 0;
        for (const auto& i : items)
            if (i.sku == sku_) total += (i.quantity / (buy_ + 1)) * i.unitPrice;
        return total;
    }
private:
    std::string sku_;
    int buy_;
};

// Fixed amount off once the basket reaches a minimum spend.
class SpendAndSave : public Promotion {
public:
    SpendAndSave(Cents minimum, Cents off) : minimum_(minimum), off_(off) {}
    Cents discount(const std::vector<Item>& items) const override {
        Cents sum = 0;
        for (const auto& i : items) sum += i.unitPrice * i.quantity;
        return sum >= minimum_ ? off_ : 0;
    }
private:
    Cents minimum_, off_;
};

// Thread safe: a scanner thread and an attendant thread may both add items.
class Basket {
public:
    void add(const std::string& sku, Cents unitPrice, int quantity = 1) {
        if (quantity < 1 || unitPrice < 0) throw std::invalid_argument("bad item");
        std::lock_guard<std::mutex> lock(mutex_);
        auto [it, inserted] = items_.try_emplace(sku, Item{sku, unitPrice, 0});
        it->second.quantity += quantity;
    }
    std::vector<Item> snapshot() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Item> out;
        for (const auto& [sku, item] : items_) out.push_back(item);
        return out;
    }
private:
    mutable std::mutex mutex_;
    std::map<std::string, Item> items_;
};

class Checkout {
public:
    void addPromotion(std::unique_ptr<Promotion> p) { promotions_.push_back(std::move(p)); }
    Cents total(const Basket& basket) const {
        const auto items = basket.snapshot();
        Cents sum = 0, off = 0;
        for (const auto& i : items) sum += i.unitPrice * i.quantity;
        for (const auto& p : promotions_) off += p->discount(items);
        return std::max<Cents>(0, sum - off);
    }
private:
    std::vector<std::unique_ptr<Promotion>> promotions_;
};

}  // namespace pos
