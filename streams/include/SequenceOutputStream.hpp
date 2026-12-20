#pragma once
#include "StreamInterfaces.hpp"
#include "sequences/mutable_array_sequence.hpp"
#include <stdexcept>

template <typename T>
class SequenceOutputStream : public IOutputStream<T> {
private:
    MutableArraySequence<T>* destination;
    size_t position = 0;
    bool is_open_flag = false;

public:
    explicit SequenceOutputStream(MutableArraySequence<T>* dest) : destination(dest) {}

    void open() override {
        is_open_flag = true;
        position = destination->get_length();
    }

    void close() override { 
        is_open_flag = false; 
    }

    size_t write(const T& item) override {
        if (!is_open_flag) throw std::logic_error("Stream closed");
        
        destination->append(item);
        return ++position;
    }

    size_t get_position() const override {
        return position;
    }
};