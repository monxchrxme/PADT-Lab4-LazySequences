#pragma once
#include "ILazySequence.hpp"
#include "LazyContext.hpp"

template <typename T>
class ConcatSequence : public ILazySequence<T> {
private:
    const ILazySequence<T>* left;
    const ILazySequence<T>* right;
    LazyContext* context;

public:
    ConcatSequence(const ILazySequence<T>* l, const ILazySequence<T>* r, LazyContext* ctx)
        : left(l), right(r), context(ctx) {}

    Ordinal get_cardinality() const override {
        return left->get_cardinality() + right->get_cardinality();
    }

    const T& get_by_ordinal(const Ordinal& index) const override {
        Ordinal left_len = left->get_cardinality();
        
        // если индекс меньше левой части, идем влево
        if (index < left_len) {
            return left->get_by_ordinal(index);
        } 
        // Иначе отнимаем левую часть и идем вправо
        else {
            return right->get_by_ordinal(index - left_len);
        }
    }

    const T& get_first() const override { return get_by_ordinal(Ordinal(0)); }
    const T& get_last() const override { 
        Ordinal card = get_cardinality();
        if (card.is_infinite()) {
            throw std::logic_error("Cannot get the last element of an infinite sequence");
        }
        if (card.get_value() == 0) {
            throw std::out_of_range("Sequence is empty");
        }
        // Возвращаем элемент с последним индексом
        return get_by_ordinal(Ordinal(card.get_value() - 1));
    }
    
    // Склейка цепочек: если к склеенному списку клеят еще один, строим дерево дальше
    Sequence<T>* concat(Sequence<T>* list) const override {
        const auto* right_lazy = dynamic_cast<const ILazySequence<T>*>(list);
        if (!right_lazy) {
            right_lazy = context->Allocate<SequenceWrapper<T>>(list); // Адаптируем новый список 
        }
        return context->Allocate<ConcatSequence<T>>(this, right_lazy, context);
    }

    Sequence<T>* slice(int index, int count, const Sequence<T>* = nullptr) const override {
        Ordinal start(index);
        Ordinal len = (count == -1) ? (get_cardinality() - start) : Ordinal(count);
        return context->Allocate<SliceSequence<T>>(this, start, len, context);
    }

    // И чтобы get_subsequence тоже заработал:
    Sequence<T>* get_subsequence(int start_index, int end_index) const override {
        return slice(start_index, end_index - start_index + 1);
    }

    Sequence<T>* get_subsequence(int, int) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* append(const T&) override { throw std::logic_error("Not impl"); }
    Sequence<T>* prepend(const T&) override { throw std::logic_error("Not impl"); }
    Sequence<T>* insert_at(const T&, int) override { throw std::logic_error("Not impl"); }
    Sequence<T>* remove_at(int) override { throw std::logic_error("Not impl"); }
    Sequence<T>* where(bool (*)(const T&)) const override { throw std::logic_error("Not impl"); }
    T reduce(T (*)(const T&, const T&), const T&) const override { throw std::logic_error("Not impl"); }
    Sequence<T>* create_empty() const override { throw std::logic_error("Not impl"); }
    Sequence<T>* clone() const override { throw std::logic_error("Not impl"); }
    ISequenceBuilder<T>* create_builder() const override { throw std::logic_error("Not impl"); }
    IEnumerator<T>* get_enumerator() const override { throw std::logic_error("Not impl"); }
};