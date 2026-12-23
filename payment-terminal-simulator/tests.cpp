#include <cassert>
#include <iostream>
#include "scripted_host.hpp"
using pay::HostReply;
using pay::Status;

int main() {
    ScriptedHost h;
    pay::Terminal t(h);
    h.replies = {HostReply::Timeout, HostReply::Approve};
    assert(t.pay("1", 100) == Status::Approved && h.calls == 2);
    assert(t.pay("1", 100) == Status::Approved && h.calls == 2);  // no double charge
    h.replies = {HostReply::Decline};
    assert(t.pay("2", 100) == Status::Declined);
    assert(t.pay("3", 100) == Status::Reversed);
    h.reversalWorks = false;
    assert(t.pay("4", 100) == Status::Unknown);
    assert(t.pay("5", 0) == Status::Declined);
    std::cout << "All tests passed\n";
}
