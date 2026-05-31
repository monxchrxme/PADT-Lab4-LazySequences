#pragma once

#include <stdexcept>
#include <string>

// Порядковое число (Ординал): a * ω + b
class Ordinal {
private:
    int omegas; // a: Количество бесконечностей
    int value;  // b: Конечное смещение

public:
    Ordinal() : omegas(0), value(0) {}

    // Неявное преобразование из int (Ordinal idx = 5; -> 0 * ω + 5)
    Ordinal(int v) : omegas(0), value(v) {
        if (v < 0) {
            throw std::invalid_argument("Ordinal value cannot be negative");
        }
    }

    // Полный конструктор для трансфинитных чисел
    Ordinal(int w, int v) : omegas(w), value(v) {
        if (w < 0 || v < 0) {
            throw std::invalid_argument("Ordinal parts cannot be negative");
        }
    }

    static Ordinal Omega() { 
        return Ordinal(1, 0); 
    }

    bool is_infinite() const { return omegas > 0; }
    bool is_finite() const { return omegas == 0; }

    int get_omegas() const { return omegas; }
    
    // Безопасное извлечение обычного числа
    int get_value() const {
        if (is_infinite()) {
            throw std::logic_error("Cannot implicitly cast an infinite Ordinal to integer");
        }
        return value;
    }

    // Для получения b бесконечностей
    int get_offset() const { return value; } 

    // Сложение: (a1 * ω + b1) + (a2 * ω + b2)
    Ordinal operator+(const Ordinal& other) const {
        if (other.omegas > 0) {
            // Если прибавляем новую бесконечность конечное смещение не учитывается
            // Пример: (1ω + 5) + (2ω + 3) = 3ω + 3
            return Ordinal(this->omegas + other.omegas, other.value);
        }
        // Если прибавляем конечное число: (1ω + 5) + 3 = 1ω + 8
        return Ordinal(this->omegas, this->value + other.value);
    }

    Ordinal operator-(const Ordinal& other) const {
        if (*this < other) {
            throw std::logic_error("Cannot subtract a larger ordinal from a smaller one");
        }
        
        if (this->omegas == other.omegas) {
            // Бесконечности уничтожаются: (1ω + 5) - (1ω + 2) = 3
            return Ordinal(0, this->value - other.value);
        }
        
        // Пример: (2ω + 5) - (1ω + 100) = 1ω + 5
        // Конечное вычитаемое не влияет на старшую бесконечность
        return Ordinal(this->omegas - other.omegas, this->value);
    }

    // Сравнение (Сначала омеги, потом смещение)
    bool operator==(const Ordinal& other) const {
        return this->omegas == other.omegas && this->value == other.value;
    }

    bool operator!=(const Ordinal& other) const {
        return !(*this == other);
    }

    bool operator<(const Ordinal& other) const {
        if (this->omegas != other.omegas) {
            return this->omegas < other.omegas;
        }
        return this->value < other.value;
    }

    bool operator<=(const Ordinal& other) const {
        return (*this < other) || (*this == other);
    }

    bool operator>(const Ordinal& other) const {
        return !(*this <= other);
    }

    bool operator>=(const Ordinal& other) const {
        return !(*this < other);
    }

    // Форматирование для вывода в консоль и UI
    std::string to_string() const {
        if (omegas == 0) return std::to_string(value);
        
        std::string res = (omegas == 1) ? "w" : std::to_string(omegas) + "w";
        if (value > 0) res += " + " + std::to_string(value);
        return res;
    }
};