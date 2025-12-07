#ifndef PRODUCER_HPP
#define PRODUCER_HPP

#include <iostream>
#include "random.hpp"
#include "buffer.hpp"

class Producer{
private:
    SPSCbuffer<Tick>& buf;
    Tick tick;
    fast_prng::Xoshiro256pp &rng = fast_prng::thread_local_engine();
public:
    Producer(SPSCbuffer<Tick>& b) : buf(b) {}

    void operator() () {

        tick.ent = static_cast<entity>(rng.next_u32() & 3);
        tick.price = rng.next_u32() & 1023;
        tick.quantity = rng.next_u32() & 127;
        while(true) {
            buf.push(tick);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

};


class Consumer{
private:
    SPSCbuffer<Tick>& buf;
public:
    Consumer(SPSCbuffer<Tick>& b) : buf(b) {}

    Tick tick;
    void operator() () {

        while(true) {
            if(buf.pop(tick)){
                std::cout << "[Entity: " << tick.ent << ", Price: " << tick.price << ", Quantity: " << tick.quantity << "]\n";
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            else {
                static int con_failed_count = 1;
                std::cout << "Consumer failed: " << con_failed_count++ << "\n";
            }
        }
    }

};

#endif