#pragma once
#include <cstddef>
#include <cctype>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include <iostream>

struct ByteCounter {
  size_t count = 0;

  void operator()(char ch) {
    ++count;
  }
};

struct LineCounter {
  size_t count = 0;
  void operator()(char ch) {
    count += static_cast<size_t>(ch == '\n');
  }
};

struct WordCounter {
  size_t count = 0;
  bool prev_is_space = true;
  void operator()(char ch) {
    const bool is_space = std::isspace(static_cast<unsigned char>(ch));
    count += static_cast<std::size_t>(prev_is_space && !is_space);
    prev_is_space = is_space;
  }
};

struct CharCounter {
  size_t count = 0;

  void operator()(char ch) {
    const auto byte = static_cast<std::uint8_t>(ch);

    if (continuations == 0) {
      if ((byte & 0x80) == 0) {
        ++count;
        return;
      }

      if (start_single_sequence(byte)) {
        return;
      }

      ++count;
      return;
    }

    if (!consume_continuation(byte)) {
      // treat prior partial sequence as invalid code point
      ++count;
      reset_sequence();
      // reprocess current byte as a fresh start
      operator()(static_cast<char>(byte));
      return;
    }

    if (continuations == 0) {
      if (codepoint < min_codepoint || codepoint > 0x10FFFF ||
          (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        ++count;
      } else {
        ++count;
      }
      reset_sequence();
    }
  }

 private:
  std::uint32_t codepoint = 0;
  std::uint32_t min_codepoint = 0;
  std::uint8_t continuations = 0;
  std::uint8_t first_continuation_min = 0x80;
  std::uint8_t first_continuation_max = 0xBF;
  bool expect_first_continuation = false;

  void reset_sequence() {
    codepoint = 0;
    min_codepoint = 0;
    continuations = 0;
    first_continuation_min = 0x80;
    first_continuation_max = 0xBF;
    expect_first_continuation = false;
  }

  bool start_single_sequence(std::uint8_t byte) {
    if (byte >= 0xC2 && byte <= 0xDF) {
      continuations = 1;
      codepoint = byte & 0x1F;
      min_codepoint = 0x80;
      first_continuation_min = 0x80;
      first_continuation_max = 0xBF;
      expect_first_continuation = true;
      return true;
    }

    if (byte >= 0xE0 && byte <= 0xEF) {
      continuations = 2;
      codepoint = byte & 0x0F;
      min_codepoint = 0x800;
      first_continuation_min = (byte == 0xE0) ? 0xA0 : 0x80;
      first_continuation_max = (byte == 0xED) ? 0x9F : 0xBF;
      expect_first_continuation = true;
      return true;
    }

    if (byte >= 0xF0 && byte <= 0xF4) {
      continuations = 3;
      codepoint = byte & 0x07;
      min_codepoint = 0x10000;
      first_continuation_min = (byte == 0xF0) ? 0x90 : 0x80;
      first_continuation_max = (byte == 0xF4) ? 0x8F : 0xBF;
      expect_first_continuation = true;
      return true;
    }

    return false;
  }

  bool consume_continuation(std::uint8_t byte) {
    if ((byte & 0xC0) != 0x80) {
      return false;
    }

    if (expect_first_continuation) {
      if (byte < first_continuation_min || byte > first_continuation_max) {
        return false;
      }
      expect_first_continuation = false;
    }

    codepoint = (codepoint << 6) | (byte & 0x3F);
    --continuations;
    return true;
  }
};

using Counter = std::variant<ByteCounter, LineCounter, WordCounter, CharCounter>;

struct CounterCol {
  std::vector<Counter> counters;

  CounterCol &operator()(char ch) {
    for (auto &counter : counters) {
      std::visit([ch](auto &c) { c(ch); }, counter);
    }
    return *this;
  }

};

std::ostream& operator<<(std::ostream& os, const CounterCol& col) {
  bool first = true;
  for (const auto& counter : col.counters) {
    const auto value = std::visit([](const auto& c) { return c.count; }, counter);
    if (!first) os << ' ';
    os << value;
    first = false;
  }
  return os;
}
