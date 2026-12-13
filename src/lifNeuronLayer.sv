module lifNeuronLayer #(
    parameter int NUM_NEURONS = 4,
    parameter int DATA_WIDTH = 6,
    parameter logic [DATA_WIDTH-1:0] THRESHOLD = 'd10,
    parameter logic [DATA_WIDTH-1:0] LEAK = 'd1,
    parameter logic [DATA_WIDTH-1:0] RESET_POTENTIAL = '0
) (
    input logic clk,
    input logic resetn,
    input logic [NUM_NEURONS-1:0][DATA_WIDTH-1:0] synapticWeights,
    output logic [NUM_NEURONS-1:0] outputSpikes
);

  logic [NUM_NEURONS-1:0] spikes;
  logic [ DATA_WIDTH-1:0] inhibition[NUM_NEURONS];

  lateralInhibition #(
      .DATA_WIDTH(DATA_WIDTH),
      .NUM_NEURONS(NUM_NEURONS),
      .STRENGTH(14'(THRESHOLD + 14'd200))
  ) inhibitor (
      .spikes(spikes),
      .inhibition(inhibition)
  );

  genvar i;

  generate
    for (i = 0; i < NUM_NEURONS; i++) begin : gen_neurons
      lifNeuron #(
          .DATA_WIDTH(DATA_WIDTH),
          .THRESHOLD(THRESHOLD),
          .LEAK(LEAK),
          .RESET_POTENTIAL(RESET_POTENTIAL)
      ) neuron (
          .clk(clk),
          .resetn(resetn),
          .inWeight(synapticWeights[i]),
          .inhibition(inhibition[i]),
          .outSpike(spikes[i])
      );
    end
  endgenerate

  assign outputSpikes = spikes;
endmodule
