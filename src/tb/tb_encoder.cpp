#include "VlifEncoder.h"
#include "verilated.h"
#include <iostream>

int main(int argc, char **argv) {
  Verilated::commandArgs(argc, argv);
  VlifEncoder *encoder = new VlifEncoder;

  encoder->clk = 0;
  encoder->resetn = 0;
  encoder->enable = 1;
  encoder->eval();
  encoder->clk = 1;
  encoder->eval();
  encoder->resetn = 1;

  std::cout << "--- Starting lifEncoder Unit Test ---\n";

  for (int i = 0; i < 20; i++) {
    encoder->clk = 0;
    encoder->eval();

    if (i > 1) {
      encoder->data_in = 55;
    } else {
      encoder->data_in = 0;
    }

    encoder->clk = 1;
    encoder->eval();

    std::cout << (int)encoder->spike_out << "\n";
  }

  std::cout << "--- Successful Simulation ---\n";

  delete encoder;
  return 0;
}
