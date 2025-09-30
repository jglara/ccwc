#include <clocale>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "ccwc.h"

namespace {

template <typename Counter>
void feed(Counter& counter, std::string_view data) {
  for (char ch : data) {
    counter(ch);
  }
}

}  // namespace

TEST(ByteCounterTest, CountsAllBytes) {
  ByteCounter counter;
  feed(counter, "hello\nworld");
  EXPECT_EQ(counter.count, 11);
}

TEST(LineCounterTest, CountsLineBreaks) {
  LineCounter counter;
  feed(counter, "one\ntwo\nthree");
  EXPECT_EQ(counter.count, 2);
}

TEST(WordCounterTest, TracksTransitionsOutOfWhitespace) {
  WordCounter counter;
  feed(counter, "  spaced   words\nnext");
  EXPECT_EQ(counter.count, 3);
}

TEST(CharCounterTest, HandlesMultibyteUtf8) {
  std::setlocale(LC_ALL, "");
  CharCounter counter;
  const char* utf8 = "Ångström";  // 8 glyphs, includes multibyte characters
  feed(counter, utf8);
  
  EXPECT_EQ(counter.count, 8);
}

TEST(CharCounterTest, RecoversFromInvalidSequences) {
  std::setlocale(LC_ALL, "");
  CharCounter counter;
  const std::vector<char> data = {
      static_cast<char>(0xC3), static_cast<char>(0x28), 'A'};  // invalid lead + ASCII
  for (char ch : data) counter(ch);
  
  EXPECT_EQ(counter.count, 3);
}

TEST(CounterColTest, BroadcastsToAllCounters) {
  CounterCol col;
  col.counters.emplace_back(ByteCounter{});
  col.counters.emplace_back(LineCounter{});
  col.counters.emplace_back(WordCounter{});
  feed(col, "line one\nline two\n");


  const auto byte_count = std::get<ByteCounter>(col.counters[0]).count;
  const auto line_count = std::get<LineCounter>(col.counters[1]).count;
  const auto word_count = std::get<WordCounter>(col.counters[2]).count;

  EXPECT_EQ(byte_count, 18);
  EXPECT_EQ(line_count, 2);
  EXPECT_EQ(word_count, 4);
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
