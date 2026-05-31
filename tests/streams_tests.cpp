#include <gtest/gtest.h>
#include <cstdio> // Для удаления временных файлов (std::remove)
#include <fstream>

#include "LazyContext.hpp"
#include "CollectionGenerator.hpp"
#include "FunctionGenerator.hpp"
#include "LazySequence.hpp"
#include "GeneratorInputStream.hpp"
#include "SequenceInputStream.hpp"
#include "SequenceOutputStream.hpp"
#include "InputOutputStream.hpp"
#include "FileInputStream.hpp"
#include "FileOutputStream.hpp"

// ТЕСТЫ ВВОДА (INPUT)

// Поток из Генератора (Только вперед)
TEST(StreamsTest, GeneratorInputStreamWorks) {
    LazyContext ctx;
    
    MutableArraySequence<int> data;
    data.append(10); 
    data.append(20); 
    data.append(30);

    auto* gen = ctx.Allocate<CollectionGenerator<int>>(data);
    
    GeneratorInputStream<int> stream(gen);

    stream.open();
    EXPECT_FALSE(stream.is_end_of_stream());
    EXPECT_EQ(stream.read(), 10);
    EXPECT_EQ(stream.read(), 20);
    EXPECT_EQ(stream.read(), 30);
    EXPECT_TRUE(stream.is_end_of_stream());
    EXPECT_THROW(stream.read(), EndOfStreamException);
    
    // Проверяем контракт (генератор нельзя перемотать)
    EXPECT_FALSE(stream.is_can_seek());
    EXPECT_THROW(stream.seek(0), std::logic_error);

    stream.close();
}

// Поток из Коллекции (С поддержкой перемотки)
TEST(StreamsTest, SequenceInputStreamWorks) {
    MutableArraySequence<int> data;
    data.append(100); 
    data.append(200); 
    data.append(300);

    SequenceInputStream<int> stream(&data);
    
    stream.open();
    EXPECT_EQ(stream.read(), 100); // Прочитали нулевой элемент
    EXPECT_EQ(stream.get_position(), 1);

    // Возвращаемся на 0 (проверяем перемотку)
    EXPECT_TRUE(stream.is_can_seek());
    stream.seek(0);
    EXPECT_EQ(stream.get_position(), 0);
    EXPECT_EQ(stream.read(), 100); // Снова 100

    // Прыгаем в конец
    stream.seek(2);
    EXPECT_EQ(stream.read(), 300);
    EXPECT_TRUE(stream.is_end_of_stream());

    stream.close();
}

// ТЕСТ АДАПТЕРА

// Смешанный поток 
TEST(StreamsTest, InputOutputStreamWorks) {
    LazyContext ctx;
    
    // Источник
    MutableArraySequence<int> input_data;
    input_data.append(1); 
    input_data.append(2); 
    input_data.append(3);

    auto* gen = ctx.Allocate<CollectionGenerator<int>>(input_data);
    
    // Ридер и Райтер 
    GeneratorInputStream<int> reader(gen);
    MutableArraySequence<int> output_data;
    SequenceOutputStream<int> writer(&output_data);

    // Смешанный поток (принимает абстрактные интерфейсы)
    InputOutputStream<int> stream(&reader, &writer);

    stream.open();
    while (!stream.is_end_of_input_stream()) {
        int val = stream.read();
        stream.write(val * 10);
    }
    stream.close();

    // Проверяем запись
    EXPECT_EQ(output_data.get_length(), 3);
    EXPECT_EQ(output_data.get(0), 10);
    EXPECT_EQ(output_data.get(2), 30);
}

// ТЕСТЫ ГРАНИЧНЫХ СЛУЧАЕВ (EDGE CASES)

TEST(StreamsEdgeCases, ClosedStreamOperationsThrow) {
    LazyContext ctx;
    MutableArraySequence<int> data; data.append(1);
    
    // Тест закрытого ридера
    auto* gen = ctx.Allocate<CollectionGenerator<int>>(data);
    GeneratorInputStream<int> reader(gen);
    // НЕ вызываем open()
    EXPECT_TRUE(reader.is_end_of_stream()); // Закрытый поток выглядит как исчерпанный
    EXPECT_THROW(reader.read(), std::logic_error);

    // Тест закрытого райтера
    SequenceOutputStream<int> writer(&data);
    // НЕ вызываем open()
    EXPECT_THROW(writer.write(99), std::logic_error);
}

