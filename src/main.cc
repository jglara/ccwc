#include <clocale>
#include <cxxopts.hpp>
#include <expected>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <ranges>
#include <string>
#include <utility>

#include "ccwc.h"

namespace rng = std::ranges;

CounterCol from_options(const cxxopts::ParseResult& result) {
  CounterCol ccol;

  const bool wants_bytes = result.count("bytes") > 0;
  const bool wants_lines = result.count("lines") > 0;
  const bool wants_words = result.count("words") > 0;
  const bool wants_chars = result.count("chars") > 0;
  const bool wants_all = !wants_bytes && !wants_lines && !wants_words && !wants_chars; // if not options, them all options but chars


  if (wants_lines or wants_all) {
    ccol.counters.push_back(LineCounter{});
  };
  if (wants_words or wants_all) {
    ccol.counters.push_back(WordCounter{});
  };
  if (wants_chars) { // not a default option
    ccol.counters.push_back(CharCounter{});
  }
  if (wants_bytes or wants_all) {
    ccol.counters.push_back(ByteCounter{});
  }
  
  

  return ccol;

}

struct input_stream {
  std::istream* stream{&std::cin};
  std::unique_ptr<std::ifstream> file;
};

std::expected<input_stream, std::string> get_file_from_options(const cxxopts::ParseResult& result) {
  input_stream input;

  if (!result.count("file")) {
    return input;
  }

  auto path = result["file"].as<std::string>();
  auto file = std::make_unique<std::ifstream>(path, std::ios::in | std::ios::binary);
  if (!file->is_open()) {
    return std::unexpected("Cannot open file");
  }

  input.stream = file.get();
  input.file = std::move(file);
  return input;
}

int main(int argc, char* argv[]) {
  std::setlocale(LC_ALL, "");
  cxxopts::Options options("ccwc", "A word count utility");

  options.add_options()
      ("c,bytes", "print the byte counts", cxxopts::value<bool>()->default_value("false"))
      ("l,lines", "print the line counts", cxxopts::value<bool>()->default_value("false"))
      ("w,words", "print the word counts", cxxopts::value<bool>()->default_value("false"))
      ("m,chars", "print the char counts", cxxopts::value<bool>()->default_value("false"))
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
      .transform([ccol = std::move(ccol)](input_stream input) mutable {
        auto& ifs = *input.stream;
        auto range = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                   std::istreambuf_iterator<char>{});
        auto acc = rng::fold_left(range, std::move(ccol), [](CounterCol acc, char ch) {
          acc(ch);
          return acc;
        });
        return acc;
      });

  if (!counts) {
    std::cout << counts.error() << '\n';
    return 1;
  }

  std::cout << *counts;
  if (result.count("file")) {
    std::cout << ' ' << result["file"].as<std::string>();
  }
  std::cout << '\n';
  return 0;
}
