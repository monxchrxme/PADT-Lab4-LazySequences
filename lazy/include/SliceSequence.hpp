#pragma once
#include "ILazySequence.hpp"
#include "LazyContext.hpp"
#include "SequenceWrapper.hpp"

template <typename T>
class SliceSequence : public ILazySequence<T> {
private:
    const ILazySequence<T>* source;
    Ordinal start_index;
    Ordinal length;
    LazyContext* context;

public:
    SliceSequence(const ILazySequence<T>* src, const Ordinal& start, const Ordinal& len, LazyContext* ctx)
        : source(src), start_index(start), length(len), context(ctx) {}

    Ordinal get_cardinality() const override {
        return length;
    }

    const T& get_by_ordinal(const Ordinal& index) const override {
        if (index >= length) {
            throw std::out_of_range("Index out of bounds in SliceSequence");
        }
        // Прибавляем смещение к запрошенному индексу и идем к родителю
        return source->get_by_ordinal(start_index + index);
    }

    const T& get_first() const override { 
        return get_by_ordinal(Ordinal(0)); 
    }
    
    const T& get_last() const override { 
        Ordinal card = get_cardinality();
        if (card.is_infinite()) {
            throw std::logic_error("Cannot get the last element of an infinite sequence");
        }
        if (card.get_value() == 0) {
            throw std::out_of_range("Sequence is empty");
        }
        return get_by_ordinal(Ordinal(card.get_value() - 1));
    }

    Sequence<T>* concat(Sequence<T>* list) const override;
    Sequence<T>* slice(int index, int count, const Sequence<T>* = nullptr) const override;
    Sequence<T>* get_subsequence(int start_index, int end_index) const override;
    Sequence<T>* create_empty() const override;
    Sequence<T>* clone() const override;
    Sequence<T>* remove_at(int index) override;
    T reduce(T (*reducer)(const T&, const T&), const T &initial_value) const override;

    Sequence<T>* append(const T& item) override;
    Sequence<T>* prepend(const T& item) override;
    Sequence<T>* insert_at(const T& item, int index) override;
    Sequence<T>* where(bool (*predicate)(const T&)) const override;
    ISequenceBuilder<T>* create_builder() const override;
    IEnumerator<T>* get_enumerator() const override;
};