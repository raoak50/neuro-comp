module lifEncoderLayer #(
    parameter int DATA_WIDTH  = 6,
    parameter int NUM_NEURONS = 2
) (
    input logic clk,
    input logic resetn,
    input logic enable,
    input logic [NUM_NEURONS-1:0][DATA_WIDTH-1:0] inputData,
    output logic [NUM_NEURONS-1:0] outputSpikes
);

  genvar i;

  generate
    for (i = 0; i < NUM_NEURONS; i++) begin : gen_encoders
      lifEncoder #(
          .DATA_WIDTH(DATA_WIDTH),
          .SEED(DATA_WIDTH'((i + 1'b1) * NUM_NEURONS))
      ) encoder (
          .clk(clk),
          .resetn(resetn),
          .enable(enable),
          .data_in(inputData[i]),
          .spike_out(outputSpikes[i])
      );
    end
  endgenerate

endmodule
