#pragma once

#include "ILazySequence.hpp"
#include "sequences/mutable_array_sequence.hpp"
#include "LazyContext.hpp"
#include "Generator.hpp"
#include "SequenceWrapper.hpp"
#include "ConcatSequence.hpp"
#include "SliceSequence.hpp"
#include "SingleItemGenerator.hpp"
#include "FilterGenerator.hpp"
#include "LazySequenceBuilder.hpp"
#include <stdexcept>

template <typename T>
class LazyEnumerator : public IEnumerator<T>, public IAllocatedObject {
private:
    const ILazySequence<T>* seq;
    int current_index = -1;

public:
    explicit LazyEnumerator(const ILazySequence<T>* s) : seq(s) {}

    bool move_next() override {
        current_index++;
        try {
            // Итератор шагает только по конечным элементам (Ordinal(current_index))
            seq->get_by_ordinal(Ordinal(current_index));
            return true;
        } catch (const std::out_of_range&) {
            return false; // Достигли конца
        } catch (const std::logic_error&) {
            return false; // Защита
        }
    }

    const T& get_current() const override {
        return seq->get_by_ordinal(Ordinal(current_index));
    }

    void reset() override {
        current_index = -1;
    }
};


template <typename T>
class LazySequence : public ILazySequence<T> {
private:
    Generator<T>* generator;
    LazyContext* context;
    // Кэш вычисленных значений, mutable позволяет изменять его в const-методах
    mutable MutableArraySequence<T> cache;
    // Флаг, указывающий, что генератор исчерпан (для конечных ленивых списков)
    mutable bool is_exhausted = false;

    // вычисляет элементы вплоть до нужного индекса
    void materialize_up_to(int target_index) const {
        while (!is_exhausted && cache.get_length() <= target_index) {
            Option<T> next_val = generator->TryGetNext();
            
            if (next_val.is_some()) {  
                cache.append(next_val.unwrap()); 
            } else {
                is_exhausted = true;
            }
        }
    }

    // Вычислить список до конца (нужно быть внимательным с бесконечными списками)
    void materialize_all() const {
        while (!is_exhausted) {
            Option<T> next_val = generator->TryGetNext();
             if (next_val.is_some()) {
                cache.append(next_val.unwrap());
            } else {
                is_exhausted = true;
            }
        }
    }

public:
    // Конструктор принимает генератор и контекст, который им владеет
    LazySequence(Generator<T>* gen, LazyContext* ctx) 
        : generator(gen), context(ctx) {}

    // Базовые операции Sequence

    const T& get_by_ordinal(const Ordinal& index) const override {
        if (index >= get_cardinality()) {
            throw std::out_of_range("Index out of range");
        }
        if (index.is_infinite()) {
            throw std::logic_error("Basic LazySequence caches only finite elements. Use ConcatSequence for transfinite operations.");
        }
        int i = index.get_value();
        materialize_up_to(i);
        return cache.get(i);
    }

    const T& get_first() const override { 
        return get_by_ordinal(Ordinal(0)); 
    }

    const T& get_last() const override {
        materialize_all();
        if (cache.get_length() == 0) {
            throw std::out_of_range("Sequence is empty");
        }
        return cache.get(cache.get_length() - 1);
    }

    Ordinal get_cardinality() const override {
        return generator->get_cardinality();
    }

    // Сколько элементов уже вычислено
    int get_materialized_count() const {
        return cache.get_length();
    }

    // Композитные операции (Возвращают Узлы Дерева)

    Sequence<T>* concat(Sequence<T>* list) const override {
        const auto* right_lazy = dynamic_cast<const ILazySequence<T>*>(list);
        if (!right_lazy) {
            right_lazy = context->Allocate<SequenceWrapper<T>>(list);
        }
        return context->Allocate<ConcatSequence<T>>(this, right_lazy, context);
    }

    Sequence<T>* slice(int index, int count, const Sequence<T>* = nullptr) const override {
        Ordinal start(index);
        Ordinal len = (count == -1) ? (get_cardinality() - start) : Ordinal(count);
        return context->Allocate<SliceSequence<T>>(this, start, len, context);
    }

    Sequence<T>* get_subsequence(int start_index, int end_index) const override {
        return slice(start_index, end_index - start_index + 1);
    }
       
    Sequence<T>* append(const T& item) override {
        auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
        auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
        return this->concat(single_seq); // Текущий + Один элемент
    }

