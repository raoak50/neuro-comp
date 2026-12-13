module lifNetwork #(
    parameter int DATA_WIDTH = 6,
    parameter int INPUT_NEURONS = 15
) (
    input logic clk,
    input logic resetn,
    input logic [INPUT_NEURONS-1:0][DATA_WIDTH-1:0] inputs,
    output logic [3:0] outputSpike
);

  localparam int SUMWIDTH1 = DATA_WIDTH + $clog2(INPUT_NEURONS);

  logic [INPUT_NEURONS-1:0] inputSpikes;
  logic [3:0][SUMWIDTH1-1:0] synapticWeightsOne;

  lifEncoderLayer #(
      .DATA_WIDTH (DATA_WIDTH),
      .NUM_NEURONS(INPUT_NEURONS)
  ) inputLayer8 (
      .clk(clk),
      .resetn(resetn),
      .enable('1),
      .inputData(inputs),
      .outputSpikes(inputSpikes)
  );

  lifSynapseLayer #(
      .DATA_WIDTH(DATA_WIDTH),
      .INPUT_NEURONS(INPUT_NEURONS),
      .OUTPUT_NEURONS(4)
  ) synapseLayerOne (
      .clk(clk),
      .resetn(resetn),
      .preSpikes(inputSpikes),
      .postSpikes(outputSpike),
      .synapticWeights(synapticWeightsOne)
  );

  lifNeuronLayer #(
      .DATA_WIDTH(SUMWIDTH1),
      .NUM_NEURONS(4),
      .THRESHOLD(250),
      .LEAK(1)
  ) hiddenLayerOne (
      .clk(clk),
      .resetn(resetn),
      .synapticWeights(synapticWeightsOne),
      .outputSpikes(outputSpike)
  );

endmodule
