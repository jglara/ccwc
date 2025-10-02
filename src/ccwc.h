#pragma once
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <variant>
#include <vector>
#include <iostream>

struct ByteCounter {
  size_t count = 0;

  void operator()(char ch);
};

struct LineCounter {
  size_t count = 0;
  void operator()(char ch);
};

struct WordCounter {
  size_t count = 0;
  bool prev_is_space = true;
  void operator()(char ch);
};

struct CharCounter {
  size_t count = 0;

  void operator()(char ch);

 private:
  std::uint32_t codepoint = 0;
  std::uint32_t min_codepoint = 0;
  std::uint8_t continuations = 0;
  std::uint8_t first_continuation_min = 0x80;
  std::uint8_t first_continuation_max = 0xBF;
  bool expect_first_continuation = false;

  void reset_sequence();
  bool start_single_sequence(std::uint8_t byte);
  bool consume_continuation(std::uint8_t byte);
};

using Counter = std::variant<ByteCounter, LineCounter, WordCounter, CharCounter>;

struct CounterCol {
  std::vector<Counter> counters;

  CounterCol &operator()(char ch);

};

std::ostream& operator<<(std::ostream& os, const CounterCol& col);

void count_all(std::istream& in, CounterCol& ccol);
