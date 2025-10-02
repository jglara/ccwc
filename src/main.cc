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

CounterCol from_options(const cxxopts::ParseResult& parsed_options) {
  CounterCol ccol;

  const bool wants_bytes = parsed_options.count("bytes") > 0;
  const bool wants_lines = parsed_options.count("lines") > 0;
  const bool wants_words = parsed_options.count("words") > 0;
  const bool wants_chars = parsed_options.count("chars") > 0;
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

std::expected<input_stream, std::string> get_file_from_options(const cxxopts::ParseResult& parsed_options) {
  input_stream input;

  if (!parsed_options.count("file")) {
    return input;
  }

  auto path = parsed_options["file"].as<std::string>();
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

  auto parsed_options = options.parse(argc, argv);
  if (parsed_options.count("help")) {
    std::cout << options.help() << std::endl;
    return 0;
  }

  auto counts = get_file_from_options(parsed_options)
      .transform([ccol = from_options(parsed_options)](input_stream input) mutable {
        auto& ifs = *input.stream;
        auto range = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                   std::istreambuf_iterator<char>{});

        rng::for_each(range, [&ccol] (char ch) {
            ccol(ch);
        });
        
        return ccol;
      });

  if (!counts) {
    std::cout << counts.error() << '\n';
    return 1;
  }

  std::cout << *counts;
  if (parsed_options.count("file")) {
    std::cout << ' ' << parsed_options["file"].as<std::string>();
  }
  std::cout << '\n';
  return 0;
}
