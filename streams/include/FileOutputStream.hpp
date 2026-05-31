#pragma once
#include "StreamInterfaces.hpp"
#include <fstream>
#include <string>
#include <stdexcept>

class FileOutputStream : public IOutputStream<char> {
private:
    std::ofstream file;
    std::string filepath;
    size_t position = 0;

public:
    explicit FileOutputStream(const std::string& path) : filepath(path) {}

    void open() override {
        if (!file.is_open()) {
            // Открываем файл, флаг trunc очищает файл если он уже существовал
            file.open(filepath, std::ios::binary | std::ios::trunc);
            if (!file) {
                throw std::runtime_error("Cannot open file: " + filepath);
            }
        }
        position = 0;
    }

    void close() override {
        if (file.is_open()) file.close();
    }

    size_t write(const char& item) override {
        if (!file.is_open()) {
            throw std::logic_error("Stream closed");
        }
        file.put(item);
        return ++position;
    }

    size_t get_position() const override { return position; }
};