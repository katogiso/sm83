module sm83_bus import sm83_pkg::*; (
  input logic clk_i, rst_i, ce_t_i,
  input m_op_t op_i,
  input addr_t address_i,
  input data_t data_i, rdata_i,
  output addr_t addr_o,
  output data_t wdata_o, read_o,
  output logic rd_o, wr_o, fetch_o, t4_o
);
  logic [1:0] phase;
  logic reading, writing, advance;

  // The sequencer holds the command and operands until the T4 edge.
  always_comb begin
    reading = 0;
    writing = 0;
    case (op_i)
      M_F, M_X, M_D, M_L, M_H, M_RBC, M_RDE, M_RHL, M_RA16, M_RA8,
      M_RC, M_PL, M_PH: reading = 1;
      M_WBC, M_WDE, M_WHL, M_WA16, M_WA8, M_WC, M_WLO, M_WHI,
      M_SH, M_SL: writing = 1;
      default: ;
    endcase
  end
  assign advance = !rst_i && ce_t_i && op_i != M_END;
  assign addr_o = (reading || writing) ? address_i : '0;
  assign wdata_o = writing ? data_i : '0;
  assign rd_o = advance && phase == 1 && reading;
  assign wr_o = advance && phase == 2 && writing;
  assign fetch_o = rd_o && (op_i == M_F || op_i == M_X);
  assign t4_o = advance && phase == 3;

  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      phase <= 0;
      read_o <= 0;
    end else if (advance) begin
      phase <= phase + 1'b1;
      if (reading && phase == 2) read_o <= rdata_i;
    end
  end
endmodule
