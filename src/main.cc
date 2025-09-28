#include <cxxopts.hpp>
#include <iostream>
#include <fstream>
#include <expected>
#include <cstddef>
#include <iterator>
#include <optional>
#include <numeric>
#include <ranges>
#include <string>

namespace rng = std::ranges;

struct count_acum_t {
  std::optional<std::size_t> bytes;
  std::optional<std::size_t> lines;

  static count_acum_t from_options(const cxxopts::ParseResult& options) {
    count_acum_t counts{};
    if (options.count("bytes")) counts.bytes = 0U;
    if (options.count("lines")) counts.lines = 0U;
    return counts;
  }
};

std::ostream& operator<<(std::ostream& os, const count_acum_t& counts) {
  if (counts.bytes) os << *counts.bytes << ' ';
  if (counts.lines) os << *counts.lines << ' ';
  return os;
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
      ("h,help", "Print usage")
      ("file", "File to process", cxxopts::value<std::string>());

  options.parse_positional({"file"});
  options.positional_help("FILE");

  auto result = options.parse(argc, argv);
  if (result.count("help")) {
    std::cout << options.help() << std::endl;
    return 0;
  }

  auto init = count_acum_t::from_options(result);
  if (!init.bytes && !init.lines) {
    std::cout << "No options given" << '\n';
    return 0;
  }

  auto counts = get_file_from_options(result)
      .transform([init](std::ifstream&& ifs) {
        auto range = rng::subrange(std::istreambuf_iterator<char>{ifs},
                                   std::istreambuf_iterator<char>{});
        return rng::fold_left(range, init, [](count_acum_t acc, char ch) {
          if (acc.bytes) ++(*acc.bytes);
          if (acc.lines && ch == '\n') ++(*acc.lines);
          return acc;
        });
      });

  if (!counts) {
    std::cout << counts.error() << '\n';
    return 1;
  }


  std::cout << *counts << result["file"].as<std::string>() << "\n";
  return 0;
}
