#include <cxxopts.hpp>
#include <iostream>
#include <fstream>
#include <expected>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <string>

namespace rng = std::ranges;

std::expected<std::ifstream, std::string> get_file_from_options(const cxxopts::ParseResult& result) {
  if (!result.count("file")) {
    return std::unexpected("No file name provided");
  } else {
    std::ifstream f(result["file"].as<std::string>());
    if (!f) return std::unexpected("Cannot open file");

    return f;
  }
}

int main(int argc, char* argv[]) {
  cxxopts::Options options("ccwc", "A word count utility");

  options.add_options()
      ("c,bytes", "print the byte counts", cxxopts::value<bool>()->default_value("false"))
      ("l,lines", "print the line counts", cxxopts::value<bool>()->default_value("false"))
      ("h,help", "Print usage")      
      ("file", "File to process", cxxopts::value<std::string>() );

  
  options.parse_positional({"file"});
  options.positional_help("FILE");

  auto result = options.parse(argc, argv);

  if (result.count("help")) {
    std::cout << options.help() << std::endl;
    return 0;
  }
  
  if (result.count("bytes")) {
    auto c = get_file_from_options(result)
        .transform([](std::ifstream&& ifs) {
          auto r = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                 std::istreambuf_iterator<char>{});
          return static_cast<std::size_t>(rng::distance(r));
        });

    if (c) {
      std::cout << *c << "\n";
    } else {
      std::cout << c.error() << "\n";
    }
  } else if (result.count("lines")) {
    auto c = get_file_from_options(result)
        .transform([](std::ifstream&& ifs) {
          auto r = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                 std::istreambuf_iterator<char>{}) | std::views::filter([](auto c) { return (c=='\n');});
          return static_cast<std::size_t>(rng::distance(r));
        });

    if (c) {
      std::cout << *c << "\n";
    } else {
      std::cout << c.error() << "\n";
    }
        
  } else {
    std::cout << "No options given" << "\n";
  }

  return 0;
}
