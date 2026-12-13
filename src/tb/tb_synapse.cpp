#include "VlifSynapse.h"
#include "verilated.h"
#include <iostream>

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  VlifSynapse *synapse = new VlifSynapse;

  synapse->clk = 0;
  synapse->resetn = 0;
  synapse->eval();
  synapse->clk = 1;
  synapse->eval();
  synapse->resetn = 1;
  synapse->enable = 1;

  std::cout << "--- Starting lifSynapse Unit Test ---\n";

  for (int i = 0; i < 20; i++) {
    synapse->clk = 0;
    synapse->eval();

    if (i == 3) {
      synapse->preSpike = 1;
      synapse->postSpike = 0;
    } else if (i == 7) {
      synapse->preSpike = 0;
      synapse->postSpike = 1;
    } else if (i == 12) {
      synapse->preSpike = 1;
      synapse->postSpike = 0;
    } else {
      synapse->preSpike = 0;
      synapse->postSpike = 0;
    }

    synapse->clk = 1;
    synapse->eval();

    std::cout << (int)synapse->weight << "\n";
  }

  delete synapse;
  return 0;
}
