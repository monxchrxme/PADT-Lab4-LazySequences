#include <gtest/gtest.h>
#include "Ordinal.hpp"

TEST(OrdinalTest, FiniteConstruction) {
    Ordinal zero;
    EXPECT_TRUE(zero.is_finite());
    EXPECT_FALSE(zero.is_infinite());
    EXPECT_EQ(zero.get_value(), 0);
    EXPECT_EQ(zero.get_omegas(), 0);

    Ordinal five(5);
    EXPECT_TRUE(five.is_finite());
    EXPECT_EQ(five.get_value(), 5);
}

TEST(OrdinalTest, InfiniteConstruction) {
    Ordinal w = Ordinal::Omega(); // 1w + 0
    EXPECT_TRUE(w.is_infinite());
    EXPECT_EQ(w.get_omegas(), 1);
    EXPECT_EQ(w.get_offset(), 0);

    Ordinal complex_inf(2, 5); // 2w + 5
    EXPECT_TRUE(complex_inf.is_infinite());
    EXPECT_EQ(complex_inf.get_omegas(), 2);
    EXPECT_EQ(complex_inf.get_offset(), 5);
}

TEST(OrdinalTest, Exceptions) {
    EXPECT_THROW(Ordinal(-1), std::invalid_argument);
    EXPECT_THROW(Ordinal(-1, 5), std::invalid_argument);
    EXPECT_THROW(Ordinal(1, -5), std::invalid_argument);

    Ordinal w = Ordinal::Omega();
    // Нельзя получить int из бесконечности (защита от зависаний)
    EXPECT_THROW(w.get_value(), std::logic_error);
}

TEST(OrdinalTest, NonCommutativeAddition) {
    Ordinal finite(5);
    Ordinal w(1, 0);       // w
    Ordinal w_plus(1, 3);  // w + 3
    Ordinal two_w(2, 4);   // 2w + 4

    // 1. Конечное + Конечное = Конечное
    EXPECT_EQ(Ordinal(5) + Ordinal(3), Ordinal(8));

    // 2. Конечное + Бесконечность = Бесконечность
    // Если к 5 элементам приклеить бесконечность (w), общая длина = w.
    EXPECT_EQ(finite + w, Ordinal(1, 0)); 
    EXPECT_EQ(finite + w_plus, Ordinal(1, 3)); 

    // 3. Бесконечность + Конечное
    // Если к бесконечности (w) приклеить 5 элементов, длина = w + 5.
    EXPECT_EQ(w + finite, Ordinal(1, 5));

    // 4. Бесконечность + Бесконечность
    // (1w + 3) + (2w + 4) = 3w + 4
    EXPECT_EQ(w_plus + two_w, Ordinal(3, 4));
}

TEST(OrdinalTest, SubtractionForIndices) {
    Ordinal five(5);
    Ordinal three(3);
    Ordinal w(1, 0);
    Ordinal w_plus_5(1, 5);

    // Конечное - Конечное
    EXPECT_EQ(five - three, Ordinal(2));

    // Уничтожение бесконечностей при вычитании в рамках одного уровня
    // Индекс (w + 5) минус длина левого списка (w) = индекс 5 во втором списке
    EXPECT_EQ(w_plus_5 - w, Ordinal(5));
    EXPECT_EQ(Ordinal(2, 10) - Ordinal(2, 3), Ordinal(7));

    // Разные уровни бесконечностей
    // Индекс (2w + 5) минус длина левого списка (1w + 100) = (1w + 5)
    EXPECT_EQ(Ordinal(2, 5) - Ordinal(1, 100), Ordinal(1, 5));

    // Вычитание большего из меньшего запрещено
    EXPECT_THROW(three - five, std::logic_error);
    EXPECT_THROW(w - w_plus_5, std::logic_error);
}

TEST(OrdinalTest, LexicographicalComparison) {
    Ordinal o1(5);
    Ordinal o2(10);
    Ordinal w1(1, 0);
    Ordinal w1_5(1, 5);
    Ordinal w2(2, 0);

    // Конечные
    EXPECT_TRUE(o1 < o2);
    EXPECT_TRUE(o2 > o1);

    // Конечное против бесконечного
    EXPECT_TRUE(o1 < w1);
    EXPECT_TRUE(w1 > o2);

    // Бесконечные между собой
    EXPECT_TRUE(w1 < w1_5);
    EXPECT_TRUE(w1_5 < w2);
    EXPECT_TRUE(w1_5 >= w1);
    EXPECT_TRUE(w2 == Ordinal(2, 0));
    EXPECT_TRUE(w1 != w2);
}

TEST(OrdinalTest, StringFormatting) {
    EXPECT_EQ(Ordinal(42).to_string(), "42");
    EXPECT_EQ(Ordinal(1, 0).to_string(), "w");
    EXPECT_EQ(Ordinal(1, 5).to_string(), "w + 5");
    EXPECT_EQ(Ordinal(3, 0).to_string(), "3w");
    EXPECT_EQ(Ordinal(3, 42).to_string(), "3w + 42");
}