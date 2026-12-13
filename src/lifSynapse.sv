module lifSynapse #(
    parameter int DATA_WIDTH = 6,
    parameter logic [DATA_WIDTH-1:0] SEED = 6'h2B,
    parameter int TRACE_WIDTH = DATA_WIDTH + 4,  // headroom for decay precision
    parameter int PRE_DECAY_SHIFT = 2,  // tune: bigger = slower decay = longer STDP window
    parameter int POST_DECAY_SHIFT = 3,  //tune: bigger = slower decay = longer STDP window
    parameter logic [TRACE_WIDTH-1:0] STEP = 10'd40,  // trace jump on a spike (A amplitude)
    parameter logic [TRACE_WIDTH-1:0] MAX_TRACE = {TRACE_WIDTH{1'b1}},
    parameter int LTP_SHIFT = 5,  // tap shift for potentiation delta
    parameter int LTD_SHIFT = 5  // tap shift for depression delta
) (
    input logic clk,
    input logic resetn,
    input logic preSpike,
    input logic postSpike,
    input logic enable,
    output logic [DATA_WIDTH-1:0] weight
);
  logic [DATA_WIDTH-1:0] reset_weight;
  lfsr_6bit #(
      .SEED(SEED)
  ) rand_gen (
      .clk(clk),
      .resetn(resetn),
      .en(enable),
      .rand_num(reset_weight)
  );

  logic [DATA_WIDTH-1:0] storedWeight;
  logic [DATA_WIDTH-1:0] nextStoredWeight;
  logic weightInitialized;
  logic [TRACE_WIDTH-1:0] preTrace, postTrace;

  logic [TRACE_WIDTH-1:0] preTraceNext, postTraceNext;

  logic [DATA_WIDTH-1:0] ltpDelta, ltdDelta;
  logic ltpFire, ltdFire;
  assign ltpFire  = postSpike && preTrace > 0;
  assign ltdFire  = preSpike && postTrace > 0;
  assign ltpDelta = (ltpFire) ? DATA_WIDTH'(preTrace >> LTP_SHIFT) : '0;
  assign ltdDelta = (ltdFire) ? DATA_WIDTH'(postTrace >> LTD_SHIFT) : '0;

  logic signed [DATA_WIDTH+2:0] netResult;

  assign netResult = $signed(
      {3'b0, storedWeight}
  ) + $signed(
      {3'b0, ltpDelta}
  ) - $signed(
      {3'b0, ltdDelta}
  );


  always_comb begin
    nextStoredWeight = storedWeight;
    preTraceNext = preTrace - (preTrace >> PRE_DECAY_SHIFT);
    postTraceNext = postTrace - (postTrace >> POST_DECAY_SHIFT);
    if (preSpike) begin
      preTraceNext = (preTraceNext > MAX_TRACE - STEP) ? MAX_TRACE : preTraceNext + STEP;
    end
    if (postSpike) begin
      postTraceNext = (postTraceNext > MAX_TRACE - STEP) ? MAX_TRACE : postTraceNext + STEP;
    end

    if (netResult < 0) begin
      nextStoredWeight = '0;
    end else if (netResult > {3'b0, {DATA_WIDTH{1'b1}}}) begin
      nextStoredWeight = {DATA_WIDTH{1'b1}};
    end else begin
      nextStoredWeight = netResult[DATA_WIDTH-1:0];
    end

  end

  always_ff @(posedge clk) begin
    if (!resetn) begin
      storedWeight      <= '0;
      weightInitialized <= 1'b0;
      preTrace          <= '0;
      postTrace         <= '0;
    end else if (enable) begin
      if (!weightInitialized) begin
        storedWeight      <= reset_weight;
        weightInitialized <= 1'b1;
      end else begin
        preTrace <= preTraceNext;
        postTrace <= postTraceNext;
        storedWeight <= nextStoredWeight;
      end
    end
  end

  assign weight = preSpike ? storedWeight : '0;
endmodule
