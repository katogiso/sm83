module sm83_sequencer import sm83_pkg::*; (
  input logic clk_i, rst_i, t4_i,
  input data_t read_i,
  input m_sequence_t sequence_i,
  input logic [2:0] cycles_i,
  input logic can_retire_i,
  output m_op_t op_o,
  output data_t opcode_o,
  output logic cb_page_o, retire_o, lock_o
);
  data_t opcode;
  logic [2:0] index;
  logic prefix, last;
  // The fetch result is valid at T4. Later reads must not change the decode.
  assign opcode_o = (op_o == M_F || op_o == M_X) ? read_i : opcode;
  assign prefix = op_o == M_F && read_i == 8'hcb;
  assign last = index + 3'd1 == cycles_i;
  assign retire_o = !rst_i && t4_i && can_retire_i && last;
  assign lock_o = !rst_i && t4_i && !can_retire_i && !prefix;

  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      op_o <= M_F;
      index <= 0;
      opcode <= 0;
      cb_page_o <= 0;
    end else if (t4_i) begin
      if (op_o == M_F || op_o == M_X) opcode <= read_i;
      if (prefix) begin
        op_o <= M_X;
        index <= 1;
        cb_page_o <= 1;
      end else if (last) begin
        op_o <= M_F;
        index <= 0;
        cb_page_o <= 0;
      end else begin
        index <= index + 3'd1;
        op_o <= sequence_i[index + 3'd1];
      end
    end
  end
endmodule
