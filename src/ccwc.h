#pragma once
#include <cstddef>
#include <array>
#include <cctype>
#include <cwchar>
#include <cstring>
#include <variant>
#include <vector>
#include <iostream>
#include <climits>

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

    buffer[buffered] = ch; ++buffered;
    
    wchar_t wc;
    const std::size_t result = std::mbrtowc(&wc, buffer.data(), buffered, &state);
    if (result == static_cast<std::size_t>(-2)) {
        return; // need more bytes for a complete character
    } else if (result == static_cast<std::size_t>(-1) || buffered == buffer.size()) {
        // encoding error: count first byte as 1 char, remove it and start again
        ++count;
        std::memmove(buffer.data(), buffer.data() + 1, buffered - 1);
        --buffered;
        state = std::mbstate_t{};
        return;
    } else { // completed 1 char
      ++count;
      const std::size_t consumed = result ? result : 1;
      if (buffered > consumed) {
        std::memmove(buffer.data(), buffer.data() + consumed, buffered - consumed);
      }
      buffered -= consumed;
      state = std::mbstate_t{};
    }

  }

  private:
    std::mbstate_t state{};
    std::array<char, MB_LEN_MAX> buffer{};
    std::size_t buffered = 0;

};

using Counter = std::variant<ByteCounter, LineCounter, WordCounter, CharCounter>;

struct CounterCol {
  std::vector<Counter> counters;

  CounterCol &operator()(char ch) {

    for(auto &counter: counters) {
      std::visit([ch](auto &c){ c(ch); }, counter);
    };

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
