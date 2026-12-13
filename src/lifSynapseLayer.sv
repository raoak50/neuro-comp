module lifSynapseLayer #(
    parameter int DATA_WIDTH = 6,
    parameter int INPUT_NEURONS = 4,
    parameter int OUTPUT_NEURONS = 4,
    parameter int SEED = 1,
    parameter int SUM_WIDTH = DATA_WIDTH + $clog2(INPUT_NEURONS)
) (
    input logic clk,
    input logic resetn,
    input logic [INPUT_NEURONS-1:0] preSpikes,
    input logic [OUTPUT_NEURONS-1:0] postSpikes,
    output logic [OUTPUT_NEURONS-1:0][SUM_WIDTH-1:0] synapticWeights
);

  logic [DATA_WIDTH-1:0] contributions[INPUT_NEURONS][OUTPUT_NEURONS];

  genvar i;
  genvar j;

  generate
    for (i = 0; i < INPUT_NEURONS; i++) begin : gen_inputs
      for (j = 0; j < OUTPUT_NEURONS; j++) begin : gen_outputs
        lifSynapse #(
            .DATA_WIDTH(DATA_WIDTH),
            .SEED(DATA_WIDTH'(SEED + (i + 1) * OUTPUT_NEURONS * (j + 1)))
        ) synapse (
            .clk(clk),
            .resetn(resetn),
            .preSpike(preSpikes[i]),
            .postSpike(postSpikes[j]),
            .enable(1'b1),
            .weight(contributions[i][j])
        );
      end
    end
  endgenerate

  always_comb begin
    for (int k = 0; k < OUTPUT_NEURONS; k++) begin
      synapticWeights[k] = '0;
      for (int l = 0; l < INPUT_NEURONS; l++) begin
        synapticWeights[k] = synapticWeights[k] + SUM_WIDTH'(contributions[l][k]);
      end
    end
  end

endmodule