// Правило для бесконечного генератора
Option<int> InfRule(int index) { return Option<int>(index); }

TEST(StreamsEdgeCases, SequenceInputStreamOnInfiniteSequence) {
    LazyContext ctx;
    auto* gen = ctx.Allocate<FunctionGenerator<int>>(InfRule); 
    auto* lazy_seq = ctx.Allocate<LazySequence<int>>(gen, &ctx);

    SequenceInputStream<int> stream(lazy_seq);
    stream.open();

    // Метод is_end_of_stream должен понять, что последовательность
    // бесконечна (поймав logic_error от get_length) и вернуть false
    EXPECT_FALSE(stream.is_end_of_stream());
    
    EXPECT_EQ(stream.read(), 0);
    EXPECT_EQ(stream.read(), 1);
    EXPECT_FALSE(stream.is_end_of_stream()); 
    
    stream.close();
}

TEST(StreamsEdgeCases, SequenceOutputStreamIsolated) {
    MutableArraySequence<std::string> buffer;
    SequenceOutputStream<std::string> writer(&buffer);

    writer.open();
    EXPECT_EQ(writer.get_position(), 0);
    
    size_t new_pos = writer.write("Test1");
    EXPECT_EQ(new_pos, 1);
    EXPECT_EQ(writer.get_position(), 1);
    
    writer.write("Test2");
    writer.close();

    EXPECT_EQ(buffer.get_length(), 2);
    EXPECT_EQ(buffer.get(0), "Test1");
    EXPECT_EQ(buffer.get(1), "Test2");
}

// ТЕСТЫ ФАЙЛОВЫХ ПОТОКОВ

TEST(StreamsTest, FileOutputStreamWorks) {
    const std::string filename = "test_output.txt";
    
    {
        FileOutputStream out_stream(filename);
        out_stream.open();
        EXPECT_EQ(out_stream.get_position(), 0);
        
        out_stream.write('A');
        out_stream.write('B');
        EXPECT_EQ(out_stream.get_position(), 2);
        
        out_stream.close();
    } // out_stream уничтожен, файл точно закрыт ОС

    // Проверяем, что файл реально создался и там лежат данные
    std::ifstream file(filename, std::ios::binary);
    ASSERT_TRUE(file.is_open());
    char a, b;
    file.get(a); file.get(b);
    EXPECT_EQ(a, 'A');
    EXPECT_EQ(b, 'B');
    file.close();

    // Удаляем файл
    std::remove(filename.c_str());
}

TEST(StreamsTest, FileInputStreamWorks) {
    const std::string filename = "test_input.txt";
    
    // Сначала создадим временный файл обычным способом
    {
        std::ofstream file(filename, std::ios::binary);
        file << "FSM";
    }

    {
        FileInputStream in_stream(filename);
        EXPECT_TRUE(in_stream.is_end_of_stream()); // Пока не открыт - исчерпан
        
        in_stream.open();
        EXPECT_FALSE(in_stream.is_end_of_stream());
        
        // Читаем первую букву
        EXPECT_EQ(in_stream.read(), 'F');
        EXPECT_EQ(in_stream.get_position(), 1);

        // Файл умеет мотать назад
        // Прыгаем в начало
        EXPECT_TRUE(in_stream.is_can_seek());
        in_stream.seek(0);
        EXPECT_EQ(in_stream.get_position(), 0);
        
        // Снова читаем первую букву
        EXPECT_EQ(in_stream.read(), 'F');
        EXPECT_EQ(in_stream.read(), 'S');
        EXPECT_EQ(in_stream.read(), 'M');

        // Конец файла
        EXPECT_TRUE(in_stream.is_end_of_stream());
        EXPECT_THROW(in_stream.read(), EndOfStreamException);
        
        in_stream.close();
    }

    // Удаляем файл
    std::remove(filename.c_str());
}