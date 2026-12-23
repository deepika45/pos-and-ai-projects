#pragma once
#include <deque>
#include "payment.hpp"

// Replays a fixed list of replies so every failure path can be reproduced.
struct ScriptedHost : pay::Host {
    std::deque<pay::HostReply> replies;
    bool reversalWorks = true;
    int calls = 0;
    pay::HostReply authorise(const std::string&, std::int64_t) override {
        ++calls;
        if (replies.empty()) return pay::HostReply::Timeout;
        auto r = replies.front();
        replies.pop_front();
        return r;
    }
    bool reverse(const std::string&) override { return reversalWorks; }
};
