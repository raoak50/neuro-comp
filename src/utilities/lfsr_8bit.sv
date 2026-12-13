module lfsr_8bit #(
    parameter logic [7:0] SEED = '1
) (
    input logic clk,
    input logic resetn,
    input logic en,
    output logic [7:0] rand_num
);

  logic [8:1] shift;

  logic feedback;
  assign feedback = shift[8] ^ shift[6] ^ shift[5] ^ shift[4];

  always_ff @(posedge clk) begin
    if (!resetn) begin
      shift <= SEED;
    end else if (en) begin
      shift <= {shift[7:1], feedback};
    end
  end

  assign rand_num = shift;
endmodule
