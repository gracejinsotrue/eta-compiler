#pragma once
#include <streambuf>
#include <ostream>

class NullBuffer : public std::streambuf {
public:
    int overflow(int c) override { return c; }
};

class NullStream : public std::ostream {
    NullBuffer nb;
public:
    NullStream() : std::ostream(&nb) {}
};