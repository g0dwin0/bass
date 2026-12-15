#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "agb.hpp"

namespace fs = std::filesystem;

template <size_t N>
std::array<u32, N> words(std::istream& input) {
  std::array<u32, N> data;
  input.read(reinterpret_cast<char*>(data.data()), N * sizeof(u32));
  if constexpr (std::endian::native == std::endian::big) {
    for (auto& value : data)
      value = std::byteswap(value);
  }
  return data;
}

struct State {
  Registers regs;
  u32 decode, fetch;
};

State read_state(std::istream& input, u32 kind) {
  auto [size, tag] = words<2>(input);
  if (size != 168 || tag != kind) throw std::runtime_error("Invalid CPU state");
  const auto data = words<40>(input);
  State state{};
  auto& r = state.regs;
  std::copy_n(data.begin(), 16, r.r);
  std::copy_n(data.begin() + 16, 7, r.fiq_r + 8);
  std::copy_n(data.begin() + 23, 2, r.svc_r + 13);
  std::copy_n(data.begin() + 25, 2, r.abt_r + 13);
  std::copy_n(data.begin() + 27, 2, r.irq_r + 13);
  std::copy_n(data.begin() + 29, 2, r.und_r + 13);
  r.CPSR.value = data[31];
  r.SPSR_fiq   = data[32];
  r.SPSR_svc   = data[33];
  r.SPSR_abt   = data[34];
  r.SPSR_irq   = data[35];
  r.SPSR_und   = data[36];
  state.decode = data[37];
  state.fetch  = data[38];
  return state;
}

struct Mismatch {
  const char* field;
};

u32 Bus::sst_access(u32 address, u8 size, std::optional<u32> write) {
  if (next_transaction >= transactions.size()) throw Mismatch{"unexpected bus access"};
  const auto& tx = transactions[next_transaction++];
  if ((tx.kind == WRITE) != write.has_value()) throw Mismatch{"bus direction"};
  if (tx.size != size) throw Mismatch{"bus width"};
  if ((tx.addr & ~(size - 1u)) != address) throw Mismatch{"bus address"};
  if (write && *write != tx.data) throw Mismatch{"write data"};
  return tx.data;
}

void check_state(const ARM7TDMI& cpu, const State& expected) {
  const auto& a = cpu.regs;
  const auto& b = expected.regs;
  if (!std::equal(a.r, a.r + 15, b.r)) throw Mismatch{"R0-R14"};
  if (a.r[15] != b.r[15]) throw Mismatch{"R15"};
  if (!std::ranges::equal(a.fiq_r, b.fiq_r) || !std::ranges::equal(a.svc_r, b.svc_r) || !std::ranges::equal(a.abt_r, b.abt_r) || !std::ranges::equal(a.irq_r, b.irq_r) ||
      !std::ranges::equal(a.und_r, b.und_r))
    throw Mismatch{"banked registers"};
  if (a.CPSR.value != b.CPSR.value) throw Mismatch{"CPSR"};
  if (a.SPSR_fiq != b.SPSR_fiq || a.SPSR_svc != b.SPSR_svc || a.SPSR_abt != b.SPSR_abt || a.SPSR_irq != b.SPSR_irq || a.SPSR_und != b.SPSR_und) throw Mismatch{"SPSR"};
  if (cpu.pipeline.decode != expected.decode || cpu.pipeline.fetch != expected.fetch) throw Mismatch{"pipeline"};
}

void run_case(AGB& agb, std::istream& input) {
  const auto [length]           = words<1>(input);
  const auto initial            = read_state(input, 1);
  const auto expected           = read_state(input, 2);
  const auto [size, tag, count] = words<3>(input);
  if (tag != 3 || size != 12 + count * 24ULL || length != 356ULL + size) throw std::runtime_error("Invalid transaction block");
  auto& bus = agb.bus;
  bus.transactions.clear();
  bus.next_transaction = 0;
  for (u32 i = 0; i < count; ++i) {
    const auto [kind, width, address, data, cycle, access] = words<6>(input);
    if (kind > WRITE || (width != 1 && width != 2 && width != 4)) throw std::runtime_error("Invalid transaction");
    bus.transactions.push_back({.kind = static_cast<SST_ACCESS_TYPE>(kind), .size = static_cast<u8>(width), .addr = address, .data = data});
  }
  const auto [bytes, type, opcode, base] = words<4>(input);
  if (bytes != 16 || type != 4) throw std::runtime_error("Invalid opcode block");

  auto& cpu            = agb.cpu;
  cpu.regs             = initial.regs;
  cpu.pipeline         = {};
  cpu.pipeline.decode  = initial.decode;
  cpu.pipeline.fetch   = initial.fetch;
  cpu.flushed_pipeline = false;
  cpu.step();
  if (bus.next_transaction != count) throw Mismatch{"missing bus access"};
  check_state(cpu, expected);
}

int main(int argc, char** argv) try {
  if (argc != 2) throw std::runtime_error("Usage: bass-sst <SingleStepTests/ARM7TDMI/v1>");
  std::vector<fs::path> files;
  for (const auto& entry : fs::directory_iterator(argv[1])) {
    if (entry.is_regular_file() && entry.path().string().ends_with(".json.bin")) files.push_back(entry.path());
  }
  if (files.empty()) throw std::runtime_error("No ARM7TDMI .json.bin files found");
  std::ranges::sort(files);
  spdlog::set_level(spdlog::level::off);
#ifdef _WIN32
  if (!std::freopen("NUL", "w", stdout)) throw std::runtime_error("Cannot redirect trace output");
#else
  if (!std::freopen("/dev/null", "w", stdout)) throw std::runtime_error("Cannot redirect trace output");
#endif
  AGB agb{};
  size_t total = 0, failed = 0;
  for (const auto& file : files) {
    std::ifstream input(file, std::ios::binary);
    input.exceptions(std::ios::failbit | std::ios::badbit);
    const auto [magic, count] = words<2>(input);
    if (magic != 0xD33DBAE0 || !count) throw std::runtime_error("Invalid vector file: " + file.string());
    u32 failures = 0;
    for (u32 i = 0; i < count; ++i) {
      try {
        run_case(agb, input);
      } catch (Mismatch error) {
        if (failures == 0) fmt::println(stderr, "{}[{}]: {}", file.filename().string(), i, error.field);
        ++failures;
      }
    }
    fmt::println(stderr, "{}: {}/{} passed", file.filename().string(), count - failures, count);
    total += count;
    failed += failures;
  }
  fmt::println(stderr, "Total: {}/{} passed, {} failed", total - failed, total, failed);
  return failed != 0;
} catch (const std::exception& error) {
  fmt::println(stderr, "{}", error.what());
  return 1;
}
