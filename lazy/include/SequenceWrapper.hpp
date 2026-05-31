#pragma once
#include "ILazySequence.hpp"

// Обертка превращает обычный Sequence (из Лабы 2 Sequences) в ILazySequence
template <typename T>
class SequenceWrapper : public ILazySequence<T> {
private:
    const Sequence<T>* original_seq;

public:
    explicit SequenceWrapper(const Sequence<T>* seq) : original_seq(seq) {}

    Ordinal get_cardinality() const override {
        // Обычные коллекции всегда конечны
        return Ordinal(original_seq->get_length());
    }

    const T& get_by_ordinal(const Ordinal& index) const override {
        if (index.is_infinite()) {
            throw std::out_of_range("Regular sequences do not have infinite elements");
        }
        return original_seq->get(index.get_value());
    }

    // Все остальные методы делегируем оригиналу
    const T& get_first() const override { return original_seq->get_first(); }
    const T& get_last() const override { return original_seq->get_last(); }
    
    // Заглушки для сложных методов 
    Sequence<T>* get_subsequence(int, int) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* concat(Sequence<T>*) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* slice(int, int, const Sequence<T>*) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* append(const T&) override { throw std::logic_error("Not impl"); }
    Sequence<T>* prepend(const T&) override { throw std::logic_error("Not impl"); }
    Sequence<T>* insert_at(const T&, int) override { throw std::logic_error("Not impl"); }
    Sequence<T>* remove_at(int) override { throw std::logic_error("Not impl"); }
    Sequence<T>* where(bool (*)(const T&)) const override { throw std::logic_error("Not impl"); }
    T reduce(T (*)(const T&, const T&), const T&) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* create_empty() const override { throw std::logic_error("Not impl"); }
    Sequence<T>* clone() const override { throw std::logic_error("Not impl"); }
    ISequenceBuilder<T>* create_builder() const override { throw std::logic_error("Not impl"); }
    IEnumerator<T>* get_enumerator() const override { return original_seq->get_enumerator(); }
};