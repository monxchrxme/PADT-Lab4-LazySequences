#pragma once
#include "interfaces/sequence.hpp"
#include "Ordinal.hpp"
#include "IAllocatedObject.hpp"

template <typename T>
class ILazySequence : public Sequence<T>, public IAllocatedObject {
public:
    virtual const T& get_by_ordinal(const Ordinal& index) const = 0;
    virtual Ordinal get_cardinality() const = 0;

    // Гарантируем что старый метод get() теперь работает через Ordinal
    const T& get(int index) const override {
        if (index < 0) {
            throw std::out_of_range("Index cannot be negative");
        }
        return get_by_ordinal(Ordinal(index));
    }
    
    // Старый get_length() защищаем от зависаний
    int get_length() const override {
        Ordinal card = get_cardinality();
        if (card.is_infinite()) {
            throw std::logic_error("Cannot get integer length of an infinite sequence.");
        }
        return card.get_value();
    }
};