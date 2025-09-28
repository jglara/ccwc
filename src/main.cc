#include <cxxopts.hpp>
#include <iostream>
#include <fstream>
#include <expected>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <ranges>
#include <string>

namespace rng = std::ranges;

struct count_acum_t {
  std::size_t bytes = 0;
  std::size_t lines = 0;
};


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
      ("h,help", "Print usage")
      ("file", "File to process", cxxopts::value<std::string>());

  options.parse_positional({"file"});
  options.positional_help("FILE");

  auto result = options.parse(argc, argv);
  if (result.count("help")) {
    std::cout << options.help() << std::endl;
    return 0;
  }


  auto counts = get_file_from_options(result)
      .transform([](std::ifstream&& ifs) {
        auto range = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                   std::istreambuf_iterator<char>{});
        return rng::fold_left(range, count_acum_t{0,0}, [](count_acum_t acc, char ch) {
          ++acc.bytes;
          if (ch == '\n') ++acc.lines;
          return acc;
        });
      });

  if (!counts) {
    std::cout << counts.error() << '\n';
    return 1;
  }

  if (result.count("bytes")) {
    std::cout << (*counts).bytes << " ";  
  }
  if (result.count("lines")) {
    std::cout << (*counts).lines << " ";  
  }
  std::cout << result["file"].as<std::string>() << "\n";
  return 0;
}