    Sequence<T>* prepend(const T& item) override {
        auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
        auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
        return single_seq->concat(const_cast<LazySequence<T>*>(this)); // Один элемент + Текущий
    }

    Sequence<T>* insert_at(const T& item, int index) override {
        auto* left_part = slice(0, index); 
        auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
        auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
        auto* right_part = slice(index, -1); 
        
        auto* first_concat = left_part->concat(single_seq);
        return first_concat->concat(right_part);
    }

    Sequence<T>* insert_after_materialized(const T& item) {
        int k = this->get_materialized_count();
        return this->insert_at(item, k);
    }

    Sequence<T>* insert_and_restart(const T& item) {
        int k = this->get_materialized_count();
        
        auto* materialized_part = this->slice(0, k);
        auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
        auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
        
        // Склеиваем: вычисленное + новый элемент + весь текущий список с нуля
        return materialized_part->concat(single_seq)->concat(const_cast<LazySequence<T>*>(this));
    }

    Sequence<T>* remove_at(int index) override {
        auto* left_part = slice(0, index);
        auto* right_part = slice(index + 1, -1); 
        return left_part->concat(right_part);
    }

    Sequence<T>* where(bool (*predicate)(const T&)) const override {
        auto* filtered_gen = context->Allocate<FilterGenerator<T>>(this, predicate);
        return context->Allocate<LazySequence<T>>(filtered_gen, context);
    }

    T reduce(T (*reducer)(const T&, const T&), const T &initial_value) const override {
        materialize_all(); 
        
        T result = initial_value;
        for (int i = 0; i < cache.get_length(); ++i) {
            result = reducer(result, cache.get(i));
        }
        return result;
    }

    Sequence<T>* create_empty() const override {
        return slice(0, 0); // вырезаем 0 элементов
    }

    Sequence<T>* clone() const override {
        return slice(0, -1); // Вырезаем всё от 0 до бесконечности
    }

    ISequenceBuilder<T>* create_builder() const override {
        return context->Allocate<LazySequenceBuilder<T>>(context);
    }

    IEnumerator<T>* get_enumerator() const override {
        return context->Allocate<LazyEnumerator<T>>(this);
    }
};

template <typename T>
Sequence<T>* LazySequenceBuilder<T>::build() {
    auto* gen = context->Allocate<CollectionGenerator<T>>(buffer);
    return context->Allocate<LazySequence<T>>(gen, context);
}

// РЕАЛИЗАЦИЯ ЦИКЛИЧЕСКИ ЗАВИСИМЫХ МЕТОДОВ

// Реализации для SliceSequence 

template <typename T>
Sequence<T>* SliceSequence<T>::concat(Sequence<T>* list) const {
    const auto* right_lazy = dynamic_cast<const ILazySequence<T>*>(list);
    if (!right_lazy) {
        right_lazy = context->Allocate<SequenceWrapper<T>>(list);
    }
    return context->Allocate<ConcatSequence<T>>(this, right_lazy, context);
}

template <typename T>
Sequence<T>* SliceSequence<T>::slice(int index, int count, const Sequence<T>* /*elements*/) const {
    Ordinal new_start = start_index + Ordinal(index);
    Ordinal new_len = (count == -1) ? (length - Ordinal(index)) : Ordinal(count);
    return context->Allocate<SliceSequence<T>>(source, new_start, new_len, context);
}

template <typename T>
Sequence<T>* SliceSequence<T>::get_subsequence(int start_idx, int end_idx) const {
    return this->slice(start_idx, end_idx - start_idx + 1);
}

template <typename T>
Sequence<T>* SliceSequence<T>::create_empty() const {
    return this->slice(0, 0);
}

template <typename T>
Sequence<T>* SliceSequence<T>::clone() const {
    return this->slice(0, -1);
}

template <typename T>
Sequence<T>* SliceSequence<T>::remove_at(int index) {
    auto* left_part = this->slice(0, index);
    auto* right_part = this->slice(index + 1, -1);
    return left_part->concat(right_part);
}

template <typename T>
T SliceSequence<T>::reduce(T (*reducer)(const T&, const T&), const T& initial_value) const {
    Ordinal card = this->get_cardinality();
    if (card.is_infinite()) {
        throw std::logic_error("Cannot reduce an infinite SliceSequence");
    }
    
    T result = initial_value;
    int len = card.get_value();
    for (int i = 0; i < len; ++i) {
        result = reducer(result, this->get_by_ordinal(Ordinal(i)));
    }
    return result;
}

template <typename T> 
Sequence<T>* SliceSequence<T>::append(const T& item) {
    auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
    auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
    return this->concat(single_seq);
}

