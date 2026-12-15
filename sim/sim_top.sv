// Simulation only. The FPGA top and all synthesizable sources remain in rtl/.
module sim_top (
  input logic clk_i, rst_i, ce_t_i, checksum_zero_i,
  input logic [7:0] keys_i, cart_data_i,
  output logic [15:0] cart_addr_o,
  output logic [7:0] cart_data_o, x_o, y_o,
  output logic [1:0] shade_o,
  output logic valid_o, lcd_o, cart_wr_o, locked_o,
  output logic halted_o, stopped_o, fetch_o, retire_o,
  output logic [15:0] af, bc, de, hl, sp, pc,
  output logic ime
);
  dmg machine (.*);
  assign af = machine.cpu.af;
  assign bc = machine.cpu.bc;
  assign de = machine.cpu.de;
  assign hl = machine.cpu.hl;
  assign sp = machine.cpu.sp;
  assign pc = machine.cpu.pc;
  assign ime = machine.cpu.ime;
endmodule
