module sm83_alu import sm83_pkg::*; (
  input  alu_op_t op_i,
  input  data_t lhs_i, rhs_i,  // lhs is the target, also for unary and CB operations
  input  flags_t flags_i,
  input  logic [7:3] cb_i,     // target selection [2:0] is external
  output data_t result_o,
  output data_t f_o,
  output logic write_data_o    // operand writeback, independent of F
);
  data_t adjusted, shifted;
  flags_t daa_flags, flags;
  shift_t shift_op;
  logic shift_c, k;
  logic [8:0] rhs_ext, sum;
  logic [4:0] rhs_low;

  sm83_daa daa (
    .a_i(lhs_i), .n_i(flags_i.n), .h_i(flags_i.h), .c_i(flags_i.c),
    .a_o(adjusted), .flags_o(daa_flags)
  );

  always_comb begin
    case (op_i)
      ALU_RLCA: shift_op = RLC;
      ALU_RRCA: shift_op = RRC;
      ALU_RLA:  shift_op = RL;
      ALU_RRA:  shift_op = RR;
      default:  shift_op = shift_t'(cb_i[5:3]);
    endcase
    case (shift_op)
      RLC:  {shift_c, shifted} = {lhs_i, lhs_i[7]};
      RRC:  {shifted, shift_c} = {lhs_i[0], lhs_i};
      RL:   {shift_c, shifted} = {lhs_i, flags_i.c};
      RR:   {shifted, shift_c} = {flags_i.c, lhs_i};
      SLA:  {shift_c, shifted} = {lhs_i, 1'b0};
      SRA:  {shifted, shift_c} = {lhs_i[7], lhs_i};
      SWAP: {shift_c, shifted} = {1'b0, lhs_i[3:0], lhs_i[7:4]};
      SRL:  {shifted, shift_c} = {1'b0, lhs_i};
    endcase
  end

  always_comb begin
    k = flags_i.c && (op_i == ALU_ADC || op_i == ALU_SBC);
    rhs_ext = {1'b0, rhs_i} + 9'(k);
    rhs_low = {1'b0, rhs_i[3:0]} + 5'(k);
    sum = {1'b0, lhs_i} + rhs_ext;

    result_o = lhs_i;
    flags = flags_i;
    write_data_o = 1'b1;
    case (op_i)
      ALU_ADD, ALU_ADC: begin
        result_o = sum[7:0];
        flags = {result_o == 0, 1'b0, ({1'b0, lhs_i[3:0]} + rhs_low >= 5'd16), sum[8]};
      end
      ALU_SUB, ALU_SBC, ALU_CP: begin
        write_data_o = op_i != ALU_CP;
        if (write_data_o) result_o = lhs_i - rhs_ext[7:0];
        flags = {lhs_i == rhs_ext[7:0], 1'b1,
                 {1'b0, lhs_i[3:0]} < rhs_low, {1'b0, lhs_i} < rhs_ext};
      end
      ALU_AND, ALU_XOR, ALU_OR: begin
        if (op_i == ALU_AND) result_o = lhs_i & rhs_i;
        else if (op_i == ALU_XOR) result_o = lhs_i ^ rhs_i;
        else result_o = lhs_i | rhs_i;
        flags = {result_o == 0, 1'b0, op_i == ALU_AND, 1'b0};
      end
      ALU_INC: begin
        result_o = lhs_i + 8'd1;
        flags = {result_o == 0, 1'b0, lhs_i[3:0] == 4'hf, flags_i.c};
      end
      ALU_DEC: begin
        result_o = lhs_i - 8'd1;
        flags = {result_o == 0, 1'b1, lhs_i[3:0] == 0, flags_i.c};
      end
      ALU_CPL: begin
        result_o = ~lhs_i;
        flags = {flags_i.z, 2'b11, flags_i.c};
      end
      ALU_SCF, ALU_CCF: begin
        write_data_o = 1'b0;
        flags = {flags_i.z, 2'b00, op_i == ALU_SCF || !flags_i.c};
      end
      ALU_DAA: begin
        result_o = adjusted;
        flags = daa_flags;
      end
      ALU_RLCA, ALU_RRCA, ALU_RLA, ALU_RRA: begin
        result_o = shifted;
        flags = {3'b000, shift_c};
      end
      ALU_CB: case (cb_i[7:6])
        2'd0: begin
          result_o = shifted;
          flags = {shifted == 0, 2'b00, shift_c};
        end
        2'd1: begin
          write_data_o = 1'b0;
          flags = {!lhs_i[cb_i[5:3]], 2'b01, flags_i.c};
        end
        2'd2: result_o[cb_i[5:3]] = 1'b0;
        2'd3: result_o[cb_i[5:3]] = 1'b1;
      endcase
      default: write_data_o = 1'b0;
    endcase
    f_o = {flags, 4'b0000};
  end
endmodule
