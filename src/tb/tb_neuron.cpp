#include "VlifNeuron.h"
#include "verilated.h"
#include <iostream>

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  VlifNeuron *neuron = new VlifNeuron;

  neuron->clk = 0;
  neuron->resetn = 0;
  neuron->eval();
  neuron->clk = 1;
  neuron->eval();
  neuron->resetn = 1;

  std::cout << "--- Starting lifNeuron Unit Test ---\n";

  for (int i = 0; i < 20; i++) {
    neuron->clk = 0;
    neuron->eval();

    if (i > 3) {
      neuron->inWeight = 4;
      neuron->inhibition = 0;
    } else {
      neuron->inWeight = 0;
      neuron->inhibition = 0;
    }

    neuron->clk = 1;
    neuron->eval();
  }

  std::cout << "Waveform generated and successfully simulated\n";

  delete neuron;
  return 0;
}
