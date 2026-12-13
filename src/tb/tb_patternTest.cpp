// tb_patternTest.cpp
//
// Verilator testbench for lifNetwork: drives 3 fixed, distinct input patterns
// across the 15-neuron input layer, in randomized presentation order, and
// dumps a VCD for inspection in GTKWave.
//
// Goal: after training, check whether the 4 hidden neurons specialize
// (each ends up strongly weighted toward a different pattern) or collapse
// (one neuron dominates across all patterns while the others stay flat).
//
// ASSUMPTIONS (verify/adjust against your actual design before trusting
// results):
//   1. resetn is active-low, held low for RESET_CYCLES then deasserted -
//      matching the convention implied by your earlier LFSR/resetn bug fix.
//   2. `inputs` is a static per-neuron intensity value (0-63 for 6-bit) that
//      lifEncoderLayer continuously samples each cycle to generate spikes
//      (e.g. LFSR-compare rate encoding). If your encoder instead expects a
//      single pulsed/latched intensity rather than a held value, change how
//      setPattern() drives `inputs`.
//   3. Each pattern is held for PATTERN_CYCLES clock cycles - long enough for
//      LIF integration + STDP updates to actually move weights. This is a
//      guess; watch the VCD and increase if weights aren't visibly settling.
//   4. Top-level module name is `lifNetwork` -> Verilator generates
//      `VlifNetwork.h` / class `VlifNetwork`. Adjust the include/class name
//      if your Verilator naming differs.
//   5. synapticWeightsOne is an internal signal (not a top-level port). With
//      `--trace` Verilator will still dump it into the VCD as a hierarchical
//      signal (something like
//      TOP.lifNetwork.synapseLayerOne.synapticWeights) as long as it's not
//      optimized away - if it doesn't show up, you likely need
//      `/*verilator public*/` on that signal or a debug output port.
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
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

static constexpr int DATA_WIDTH = 6;
static constexpr int INPUT_NEURONS = 15;
static constexpr int NUM_PATTERNS = 3;
static constexpr int NUM_NEURONS = 4;
static constexpr int RESET_CYCLES = 10;
static constexpr int PATTERN_CYCLES =
    500; // hold each pattern this many clk cycles
static constexpr int PRESENTATIONS_PER_PATTERN =
    240; // repeats per pattern, total trials = NUM_PATTERNS * this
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

// Same as tick(), but also samples outputSpike on the rising edge and
// accumulates a per-neuron spike count for whichever pattern is currently
// being presented. Used to compute "% of cycles this neuron spiked while
// pattern X was active" over the full presentation window, not just a
// single end-of-window snapshot.
static void tickAndSample(VlifNetwork *dut, VerilatedVcdC *trace,
                          uint64_t spikeCounts[NUM_PATTERNS][NUM_NEURONS],
                          int patIdx) {
  dut->clk = 0;
  dut->eval();
  trace->dump(g_simTime++);
  dut->clk = 1;
  dut->eval();
  trace->dump(g_simTime++);

  unsigned out = (unsigned)dut->outputSpike;
  for (int n = 0; n < NUM_NEURONS; ++n) {
    if (out & (1u << n))
      spikeCounts[patIdx][n]++;
  }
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

  // Per-pattern, per-neuron spike counts accumulated across ALL cycles of
  // ALL presentations of that pattern (not just a final-cycle snapshot).
  uint64_t spikeCounts[NUM_PATTERNS][NUM_NEURONS] = {};
  uint64_t totalCyclesPerPattern[NUM_PATTERNS] = {};

  // --- Run ---
  for (size_t trial = 0; trial < order.size(); ++trial) {
    int patIdx = order[trial];
    setPattern(dut, patterns[patIdx]);

    for (int c = 0; c < PATTERN_CYCLES; ++c) {
      tickAndSample(dut, trace, spikeCounts, patIdx);
    }
    totalCyclesPerPattern[patIdx] += PATTERN_CYCLES;

    // Log which pattern + a snapshot of outputSpike so you can eyeball
    // whether different patterns are already driving different hidden
    // neurons even mid-run (collapse usually shows up as one bit of
    // outputSpike dominating regardless of which pattern is active).
    std::cout << "trial " << trial << " pattern " << patIdx << " outputSpike=0x"
              << std::hex << (unsigned)dut->outputSpike << std::dec << "\n";
  }

  // --- Per-neuron, per-pattern spike percentage summary ---
  // 100% = that neuron spiked on every single cycle that pattern was
  // presented, across all its presentations. Aiming for this to approach
  // 100% for exactly one neuron per pattern (clean specialization) and
  // near 0% for that neuron under the other patterns.
  std::cout << "\n=== Spike percentage by neuron and pattern ===\n";
  std::cout << "         ";
  for (int n = 0; n < NUM_NEURONS; ++n) {
    std::cout << "neuron" << n << "   ";
  }
  std::cout << "\n";
  for (int p = 0; p < NUM_PATTERNS; ++p) {
    std::cout << "pattern " << p << " ";
    for (int n = 0; n < NUM_NEURONS; ++n) {
      double pct = totalCyclesPerPattern[p] == 0
                       ? 0.0
                       : 100.0 * (double)spikeCounts[p][n] /
                             (double)totalCyclesPerPattern[p];
      std::cout << std::fixed << std::setprecision(1) << std::setw(6) << pct
                << "%  ";
    }
    std::cout << "  (" << totalCyclesPerPattern[p] << " cycles total)\n";
  }
  std::cout << "\nGoal: each pattern should push exactly one neuron's "
            << "percentage toward 100% while the other three stay low, "
            << "and that \"winning\" neuron should be different for each "
            << "pattern. Same neuron winning multiple patterns, or no "
            << "neuron clearly separating from the rest, means "
            << "inhibition/threshold/theta still need tuning.\n";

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
