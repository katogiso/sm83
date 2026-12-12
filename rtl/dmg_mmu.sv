module dmg_mmu (
  input logic clk_i, rst_i, ce_t_i, stopped_i,
  input logic [15:0] addr_i,
  input logic [7:0] wdata_i, cart_data_i, keys_i,
  input logic rd_i, wr_i,
  input logic [4:0] ack_i,
  output logic [7:0] rdata_o,
  output logic [4:0] pending_o,
  output logic wake_o,
  output logic [15:0] cart_addr_o,
  output logic [7:0] x_o, y_o,
  output logic [1:0] shade_o,
  output logic valid_o, lcd_o,
  output logic cart_wr_o
);
  logic [7:0] wram [0:8191];
  logic [7:0] hram [0:126];
  logic [7:0] video_data, read_data, ie, tima, tma, sb;
  logic [4:0] requests, events;
  logic [1:0] select_keys, sc;
  logic [3:0] lines, last_lines;
  logic [15:0] divider, div_next;
  logic [2:0] tac, tac_next, reload;
  logic [12:0] serial_count;
  logic vblank, stat_irq;
  logic run, timer_fall, is_work, is_high, cart;
  assign run = ce_t_i && !stopped_i;
  assign cart = addr_i < 16'h8000 || addr_i[15:13] == 3'b101;
  logic cpu_wr, dma_active, dma_start, dma_copy;
  logic [7:0] dma_page, dma_index, dma_data, dma_vram;
  logic [1:0] dma_phase;
  logic [15:0] dma_source;
  assign cpu_wr = wr_i && (!dma_active || is_high);
  assign dma_start = wr_i && addr_i == 16'hff46;
  assign dma_source = {dma_page,dma_index};
  assign dma_copy = dma_active && dma_phase == 3 && !dma_start;
  assign cart_addr_o = dma_active ? dma_source : addr_i;
  always_comb begin
    case (dma_source[15:13])
      3'b100: dma_data = dma_vram;
      3'b110, 3'b111: dma_data = wram[dma_source[12:0]];
      default: dma_data = cart_data_i;
    endcase
  end
  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      dma_active <= 0;
      dma_page <= 255;
      dma_index <= 0;
      dma_phase <= 0;
    end else if (run) begin
      if (dma_start) begin
        dma_page <= wdata_i;
        dma_active <= 1;
        dma_index <= 0;
        dma_phase <= 0;
      end else if (dma_active) begin
        dma_phase <= dma_phase + 1'b1;
        if (dma_copy) begin
          if (dma_index == 159) dma_active <= 0;
          else dma_index <= dma_index + 1'b1;
        end
      end
    end
  end
  assign cart_wr_o = run && !rst_i && cpu_wr && cart;
  assign is_work = addr_i >= 16'hc000 && addr_i < 16'hfe00;
  assign is_high = addr_i >= 16'hff80 && addr_i < 16'hffff;
  assign pending_o = ie[4:0] & requests;

  dmg_video video (
    .clk_i, .rst_i, .ce_t_i(run), .addr_i, .data_i(wdata_i), .wr_i(cpu_wr), .read_o(video_data),
    .x_o, .y_o, .shade_o, .valid_o, .lcd_o, .vblank_o(vblank), .stat_o(stat_irq),
    .dma_wr_i(dma_copy), .dma_index_i(dma_index), .dma_data_i(dma_data),
    .dma_addr_i(dma_source[12:0]), .dma_vram_o(dma_vram)
  );

  assign lines = ~((select_keys[0] ? 4'b0 : keys_i[3:0]) |
                   (select_keys[1] ? 4'b0 : keys_i[7:4]));
  assign wake_o = |(last_lines & ~lines);

  function automatic logic timer_bit(input logic [2:0] control, input logic [15:0] count);
    logic [3:0] bit_index;
    case (control[1:0])
      0: bit_index = 9;
      1: bit_index = 3;
      2: bit_index = 5;
      3: bit_index = 7;
    endcase
    return control[2] && count[bit_index];
  endfunction
  assign div_next = (stopped_i || (cpu_wr && addr_i == 16'hff04)) ? 0 : divider + 16'd1;
  assign tac_next = cpu_wr && addr_i == 16'hff07 ? wdata_i[2:0] : tac;
  assign timer_fall = timer_bit(tac, divider) && !timer_bit(tac_next, div_next);
  assign events = {wake_o, !stopped_i && serial_count == 1,
                   !stopped_i && reload == 1, !stopped_i && stat_irq, !stopped_i && vblank};

  always_comb begin
    if (cart) read_data = cart_data_i;
    else if (is_work) read_data = wram[addr_i[12:0]];
    else if (is_high) read_data = hram[addr_i[6:0]];
    else case (addr_i)
      16'hff00: read_data = {2'b11,select_keys,lines};
      16'hff01: read_data = sb;
      16'hff02: read_data = {sc[1],6'h3f,sc[0]};
      16'hff04: read_data = div_next[15:8];
      16'hff05: read_data = tima;
      16'hff06: read_data = tma;
      16'hff07: read_data = {5'h1f,tac};
      16'hff0f: read_data = {3'b111,requests};
      16'hff46: read_data = dma_page;
      16'hffff: read_data = ie;
      default: read_data = video_data;
    endcase
  end

  always_ff @(posedge clk_i) begin
    if (rst_i) begin
      rdata_o <= 0;
      select_keys <= 0;
      last_lines <= 4'hf;
      divider <= 16'habcc;
      tima <= 0;
      tma <= 0;
      tac <= 0;
      reload <= 0;
      ie <= 0;
      requests <= 1;
      serial_count <= 0;
      sc <= 0;
      sb <= 0;
    end else if (ce_t_i) begin
      last_lines <= lines;
      divider <= div_next;
      requests <= ((run && cpu_wr && addr_i == 16'hff0f ? wdata_i[4:0] : requests) & ~ack_i) | events;
      if (run) begin
        if (rd_i) rdata_o <= dma_active && !is_high ? 8'hff : read_data;
        tac <= tac_next;
        if (reload != 0) reload <= reload - 1'b1;
        if (reload == 1) tima <= cpu_wr && addr_i == 16'hff06 ? wdata_i : tma;
        else if (cpu_wr && addr_i == 16'hff05) begin
          tima <= wdata_i;
          reload <= 0;
        end else if (timer_fall && reload == 0) begin
          tima <= tima + 1'b1;
          if (tima == 255) reload <= 4;
        end
        if (serial_count != 0) serial_count <= serial_count - 1'b1;
        if (serial_count == 1) begin
          sb <= 8'hff;
          sc[1] <= 0;
        end
        if (cpu_wr) begin
          if (is_work) wram[addr_i[12:0]] <= wdata_i;
          if (is_high) hram[addr_i[6:0]] <= wdata_i;
          case (addr_i)
            16'hff00: select_keys <= wdata_i[5:4];
            16'hff01: sb <= wdata_i;
            16'hff02: begin
              sc <= {wdata_i[7],wdata_i[0]};
              serial_count <= wdata_i[7] && wdata_i[0] ? 13'd4096 : 0;
            end
            16'hff06: tma <= wdata_i;
            16'hffff: ie <= wdata_i;
            default: ;
          endcase
        end
      end
    end
  end
endmodule
