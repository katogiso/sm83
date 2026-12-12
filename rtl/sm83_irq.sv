module sm83_irq import sm83_pkg::*; (
  input logic clk_i, rst_i, ce_t_i, t4_i, retire_i, lock_i, wake_i,
  input insn_t insn_i,
  input logic [4:0] pending_i,
  input addr_t pc_i, completed_pc_i,
  output logic [4:0] ack_o,
  output logic halted_o, stopped_o, locked_o, ime_o, bug_o, active_o,
  output m_op_t op_o,
  output addr_t return_o, vector_o,
  output logic jump_o
);
  logic ei_wait, ime_next, bug, take;
  logic [2:0] step;
  logic [4:0] selected, priority_bit;

  assign ime_next = insn_i != INS_DI && (ime_o || ei_wait || insn_i == INS_RETI);
  assign bug = insn_i == INS_HALT && !ime_o && |pending_i;
  assign priority_bit = pending_i & (~pending_i + 5'd1);
  assign take = |pending_i && ((retire_i && insn_i != INS_STOP && ime_next) ||
                (ime_o && ((halted_o && t4_i) || (stopped_o && wake_i))));
  assign active_o = step != 0;
  assign ack_o = (!rst_i && ce_t_i && t4_i && step == 1) ? selected : 0;
  assign jump_o = !rst_i && ce_t_i && t4_i && step == 5;

  always_comb begin
    case (selected)
      5'h01: vector_o = 16'h40;
      5'h02: vector_o = 16'h48;
      5'h04: vector_o = 16'h50;
      5'h08: vector_o = 16'h58;
      default: vector_o = 16'h60;
    endcase
    case (step)
      3: op_o = M_SH;
      4: op_o = M_SL;
      default: op_o = M_I;
    endcase
  end

  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      halted_o <= 0;
      stopped_o <= 0;
      locked_o <= 0;
      ime_o <= 0;
      ei_wait <= 0;
      bug_o <= 0;
      step <= 0;
      selected <= 0;
      return_o <= 0;
    end else if (ce_t_i && !locked_o) begin
      if (lock_i) locked_o <= 1;
      else if (active_o) begin
        if (t4_i) step <= step == 5 ? 0 : step + 1'b1;
      end else if (take) begin
        step <= 1;
        selected <= priority_bit;
        return_o <= (retire_i && !bug) ? completed_pc_i : pc_i;
        halted_o <= 0;
        stopped_o <= 0;
        ime_o <= 0;
        ei_wait <= 0;
        bug_o <= 0;
      end else if (stopped_o) begin
        if (wake_i) stopped_o <= 0;
      end else if (halted_o) begin
        if (t4_i && |pending_i) halted_o <= 0;
      end else begin
        if (t4_i) bug_o <= 0;
        if (retire_i) begin
          ime_o <= ime_next;
          ei_wait <= insn_i == INS_EI && !ime_next;
          bug_o <= bug;
          halted_o <= insn_i == INS_HALT && pending_i == 0;
          stopped_o <= insn_i == INS_STOP;
        end
      end
    end
  end
endmodule
