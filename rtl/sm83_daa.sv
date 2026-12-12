module sm83_daa import sm83_pkg::*; (
  input  data_t a_i,
  input  logic n_i, h_i, c_i,
  output data_t a_o,
  output flags_t flags_o
);
  logic hi, lo;
  data_t correction;

  always_comb begin
    hi = c_i || (!n_i && a_i > 8'h99);
    lo = h_i || (!n_i && a_i[3:0] > 4'd9);
    correction = (hi ? 8'h60 : 8'h00) | (lo ? 8'h06 : 8'h00);
    a_o = n_i ? a_i - correction : a_i + correction;
    flags_o = {a_o == 0, n_i, 1'b0, hi};
  end
endmodule
