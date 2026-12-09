#include "initzero/windows_transaction_lock.hpp"
#include <thread>
int main(){
    std::string error;bool second=false;
    {initzero::TransactionLock lock;if(!lock.acquire(error))return 1;
    std::thread other([&]{initzero::TransactionLock l;std::string e;second=l.acquire(e);});other.join();
    if(second)return 2;}
    initzero::TransactionLock lock;if(!lock.acquire(error))return 3;
    return 0;
}
