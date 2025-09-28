#include <cxxopts.hpp>
#include <iostream>
#include <fstream>
#include <expected>
#include <cstddef>
#include <cctype>
#include <iterator>
#include <ranges>
#include <string>
#include <locale>

namespace rng = std::ranges;

struct count_acum_t {
  std::size_t chars = 0;
  std::size_t bytes = 0;
  std::size_t lines = 0;
  std::size_t words = 0;
  bool prev_is_space = true;

  static void print_selected(const count_acum_t& counts,
                             const cxxopts::ParseResult& options,
                             std::ostream& os = std::cout) {
    bool first = true;
    if (options.count("lines")) {
      os << counts.lines;
      first = false;
    }
    if (options.count("words")) {
      if (!first) os << ' ';
      os << counts.words;
      first = false;
    }
    if (options.count("bytes")) {
      if (!first) os << ' ';
      os << counts.bytes;
    }
    if (options.count("chars")) {
      if (!first) os << ' ';
      os << counts.chars;
    }
  }
};

std::expected<std::wifstream, std::string> get_file_from_options(const cxxopts::ParseResult& result) {
  if (!result.count("file")) {
    return std::unexpected("No file name provided");
  }

  std::wifstream file(result["file"].as<std::string>());
  if (!file) return std::unexpected("Cannot open file");
  file.imbue(std::locale(""));
  return file;
}

int main(int argc, char* argv[]) {
  cxxopts::Options options("ccwc", "A word count utility");

  options.add_options()
      ("c,bytes", "print the byte counts", cxxopts::value<bool>()->default_value("false"))
      ("m,chars", "print the char counts", cxxopts::value<bool>()->default_value("false"))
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

  const bool wants_bytes = result.count("bytes") > 0;
  const bool wants_chars = result.count("chars") > 0;
  const bool wants_lines = result.count("lines") > 0;
  const bool wants_words = result.count("words") > 0;

  if (!wants_bytes && !wants_lines && !wants_words && !wants_chars) {
    std::cout << "No options given" << '\n';
    return 0;
  }

  auto counts = get_file_from_options(result)
      .transform([=](std::wifstream&& ifs) {

        auto range = rng::subrange(std::istreambuf_iterator<wchar_t>{ifs},
                                   std::istreambuf_iterator<wchar_t>{});
        return rng::fold_left(range, count_acum_t{}, [](count_acum_t acc, wchar_t ch) {
          ++acc.chars;
          if (ch == L'\n') ++acc.lines;

          const bool is_space = false;
          acc.words = acc.words + static_cast<std::size_t>(acc.prev_is_space && !is_space);
          acc.prev_is_space = is_space;

          return acc;
        });
      });


  if (!counts) {
    std::cout << counts.error() << '\n';
    return 1;
  }

  count_acum_t::print_selected(*counts, result);
  std::cout << ' ' << result["file"].as<std::string>() << '\n';
  return 0;
}
