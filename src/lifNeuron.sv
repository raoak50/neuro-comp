module lifNeuron #(
    parameter int DATA_WIDTH = 8,
    parameter logic [DATA_WIDTH-1:0] THRESHOLD = 'd10,
    parameter logic [DATA_WIDTH-1:0] LEAK = 'd1,
    parameter logic [DATA_WIDTH-1:0] RESET_POTENTIAL = '0

) (
    input logic clk,
    input logic resetn,

    input logic [DATA_WIDTH-1:0] inWeight,
    input logic [DATA_WIDTH-1:0] inhibition,

    output logic outSpike
);

  localparam logic [DATA_WIDTH-1:0] DECAYSHIFTTHETA = 2;
  localparam logic [DATA_WIDTH-1:0] STEPTHETA = 40;

  logic [DATA_WIDTH-1:0] membranePotential;
  logic nextSpike;
  logic [DATA_WIDTH-1:0] nextPotential;
  logic [DATA_WIDTH-1:0] theta;


  always_comb begin
    nextPotential = membranePotential;
    nextSpike = 1'b0;

    //integrate
    if (inWeight > 0) begin
      if (membranePotential > (((2 ** DATA_WIDTH) - 1) - inWeight)) begin
        nextPotential = (2 ** DATA_WIDTH) - 1;
      end else begin
        nextPotential = membranePotential + inWeight;
      end
    end  //leak

    if (nextPotential >= inhibition) begin
      nextPotential = nextPotential - inhibition;
    end else begin
      nextPotential = '0;
    end

    if (nextPotential >= LEAK) begin
      nextPotential = nextPotential - LEAK;
    end else nextPotential = '0;

    //fire
    if (nextPotential >= THRESHOLD + theta) begin
      nextSpike = 1'b1;
      nextPotential = RESET_POTENTIAL;
    end
  end

  always_ff @(posedge clk) begin
    if (!resetn) begin
      outSpike <= 1'b0;
      membranePotential <= '0;
      theta <= '0;
    end else begin
      outSpike <= nextSpike;
      membranePotential <= nextPotential;
      theta <= (nextSpike) ? theta - (theta >> DECAYSHIFTTHETA) + STEPTHETA
        : theta - (theta >> DECAYSHIFTTHETA);
    end
  end

endmodule
