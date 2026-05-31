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

    // Сложные операции делегируем через контекст 
    
    Sequence<T>* concat(Sequence<T>* list) const override {
        const auto* right_lazy = dynamic_cast<const ILazySequence<T>*>(list);
        if (!right_lazy) right_lazy = context->Allocate<SequenceWrapper<T>>(list);
        return context->Allocate<ConcatSequence<T>>(this, right_lazy, context);
    }

    Sequence<T>* slice(int index, int count, const Sequence<T>* = nullptr) const override {
        Ordinal new_start = start_index + Ordinal(index);
        Ordinal new_len = (count == -1) ? (length - Ordinal(index)) : Ordinal(count);
        return context->Allocate<SliceSequence<T>>(source, new_start, new_len, context);
    }

    // Все остальные методы оставляем заглушками, дерево строится только из concat и slice
    Sequence<T>* get_subsequence(int s, int e) const override { return slice(s, e - s + 1); }
    Sequence<T>* append(const T&) override { throw std::logic_error("Not impl"); }
    Sequence<T>* prepend(const T&) override { throw std::logic_error("Not impl"); }
    Sequence<T>* insert_at(const T&, int) override { throw std::logic_error("Not impl"); }
    Sequence<T>* remove_at(int) override { throw std::logic_error("Not impl"); }
    Sequence<T>* where(bool (*)(const T&)) const override { throw std::logic_error("Not impl"); }
    T reduce(T (*)(const T&, const T&), const T&) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* create_empty() const override { return slice(0, 0); }
    Sequence<T>* clone() const override { return slice(0, -1); }
    ISequenceBuilder<T>* create_builder() const override { throw std::logic_error("Not impl"); }
    IEnumerator<T>* get_enumerator() const override { throw std::logic_error("Not impl"); }
};