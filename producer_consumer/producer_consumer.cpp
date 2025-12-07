/*
 *  File   : producer_consumer.cpp
 *  Author : Sushant Anand
 *  Created: 24 November 2025
 *
 *  Description: A code sample demostrating producer-consumer design pattern.
*/

#include "producer_consumer.hpp"


int main() {
    // run_producer();
    // run_consumer();
    constexpr size_t CAP = 1 << 20;
    SPSCbuffer<Tick> buffer(CAP);

    Producer pro(buffer);
    Consumer con(buffer);

    std::thread tp(pro);
    std::thread cn(con);

    tp.join();
    cn.join();

    return 0;
}