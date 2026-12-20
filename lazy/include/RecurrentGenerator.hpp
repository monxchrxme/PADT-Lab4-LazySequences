#pragma once

#include "Generator.hpp"
#include "interfaces/sequence.hpp"
#include "sequences/mutable_array_sequence.hpp"

template <typename T>
class RecurrentGenerator : public Generator<T> {
private:
    // Указатель на функцию-правило
    // Принимает всё текущее окно (Sequence) и возвращает новый элемент
    Option<T> (*rule)(const Sequence<T>&);
    MutableArraySequence<T> window;
    int window_size;
    int initial_yielded = 0; // Счетчик для выдачи стартовых элементов
    int total_yielded = 0;
    Ordinal cardinality;

public:
    // Конструктор принимает стартовые элементы окна и само правило
    RecurrentGenerator(const Sequence<T>* initial_elements, 
                       Option<T> (*r)(const Sequence<T>&), 
                       Ordinal card = Ordinal::Omega())
        : rule(r), cardinality(card) {
        for (int i = 0; i < initial_elements->get_length(); ++i) {
            window.append(initial_elements->get(i));
        }
        window_size = window.get_length();
    }

    Option<T> TryGetNext() override {
        if (!cardinality.is_infinite() && total_yielded >= cardinality.get_value()) {
            return Option<T>();
        }
        Option<T> next_opt;
        if (initial_yielded < window_size) {
            next_opt = Option<T>(window.get(initial_yielded++));
        } else {
            next_opt = rule(window);
            if (next_opt.is_some()) {
                window.remove_at(0);
                window.append(next_opt.unwrap());
            }
        }
        if (next_opt.is_some()) total_yielded++;
        return next_opt;
    }

    Ordinal get_cardinality() const override {
        return cardinality;
    }
};