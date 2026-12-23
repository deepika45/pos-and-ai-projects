#include <cassert>
#include <iostream>
#include <thread>
#include "checkout.hpp"
using namespace pos;

int main() {
    {
        Basket b; Checkout c;
        assert(c.total(b) == 0);
        c.addPromotion(std::make_unique<BuyNGetOne>("A", 2));
        b.add("A", 100, 7);
        assert(c.total(b) == 500);
    }
    {
        Basket b; Checkout c;
        c.addPromotion(std::make_unique<SpendAndSave>(1000, 2000));
        b.add("A", 999);
        assert(c.total(b) == 999);
        b.add("B", 1);
        assert(c.total(b) == 0);  // never negative
    }
    {
        Basket b;
        auto work = [&] { for (int i = 0; i < 10000; ++i) b.add("A", 1); };
        std::thread x(work), y(work);
        x.join(); y.join();
        assert(b.snapshot().at(0).quantity == 20000);
    }
    std::cout << "All tests passed\n";
}
