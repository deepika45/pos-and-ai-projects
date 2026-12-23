#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

namespace pay {

enum class Status { Approved, Declined, Reversed, Unknown };

enum class HostReply { Approve, Decline, Timeout };

// The acquiring bank. A timeout means the outcome is not known to the terminal.
class Host {
public:
    virtual ~Host() = default;
    virtual HostReply authorise(const std::string& txnId, std::int64_t cents) = 0;
    virtual bool reverse(const std::string& txnId) = 0;
};

class Terminal {
public:
    Terminal(Host& host, int maxAttempts = 3) : host_(host), maxAttempts_(maxAttempts) {}

    // Idempotent: repeating a transaction ID never charges twice.
    Status pay(const std::string& txnId, std::int64_t cents) {
        if (auto it = journal_.find(txnId); it != journal_.end()) return it->second;
        if (cents <= 0) return journal_[txnId] = Status::Declined;

        for (int attempt = 0; attempt < maxAttempts_; ++attempt) {
            switch (host_.authorise(txnId, cents)) {
                case HostReply::Approve: return journal_[txnId] = Status::Approved;
                case HostReply::Decline: return journal_[txnId] = Status::Declined;
                case HostReply::Timeout: break;  // retry with the same ID
            }
        }
        // The host may have approved without us hearing: reverse to be safe.
        return journal_[txnId] = host_.reverse(txnId) ? Status::Reversed : Status::Unknown;
    }

private:
    Host& host_;
    int maxAttempts_;
    std::unordered_map<std::string, Status> journal_;
};

inline const char* toString(Status s) {
    switch (s) {
        case Status::Approved: return "APPROVED";
        case Status::Declined: return "DECLINED";
        case Status::Reversed: return "REVERSED";
        default: return "UNKNOWN";
    }
}

}  // namespace pay
