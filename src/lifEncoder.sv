module lifEncoder #(
    parameter int DATA_WIDTH = 6,
    parameter logic [DATA_WIDTH-1:0] SEED = 6'h2A
) (
    input logic clk,
    input logic resetn,
    input logic enable,
    input logic [DATA_WIDTH-1:0] data_in,
    output logic spike_out
);

  logic [DATA_WIDTH-1:0] limit;

  lfsr_6bit #(
      .SEED(SEED)
  ) rand_num_inst (
      .clk(clk),
      .resetn(resetn),
      .en(enable),
      .rand_num(limit)
  );

  assign spike_out = (data_in > limit) ? '1 : '0;

endmodule
