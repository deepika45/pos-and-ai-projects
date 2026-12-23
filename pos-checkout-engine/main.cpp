#include <iostream>
#include <thread>
#include "checkout.hpp"

int main() {
    pos::Basket basket;
    pos::Checkout checkout;
    checkout.addPromotion(std::make_unique<pos::BuyNGetOne>("MILK", 2));
    checkout.addPromotion(std::make_unique<pos::SpendAndSave>(2000, 300));

    std::thread scanner([&] { for (int i = 0; i < 3; ++i) basket.add("MILK", 350); });
    std::thread attendant([&] { basket.add("COFFEE", 1499); });
    scanner.join();
    attendant.join();

    const auto cents = checkout.total(basket);
    std::cout << "Total: $" << cents / 100 << '.' << (cents % 100 < 10 ? "0" : "") << cents % 100 << '\n';
}
