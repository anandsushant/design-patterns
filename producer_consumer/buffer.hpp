#ifndef BUFFER_HPP
#define BUFFER_HPP

#include <cstddef>
#include <atomic>
#include <cassert>
#include "tick_structure.hpp"

template <typename T>
class SPSCbuffer {

public:

    // Non owning: the caller must provide an valid buffer pointer of length 'size'.
    // SPSCbuffer(T* buf, size_t size) 
    //     : buffer_(buf), size_(size), head_(0), tail_(0) {}

    // we have updated non owning buf to owning the buffer memory
    // size of buffer must be power of 2, to replace modulo(%) opeartion with bit-mask(&)
    // while wrapping around
    SPSCbuffer(size_t capacity) 
        : buffer_(nullptr), capacity_(capacity), mask_(capacity-1) {

        assert(capacity >= 2 && (capacity & (capacity-1)) == 0);

        buffer_ = new T[capacity_];

        head_.store(0, std::memory_order_relaxed);
        tail_.store(0, std::memory_order_relaxed);
    }

    ~SPSCbuffer() {
        delete[] buffer_;
    }

    // disabling copy/move operations to avoid accidental copies and moves.
    SPSCbuffer(const SPSCbuffer&) = delete;
    SPSCbuffer& operator=(const SPSCbuffer&) = delete;
    SPSCbuffer(SPSCbuffer&&) = delete;
    SPSCbuffer& operator=(SPSCbuffer&&) = delete;

    bool push(const T& item){

        // first, we read the current head_ position inside the buffer_ and store it 
        // a local head to work with it locally.
        const size_t head = head_.load(std::memory_order_relaxed);
        // calculate next for the new position of head_ after writing at current head_(head).
        const size_t next = (head + 1) & mask_;

        // checking if next index of head is not same as current tail_(consumers' current position),
        // if so, it means the buffer is full (no new/available place to write) or that consumer reading
        // slower than producer is writing.
        if (next == tail_.load(std::memory_order_acquire))
            return false; // buffer full

        // perform the current writing operation
        buffer_[head] = item;

        // update head_ to next index
        head_.store(next, std::memory_order_release);

        return true;
    }
    bool pop(T& data) {
        
        const size_t tail = tail_.load(std::memory_order_relaxed);

        if (tail == head_.load(std::memory_order_acquire))
            return false; // buffer empty

        data = buffer_[tail];
        tail_.store((tail_ + 1) & mask_, std::memory_order_release);
        return true;
    }


private:
    T* buffer_;
    const size_t capacity_;
    const size_t mask_;

    std::atomic<size_t> head_;
    std::atomic<size_t> tail_;
    std::atomic<int> input_count_;
};

#endif