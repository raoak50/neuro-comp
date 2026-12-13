module lateralInhibition #(
    parameter int DATA_WIDTH = 6,
    parameter int NUM_NEURONS = 4,
    parameter logic [DATA_WIDTH+3:0] STRENGTH = 'd1
) (
    input  logic [NUM_NEURONS-1:0] spikes,
    output logic [ DATA_WIDTH-1:0] inhibition[NUM_NEURONS]
);

  always_comb begin
    for (int i = 0; i < NUM_NEURONS; i++) begin
      logic [DATA_WIDTH+3:0] total;
      total = '0;
      for (int j = 0; j < NUM_NEURONS; j++) begin
        if (j != i && spikes[j]) total = total + STRENGTH;
      end

      if (total > ((1 << DATA_WIDTH) - 1)) begin
        inhibition[i] = {DATA_WIDTH{1'b1}};
      end else begin
        inhibition[i] = total[DATA_WIDTH-1:0];
      end
    end
  end



endmodule
