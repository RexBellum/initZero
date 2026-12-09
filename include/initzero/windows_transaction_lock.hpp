#pragma once
#include <string>
namespace initzero {
// Cooperative per-user lock across sessions. Acquire and release on the same thread.
class TransactionLock {
    void* handle_{};
public:
    TransactionLock()=default;
    ~TransactionLock();
    TransactionLock(const TransactionLock&)=delete;
    TransactionLock& operator=(const TransactionLock&)=delete;
    bool acquire(std::string& error);
};
}
