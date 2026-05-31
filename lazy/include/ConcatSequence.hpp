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