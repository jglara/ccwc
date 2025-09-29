#include <cxxopts.hpp>
#include <iostream>
#include <fstream>
#include <expected>
#include <cstddef>
#include <cctype>
#include <iterator>
#include <ranges>
#include <string>

namespace rng = std::ranges;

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

using Counter = std::variant<ByteCounter, LineCounter, WordCounter>;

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

CounterCol from_options(const cxxopts::ParseResult& result) {
  CounterCol ccol;

  const bool wants_bytes = result.count("bytes") > 0;
  const bool wants_lines = result.count("lines") > 0;
  const bool wants_words = result.count("words") > 0;
  const bool wants_all = !wants_bytes && !wants_lines && !wants_words; // if not options, them all options


  if (wants_lines or wants_all) {
    ccol.counters.push_back(LineCounter{});
  };
  if (wants_words or wants_all) {
    ccol.counters.push_back(WordCounter{});
  };
  if (wants_bytes or wants_all) {
    ccol.counters.push_back(ByteCounter{});
  }
  

  return ccol;

}


std::expected<std::ifstream, std::string> get_file_from_options(const cxxopts::ParseResult& result) {
  if (!result.count("file")) {
    return std::unexpected("No file name provided");
  }

  std::ifstream file(result["file"].as<std::string>());
  if (!file) return std::unexpected("Cannot open file");
  return file;
}

int main(int argc, char* argv[]) {
  cxxopts::Options options("ccwc", "A word count utility");

  options.add_options()
      ("c,bytes", "print the byte counts", cxxopts::value<bool>()->default_value("false"))
      ("l,lines", "print the line counts", cxxopts::value<bool>()->default_value("false"))
      ("w,words", "print the word counts", cxxopts::value<bool>()->default_value("false"))
      ("h,help", "Print usage")
      ("file", "File to process", cxxopts::value<std::string>());

  options.parse_positional({"file"});
  options.positional_help("FILE");

  auto result = options.parse(argc, argv);
  if (result.count("help")) {
    std::cout << options.help() << std::endl;
    return 0;
  }

  auto ccol = from_options(result);

  
  auto counts = get_file_from_options(result)
      .transform([&ccol](std::ifstream&& ifs) {
        auto range = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                   std::istreambuf_iterator<char>{});
        return rng::fold_left(range, std::move(ccol), [](CounterCol acc, char ch) {
          return acc(ch);      
        });
      });

  if (!counts) {
    std::cout << counts.error() << '\n';
    return 1;
  }

  std::cout << *counts;
  std::cout << ' ' << result["file"].as<std::string>() << '\n';
  return 0;
}
