#include <benchmark/benchmark.h>

#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ccwc.h"

namespace {

std::string load_fixture(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    throw std::runtime_error("Failed to open fixture: " + path);
  }
  return {std::istreambuf_iterator<char>{in}, std::istreambuf_iterator<char>{}};
}

const std::string& sample_payload() {
  static const std::string data = load_fixture("test/fixtures/test.txt");
  return data;
}

void run_counter_col(CounterCol& counters, const std::string& data) {
  for (char ch : data) {
    counters(ch);
  }
}

CounterCol make_default_counters() {
  CounterCol col;
  col.counters.emplace_back(LineCounter{});
  col.counters.emplace_back(WordCounter{});
  col.counters.emplace_back(ByteCounter{});
  return col;
}

CounterCol make_bytes_counter() {
  CounterCol col;
  col.counters.emplace_back(ByteCounter{});
  return col;
}

CounterCol make_chars_counter() {
  CounterCol col;
  col.counters.emplace_back(CharCounter{});
  return col;
}

void BM_DefaultCounters(benchmark::State& state) {
  const auto& data = sample_payload();
  for (auto _ : state) {
    auto counters = make_default_counters();
    run_counter_col(counters, data);
    benchmark::DoNotOptimize(counters);
  }
  state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * data.size());
}

void BM_BytesOnly(benchmark::State& state) {
  const auto& data = sample_payload();
  for (auto _ : state) {
    auto counters = make_bytes_counter();
    run_counter_col(counters, data);
    benchmark::DoNotOptimize(counters);
  }
  state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * data.size());
}

void BM_CharCounting(benchmark::State& state) {
  const auto& data = sample_payload();
  for (auto _ : state) {
    auto counters = make_chars_counter();
    run_counter_col(counters, data);
    benchmark::DoNotOptimize(counters);
  }
  state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * data.size());
}

void BM_CountAll(benchmark::State& state) {
  const auto& data = sample_payload();
  for (auto _ : state) {
    auto counters = make_default_counters();
    std::istringstream in(data);
    count_all(in, counters);
    benchmark::DoNotOptimize(counters);
  }
  state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * data.size());
}

BENCHMARK(BM_DefaultCounters);
BENCHMARK(BM_BytesOnly);
BENCHMARK(BM_CharCounting);
BENCHMARK(BM_CountAll);

}  // namespace

BENCHMARK_MAIN();