template <typename T> 
Sequence<T>* SliceSequence<T>::prepend(const T& item) {
    auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
    auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
    return single_seq->concat(const_cast<SliceSequence<T>*>(this));
}

template <typename T> 
Sequence<T>* SliceSequence<T>::insert_at(const T& item, int index) {
    auto* left_part = this->slice(0, index); 
    auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
    auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
    auto* right_part = this->slice(index, -1); 
    return left_part->concat(single_seq)->concat(right_part);
}

template <typename T> 
Sequence<T>* SliceSequence<T>::where(bool (*predicate)(const T&)) const {
    auto* filtered_gen = context->Allocate<FilterGenerator<T>>(this, predicate);
    return context->Allocate<LazySequence<T>>(filtered_gen, context);
}

template <typename T> 
ISequenceBuilder<T>* SliceSequence<T>::create_builder() const {
    return context->Allocate<LazySequenceBuilder<T>>(context);
}

template <typename T> 
IEnumerator<T>* SliceSequence<T>::get_enumerator() const {
    return context->Allocate<LazyEnumerator<T>>(this);
}

// Реализации для ConcatSequence

template <typename T>
Sequence<T>* ConcatSequence<T>::concat(Sequence<T>* list) const {
    const auto* right_lazy = dynamic_cast<const ILazySequence<T>*>(list);
    if (!right_lazy) {
        right_lazy = context->Allocate<SequenceWrapper<T>>(list);
    }
    return context->Allocate<ConcatSequence<T>>(this, right_lazy, context);
}

template <typename T>
Sequence<T>* ConcatSequence<T>::slice(int index, int count, const Sequence<T>* /*elements*/) const {
    Ordinal start(index);
    Ordinal len = (count == -1) ? (this->get_cardinality() - start) : Ordinal(count);
    return context->Allocate<SliceSequence<T>>(this, start, len, context);
}

template <typename T>
Sequence<T>* ConcatSequence<T>::get_subsequence(int start_idx, int end_idx) const {
    return this->slice(start_idx, end_idx - start_idx + 1);
}

template <typename T>
Sequence<T>* ConcatSequence<T>::create_empty() const {
    return this->slice(0, 0);
}

template <typename T>
Sequence<T>* ConcatSequence<T>::clone() const {
    return this->slice(0, -1);
}

template <typename T>
Sequence<T>* ConcatSequence<T>::remove_at(int index) {
    auto* left_part = this->slice(0, index);
    auto* right_part = this->slice(index + 1, -1);
    return left_part->concat(right_part);
}

template <typename T>
T ConcatSequence<T>::reduce(T (*reducer)(const T&, const T&), const T& initial_value) const {
    Ordinal card = this->get_cardinality();
    if (card.is_infinite()) {
        throw std::logic_error("Cannot reduce an infinite ConcatSequence");
    }
    
    T result = initial_value;
    int len = card.get_value();
    for (int i = 0; i < len; ++i) {
        result = reducer(result, this->get_by_ordinal(Ordinal(i)));
    }
    return result;
}

template <typename T> 
Sequence<T>* ConcatSequence<T>::append(const T& item) {
    auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
    auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
    return this->concat(single_seq);
}

template <typename T> 
Sequence<T>* ConcatSequence<T>::prepend(const T& item) {
    auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
    auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
    return single_seq->concat(const_cast<ConcatSequence<T>*>(this));
}

template <typename T> 
Sequence<T>* ConcatSequence<T>::insert_at(const T& item, int index) {
    auto* left_part = this->slice(0, index); 
    auto* single_gen = context->Allocate<SingleItemGenerator<T>>(item);
    auto* single_seq = context->Allocate<LazySequence<T>>(single_gen, context);
    auto* right_part = this->slice(index, -1); 
    return left_part->concat(single_seq)->concat(right_part);
}

template <typename T> 
Sequence<T>* ConcatSequence<T>::where(bool (*predicate)(const T&)) const {
    auto* filtered_gen = context->Allocate<FilterGenerator<T>>(this, predicate);
    return context->Allocate<LazySequence<T>>(filtered_gen, context);
}

template <typename T> 
ISequenceBuilder<T>* ConcatSequence<T>::create_builder() const {
    return context->Allocate<LazySequenceBuilder<T>>(context);
}

template <typename T> 
IEnumerator<T>* ConcatSequence<T>::get_enumerator() const {
    return context->Allocate<LazyEnumerator<T>>(this);
}
