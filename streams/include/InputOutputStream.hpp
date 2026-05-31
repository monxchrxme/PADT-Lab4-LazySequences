#pragma once

#include "StreamInterfaces.hpp"

// Смешанный поток берет ЛЮБОЙ поток для чтения и ЛЮБОЙ поток для записи и объединяет их
template <typename TRead, typename TWrite = TRead>
class InputOutputStream {
private:
    IInputStream<TRead>* input;   // Абстрактный читатель
    IOutputStream<TWrite>* output; // Абстрактный писатель

public:
    // Конструктор принимает источники (абстрактные интерфейсы) для чтения и записи
    InputOutputStream(IInputStream<TRead>* in, IOutputStream<TWrite>* out)
        : input(in), output(out) {}

    void open() {
        input->open();
        output->open();
    }

    void close() {
        input->close();
        output->close();
    }

    TRead read() {
        return input->read();
    }

    bool is_end_of_input_stream() const {
        return input->is_end_of_stream();
    }

    size_t write(const TWrite& item) {
        return output->write(item);
    }
};