module sm83 import sm83_pkg::*; #(
  parameter bit SKIP_BOOT = 1
) (
  input logic clk_i, rst_i, ce_t_i,
  input logic checksum_zero_i, wake_i,
  input logic [4:0] pending_i,
  output logic [4:0] irq_ack_o,
  output addr_t addr_o,
  output data_t wdata_o,
  input data_t rdata_i,
  output logic rd_o, wr_o, fetch_o,
  output logic halted_o, stopped_o, locked_o, retire_o
);
  addr_t af, bc, de, hl, sp, pc, next_pc, next_sp, reg_data;
  addr_t irq_pc, irq_vector, address, push_data, immediate;
  data_t opcode, read_data, write_data, lo, hi, rst_vector;
  insn_t insn;
  operand_t first, second;
  alu_op_t alu;
  logic [7:3] cb;
  logic cb_page, taken, update_f, can_retire, t4, normal_t4, lock_req;
  logic irq, irq_jump, bug, ime;
  m_sequence_t path;
  m_op_t normal_op, irq_op, op;
  logic [2:0] cycles;
  logic [1:0] length;
  condition_t condition_code;

  assign op = locked_o || stopped_o ? M_END :
              halted_o ? M_I : irq ? irq_op : normal_op;
  assign normal_t4 = t4 && !irq && !halted_o;

  sm83_bus bus (
    .clk_i, .rst_i, .ce_t_i, .op_i(op), .address_i(address), .data_i(write_data),
    .rdata_i, .addr_o, .wdata_o, .read_o(read_data), .rd_o, .wr_o, .fetch_o, .t4_o(t4)
  );
  sm83_sequencer sequencer (
    .clk_i, .rst_i, .t4_i(normal_t4), .read_i(read_data), .sequence_i(path),
    .cycles_i(cycles), .can_retire_i(can_retire), .op_o(normal_op),
    .opcode_o(opcode), .cb_page_o(cb_page), .retire_o, .lock_o(lock_req)
  );
  sm83_decoder decoder (
    .opcode_i(opcode), .cb_page_i(cb_page), .z_i(af[7]), .c_i(af[4]),
    .insn_o(insn), .first_o(first), .second_o(second), .alu_o(alu), .cb_o(cb),
    .vector_o(rst_vector), .condition_o(condition_code), .taken_o(taken),
    .flags_we_o(update_f), .can_retire_o(can_retire), .bytes_o(length),
    .cycles_o(cycles), .sequence_o(path)
  );
  sm83_irq interrupts (
    .clk_i, .rst_i, .ce_t_i, .t4_i(t4), .retire_i(retire_o), .lock_i(lock_req),
    .wake_i, .insn_i(insn), .pending_i, .pc_i(pc), .completed_pc_i(next_pc),
    .ack_o(irq_ack_o), .halted_o, .stopped_o, .locked_o, .ime_o(ime), .bug_o(bug),
    .active_o(irq), .op_o(irq_op), .return_o(irq_pc), .vector_o(irq_vector), .jump_o(irq_jump)
  );

  // The high byte can be consumed at the very edge that captures it.
  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      lo <= 0;
      hi <= 0;
    end else if (normal_t4) begin
      if (op == M_D || op == M_L || op == M_PL) lo <= read_data;
      if (op == M_H || op == M_PH) hi <= read_data;
    end
  end
  assign immediate = {(op == M_H || op == M_PH) ? read_data : hi, lo};

  reg8_t read_sel;
  pair_t pair_sel;
  reg_write_t reg_write;
  flags_t flags;
  data_t reg_byte, source, lhs, alu_result, alu_flags;
  logic alu_write;
  assign read_sel = reg8_t'(second <= OP_A ? second[2:0] : first[2:0]);
  assign source = second <= OP_A && second != OP_MHL ? reg_byte : read_data;
  assign lhs = first == OP_A ? af[15:8] : first == OP_MHL ? read_data : reg_byte;
  sm83_alu arithmetic (
    .op_i(alu), .lhs_i(lhs), .rhs_i(source), .flags_i(af[7:4]), .cb_i(cb),
    .result_o(alu_result), .f_o(alu_flags), .write_data_o(alu_write)
  );
  sm83_regfile #(.SKIP_BOOT(SKIP_BOOT)) registers (
    .clk_i, .rst_i, .ce_t_i, .checksum_zero_i, .read_sel_i(read_sel), .read_data_o(reg_byte),
    .write_i(reg_write), .byte_sel_i(reg8_t'(first[2:0])), .pair_sel_i(pair_sel),
    .hl_step_i(retire_o && (first == OP_MHLI || first == OP_MHLD ||
                            second == OP_MHLI || second == OP_MHLD)),
    .hl_dec_i(first == OP_MHLD || second == OP_MHLD),
    .data_i(reg_data), .flags_we_i(retire_o && update_f), .flags_i(flags),
    .sp_we_i(t4), .pc_we_i(t4), .sp_i(next_sp), .pc_i(next_pc),
    .af_o(af), .bc_o(bc), .de_o(de), .hl_o(hl), .sp_o(sp), .pc_o(pc)
  );

  function automatic addr_t word_value(input operand_t sel);
    case (sel)
      OP_BC: return bc;
      OP_DE: return de;
      OP_HL: return hl;
      OP_AF: return af;
      default: return sp;
    endcase
  endfunction

  always_comb begin
    case (op)
      M_F, M_X, M_D, M_L, M_H: address = pc;
      M_RBC, M_WBC: address = bc;
      M_RDE, M_WDE: address = de;
      M_RHL, M_WHL: address = hl;
      M_RA16, M_WA16, M_WLO: address = immediate;
      M_WHI: address = immediate + 16'd1;
      M_RA8, M_WA8: address = {8'hff, lo};
      M_RC, M_WC: address = {8'hff, bc[7:0]};
      M_SH, M_SL: address = sp - 16'd1;
      M_PL, M_PH: address = sp;
      default: address = 0;
    endcase
    push_data = irq ? irq_pc : insn == INS_PUSH ? word_value(first) : pc;
    case (op)
      M_WLO: write_data = sp[7:0];
      M_WHI: write_data = sp[15:8];
      M_SH: write_data = push_data[15:8];
      M_SL: write_data = push_data[7:0];
      M_WHL: write_data = insn == INS_ALU ? alu_result : source;
      default: write_data = af[15:8];
    endcase
  end

  addr_t offset, sum_sp, addend;
  logic [16:0] sum_hl;
  assign offset = {{8{read_data[7]}}, read_data};
  assign sum_sp = sp + offset;
  assign addend = word_value(second);
  assign sum_hl = {1'b0, hl} + {1'b0, addend};

  always_comb begin
    next_pc = pc;
    next_sp = sp;
    case (op)
      M_F: if (!bug) next_pc = pc + 16'd1;
      M_X, M_D, M_L, M_H: next_pc = pc + 16'd1;
      M_SH, M_SL: next_sp = sp - 16'd1;
      M_PL, M_PH: next_sp = sp + 16'd1;
      default: ;
    endcase
    if (irq_jump) next_pc = irq_vector;
    reg_write = WRITE_NONE;
    reg_data = 0;
    pair_sel = first == OP_AF ? PAIR_AF : pair_t'(first[1:0]);
    flags = alu_flags[7:4];
    if (retire_o) begin
      case (insn)
        INS_STOP: next_pc = next_pc + 16'd1;
        INS_JR: if (taken) next_pc = pc + offset;
        INS_JP: if (taken) next_pc = first == OP_HL ? hl : immediate;
        INS_RST: next_pc = {8'b0, rst_vector};
        INS_CALL, INS_RET, INS_RETI: if (taken) next_pc = immediate;
        INS_POP: begin
          reg_write = WRITE_PAIR;
          reg_data = immediate;
        end
        INS_ALU: begin
          if (alu_write && first != OP_MHL) reg_write = WRITE_BYTE;
          reg_data = {8'b0, alu_result};
        end
        INS_INC16, INS_DEC16: begin
          reg_data = word_value(first) + (insn == INS_INC16 ? 16'h1 : 16'hffff);
          if (first == OP_SP) next_sp = reg_data;
          else reg_write = WRITE_PAIR;
        end
        INS_ADD16: if (first == OP_HL) begin
          reg_write = WRITE_PAIR;
          reg_data = sum_hl[15:0];
          flags = {af[7], 1'b0, ({1'b0,hl[11:0]} + {1'b0,addend[11:0]} >= 13'h1000), sum_hl[16]};
        end else next_sp = sum_sp;
        INS_LD, INS_LDH: begin
          if (first == OP_SP) next_sp = second == OP_HL ? hl : immediate;
          else if (first >= OP_BC && first <= OP_HL) begin
            reg_write = WRITE_PAIR;
            reg_data = second == OP_SP_E8 ? sum_sp : immediate;
          end else if (first <= OP_A && first != OP_MHL) begin
            reg_write = WRITE_BYTE;
            reg_data = {8'b0, source};
          end
        end
        default: ;
      endcase
      if (second == OP_SP_E8 || (insn == INS_ADD16 && first == OP_SP))
        flags = {2'b00, ({1'b0,sp[3:0]} + {1'b0,read_data[3:0]} >= 5'h10),
                         ({1'b0,sp[7:0]} + {1'b0,read_data} >= 9'h100)};
    end
  end

  always_ff @(posedge clk_i) if (!rst_i) begin
    assert (!(rd_o && wr_o) && $onehot0(irq_ack_o));
    assert (af[3:0] == 0 && alu_flags[3:0] == 0);
    assert (!irq || !ime);
    assert (!retire_o || (length != 0 && (condition_code != COND_ALWAYS || taken)));
    assert (ce_t_i || !(rd_o || wr_o || fetch_o || retire_o || |irq_ack_o));
  end
endmodule
