// tb_lifNetwork.cpp
//
// Verilator testbench for lifNetwork: drives 3 fixed, distinct input patterns
// across the 15-neuron input layer, in randomized presentation order, and
// dumps a VCD for inspection in GTKWave.
//
// Goal: after training, check whether the 4 hidden neurons specialize
// (each ends up strongly weighted toward a different pattern) or collapse
// (one neuron dominates across all patterns while the others stay flat).
//
// Build (adjust paths/module name as needed):
//   verilator --cc --exe --build --trace -Wall \
//       -CFLAGS "-std=c++17" \
//       tb_lifNetwork.cpp lifNetwork.sv <other .sv files as needed> \
//       --top-module lifNetwork -o tb_lifNetwork
//   ./obj_dir/tb_lifNetwork

#include "VlifNetwork.h"
#include <verilated.h>
#include <verilated_vcd_c.h>

#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>

static constexpr int DATA_WIDTH = 6;
static constexpr int INPUT_NEURONS = 15;
static constexpr int NUM_PATTERNS = 3;
static constexpr int RESET_CYCLES = 10;
static constexpr int PATTERN_CYCLES =
    500; // hold each pattern this many clk cycles
static constexpr int PRESENTATIONS_PER_PATTERN =
    40; // repeats per pattern, total trials = NUM_PATTERNS * this
static constexpr uint8_t HIGH_INTENSITY = 60; // near max for 6-bit (0-63)
static constexpr uint8_t LOW_INTENSITY = 0;

static vluint64_t g_simTime = 0;

// Three fixed, non-overlapping input patterns over 15 input neurons:
//   Pattern A -> neurons 0-4 active
//   Pattern B -> neurons 5-9 active
//   Pattern C -> neurons 10-14 active
using Pattern = std::array<uint8_t, INPUT_NEURONS>;

static Pattern makePattern(int activeStart, int activeCount) {
  Pattern p{};
  p.fill(LOW_INTENSITY);
  for (int i = activeStart; i < activeStart + activeCount; ++i) {
    p[i] = HIGH_INTENSITY;
  }
  return p;
}

// Pack a Pattern into the flattened bit vector lifNetwork expects for
// `inputs` (packed array [INPUT_NEURONS-1:0][DATA_WIDTH-1:0]).
// Verilator represents this as a flat array of VlWide/uint32_t words
// depending on total width; for INPUT_NEURONS*DATA_WIDTH = 90 bits,
// Verilator will expose `inputs` as a VlWide<3> (3 x 32-bit words) on
// most versions. Adjust indexing below if your generated header differs -
// check VlifNetwork.h after building once to confirm the exact type.
static void setPattern(VlifNetwork *dut, const Pattern &pat) {
  // Zero first
  for (int w = 0; w < 3; ++w)
    dut->inputs[w] = 0;

  for (int n = 0; n < INPUT_NEURONS; ++n) {
    uint32_t val = pat[n] & ((1u << DATA_WIDTH) - 1);
    int bitOffset = n * DATA_WIDTH;
    int word = bitOffset / 32;
    int bit = bitOffset % 32;

    dut->inputs[word] |= (val << bit);
    // handle field crossing a 32-bit word boundary
    if (bit + DATA_WIDTH > 32 && word + 1 < 3) {
      dut->inputs[word + 1] |= (val >> (32 - bit));
    }
  }
}

static void tick(VlifNetwork *dut, VerilatedVcdC *trace) {
  dut->clk = 0;
  dut->eval();
  trace->dump(g_simTime++);
  dut->clk = 1;
  dut->eval();
  trace->dump(g_simTime++);
}

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  Verilated::traceEverOn(true);

  VlifNetwork *dut = new VlifNetwork;
  VerilatedVcdC *trace = new VerilatedVcdC;
  dut->trace(
      trace,
      99); // trace depth 99 -> capture internal hierarchy (weights included)
  trace->open("lifNetwork_test.vcd");

  // --- Reset ---
  dut->resetn = 0;
  for (int w = 0; w < 3; ++w)
    dut->inputs[w] = 0;
  for (int i = 0; i < RESET_CYCLES; ++i)
    tick(dut, trace);
  dut->resetn = 1;
  tick(dut, trace);

  // --- Build the 3 fixed patterns ---
  std::vector<Pattern> patterns = {
      makePattern(0, 5), // Pattern A: neurons 0-4
      makePattern(5, 5), // Pattern B: neurons 5-9
      makePattern(10, 5) // Pattern C: neurons 10-14
  };

  // --- Build randomized presentation order ---
  std::vector<int> order;
  for (int p = 0; p < NUM_PATTERNS; ++p) {
    for (int r = 0; r < PRESENTATIONS_PER_PATTERN; ++r)
      order.push_back(p);
  }
  std::mt19937 rng(42); // fixed seed for reproducibility
  std::shuffle(order.begin(), order.end(), rng);

  std::cout << "Presenting " << order.size() << " total pattern trials ("
            << PRESENTATIONS_PER_PATTERN << " each of " << NUM_PATTERNS
            << " patterns), " << PATTERN_CYCLES << " cycles per trial.\n";

  // --- Run ---
  for (size_t trial = 0; trial < order.size(); ++trial) {
    int patIdx = order[trial];
    setPattern(dut, patterns[patIdx]);

    for (int c = 0; c < PATTERN_CYCLES; ++c) {
      tick(dut, trace);
    }

    // Log which pattern + a snapshot of outputSpike so you can eyeball
    // whether different patterns are already driving different hidden
    // neurons even mid-run (collapse usually shows up as one bit of
    // outputSpike dominating regardless of which pattern is active).
    std::cout << "trial " << trial << " pattern " << patIdx << " outputSpike=0x"
              << std::hex << (unsigned)dut->outputSpike << std::dec << "\n";
  }

  // --- Idle a bit at the end, then close out ---
  for (int i = 0; i < RESET_CYCLES; ++i)
    tick(dut, trace);

  trace->close();
  dut->final();
  delete dut;
  delete trace;

  std::cout << "\nDone. Open lifNetwork_test.vcd in GTKWave and inspect the "
            << "internal synapticWeightsOne signal (hierarchical path under "
            << "synapseLayerOne) at the end of the run.\n"
            << "Collapse looks like: one hidden neuron's row of weights "
            << "high across ALL patterns, other three flat/low.\n"
            << "Specialization looks like: each hidden neuron's weights "
            << "concentrated on inputs from ONE pattern.\n";

  return 0;
}
