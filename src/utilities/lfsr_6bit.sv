module lfsr_6bit #(
    parameter logic [5:0] SEED = 6'h2A
) (
    input logic clk,
    input logic resetn,
    input logic en,
    output logic [5:0] rand_num
);

  logic [6:1] shift;

  function automatic logic [6:1] step_lsfr(input logic [6:1] current_state);
    logic [6:1] temp;
    temp = current_state;
    for (int i = 0; i < 8; i++) begin
      temp = {temp[5:1], temp[6] ^ temp[5]};
    end
    return temp;
  endfunction


  always_ff @(posedge clk) begin
    if (!resetn) begin
      shift <= (SEED == 6'h00) ? step_lsfr(6'h3F) : step_lsfr(SEED);
    end else if (en) begin
      shift <= step_lsfr(shift);
    end
  end

  assign rand_num = shift;
endmodule
