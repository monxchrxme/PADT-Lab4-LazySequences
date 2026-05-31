#pragma once
#include "StreamInterfaces.hpp"
#include "StreamExceptions.hpp"
#include <fstream>
#include <string>
#include <stdexcept>

class FileInputStream : public IInputStream<char> {
private:
    mutable std::ifstream file;
    std::string filepath;
    size_t position = 0;

public:
    explicit FileInputStream(const std::string& path) : filepath(path) {}

    void open() override {
        if (!file.is_open()) {
            file.open(filepath, std::ios::binary);
            if (!file) {
                throw std::runtime_error("Cannot open file: " + filepath);
            }
        }
        position = 0;
        file.seekg(0, std::ios::beg);
    }

    void close() override {
        if (file.is_open()) file.close();
    }

    bool is_end_of_stream() const override {
        if (!file.is_open()) return true;
        return file.eof() || file.peek() == EOF;
    }

    char read() override {
        if (!file.is_open()) {
            throw std::logic_error("Stream closed");
        }
        if (is_end_of_stream()) {
            throw EndOfStreamException();
        }
        char c;
        file.get(c);
        position++;
        return c;
    }

    size_t get_position() const override { return position; }

    // Файловый поток умеет перемещаться
    bool is_can_seek() const override { return true; }
    bool is_can_go_back() const override { return true; }

    size_t seek(size_t index) override {
        if (!file.is_open()) throw std::logic_error("Stream closed");
        
        file.seekg(index, std::ios::beg);
        position = index;
        return position;
    }
};