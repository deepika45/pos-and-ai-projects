#include <iostream>
#include "scripted_host.hpp"
using pay::HostReply;

int main() {
    ScriptedHost host;
    host.replies = {HostReply::Timeout, HostReply::Approve, HostReply::Decline};
    pay::Terminal terminal(host);
    for (const char* id : {"TXN-1", "TXN-2", "TXN-3"})
        std::cout << id << ": " << pay::toString(terminal.pay(id, 2500)) << '\n';
}
