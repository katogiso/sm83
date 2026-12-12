module dmg (
  input logic clk_i, rst_i, ce_t_i, checksum_zero_i,
  input logic [7:0] keys_i, cart_data_i,
  output logic [15:0] cart_addr_o,
  output logic [7:0] cart_data_o, x_o, y_o,
  output logic [1:0] shade_o,
  output logic valid_o, lcd_o, cart_wr_o, locked_o,
  output logic halted_o, stopped_o, fetch_o, retire_o
);
  logic [4:0] pending, ack;
  logic [15:0] addr;
  logic [7:0] rdata;
  logic rd, wr, wake;
  sm83 cpu (
    .clk_i, .rst_i, .ce_t_i, .checksum_zero_i, .wake_i(wake),
    .pending_i(pending), .irq_ack_o(ack), .addr_o(addr), .wdata_o(cart_data_o),
    .rdata_i(rdata), .rd_o(rd), .wr_o(wr), .fetch_o, .halted_o, .stopped_o,
    .locked_o, .retire_o
  );
  dmg_mmu memory (
    .clk_i, .rst_i, .ce_t_i, .stopped_i(stopped_o),
    .addr_i(addr), .wdata_i(cart_data_o), .cart_data_i, .keys_i,
    .rd_i(rd), .wr_i(wr), .ack_i(ack), .rdata_o(rdata),
    .pending_o(pending), .wake_o(wake), .cart_addr_o, .cart_wr_o,
    .x_o, .y_o, .shade_o, .valid_o, .lcd_o
  );
endmodule
