// Copyright 2017-2026 The Verible Authors.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Test cases in this file should be *insensitive* to wrapping penalties.
// Penalty-sensitive tests belong in formatter-tuning_test.cc.

#include <sstream>
#include <string_view>

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "verible/common/formatting/basic-format-style.h"
#include "verible/common/util/logging.h"
#include "verible/verilog/formatting/format-style.h"
#include "verible/verilog/formatting/formatter-test-utils.h"
#include "verible/verilog/formatting/formatter.h"

namespace verilog {
namespace formatter {
namespace {

// Regression for https://github.com/chipsalliance/verible/issues/2547:
// A localparam initialized to a sum of long macros must converge: infix `+`
// stays with the following operand so re-format does not oscillate between
// `+\n`MACRO` and `+ `MACRO`.
TEST(FormatterEndToEndTest, LongMacroSumLocalparamConverges) {
  static constexpr FormatterTestCase kTestCases[] = {
      {"module m;\n"
       "  localparam N =\n"
       "      `MACRO_GEN3_SCRAMBLE_LFSR_REGOUT\n"
       "      + `MACRO_GEN3_SCRAMBLE_REGIN\n"
       "      + `MACRO_GEN3_SCRAMBLE_REGOUT\n"
       "      ;\n"
       "endmodule\n",
       "module m;\n"
       "  localparam N =\n"
       "  `MACRO_GEN3_SCRAMBLE_LFSR_REGOUT\n"
       "  + `MACRO_GEN3_SCRAMBLE_REGIN\n"
       "  + `MACRO_GEN3_SCRAMBLE_REGOUT;\n"
       "endmodule\n"},
      // Already in pass-1 form must stay stable.
      {"module m;\n"
       "  localparam N =\n"
       "  `MACRO_GEN3_SCRAMBLE_LFSR_REGOUT\n"
       "  + `MACRO_GEN3_SCRAMBLE_REGIN\n"
       "  + `MACRO_GEN3_SCRAMBLE_REGOUT;\n"
       "endmodule\n",
       "module m;\n"
       "  localparam N =\n"
       "  `MACRO_GEN3_SCRAMBLE_LFSR_REGOUT\n"
       "  + `MACRO_GEN3_SCRAMBLE_REGIN\n"
       "  + `MACRO_GEN3_SCRAMBLE_REGOUT;\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default column_limit (100)
  for (const auto &test_case : kTestCases) {
    VLOG(1) << "code-to-format:\n" << test_case.input << "<EOF>";
    std::ostringstream stream;
    const auto status =
        FormatVerilog(test_case.input, "<filename>", style, stream);
    EXPECT_OK(status) << status.message();
    EXPECT_EQ(stream.str(), test_case.expected) << "code:\n" << test_case.input;
  }
}

// Regression for https://github.com/chipsalliance/verible/issues/2607:
// A CRLF macro definition must keep a single line terminator so formatting
// converges.
TEST(FormatterEndToEndTest, DefineCrlfConverges) {
  static constexpr FormatterTestCase kTestCases[] = {
      {"`define A x.y\r\n"
       "module m;\r\n"
       "endmodule\r\n",
       "`define A x.y\r\n"
       "module m;\r\n"
       "endmodule\r\n"},
  };
  FormatStyle style;
  style.line_terminator = verible::LineTerminatorOptionStyle::kAuto;
  RunFormatterTestCases(style, kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2544:
// Wrapping a $bits(...)'(...) cast may leave `MACRO at EOL, reclassifying
// MacroIdentifier as MacroIdItem. FormatEquivalent must accept that, and
// formatting must still pass verification.
TEST(FormatterEndToEndTest, MacroBeforeCloseParenFormatEquivalent) {
  static constexpr std::string_view kInput =
      "module m;\n"
      "  assign result_value = $bits(result_value)'( "
      "compare_bytes(input_data[DATA_WIDTH_INT-1:0], "
      "input_datak[STROBE_WIDTH_INT-1:0], `TOKEN_BYTE) );\n"
      "endmodule\n";
  FormatStyle style;
  std::ostringstream stream;
  const auto status = FormatVerilog(kInput, "<filename>", style, stream);
  EXPECT_OK(status) << status.message();
  EXPECT_THAT(stream.str(), testing::HasSubstr("`TOKEN_BYTE"));
}

// Regression for https://github.com/chipsalliance/verible/issues/2605:
// TIMESCALE_DIRECTIVE's EndOfLineComment handler used yyless(yyleng-1),
// which left `\r` in the comment token for CRLF files. Emitting that token
// plus a CRLF terminator produced `\r\r\n` and failed FormatEquivalent.
TEST(FormatterEndToEndTest, TimescaleCrlfEolComment) {
  static constexpr FormatterTestCase kTestCases[] = {
      // Next-line `//` comment after `timescale (the reduced issue case).
      {"`timescale 1 ps / 1 ps\r\n"
       "// hello\r\n"
       "module m;\r\n"
       "endmodule\r\n",
       "`timescale 1 ps / 1 ps\r\n"
       "// hello\r\n"
       "module m;\r\n"
       "endmodule\r\n"},
      // Same-line `//` comment on the `timescale directive.
      {"`timescale 1 ps / 1 ps // hello\r\n"
       "module m;\r\n"
       "endmodule\r\n",
       "`timescale 1 ps / 1 ps  // hello\r\n"
       "module m;\r\n"
       "endmodule\r\n"},
      // LF control: this path already passed lexical verification.
      {"`timescale 1 ps / 1 ps\n"
       "// hello\n"
       "module m;\n"
       "endmodule\n",
       "`timescale 1 ps / 1 ps\n"
       "// hello\n"
       "module m;\n"
       "endmodule\n"},
  };
  FormatStyle style;
  style.line_terminator = verible::LineTerminatorOptionStyle::kAuto;
  RunFormatterTestCases(style, kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2617:
// lexer states that returned the line terminator with yyless(yyleng-1) left
// `\r` in the preceding token on CRLF files, so the formatter output was not
// lexically equivalent to the input.
TEST(FormatterEndToEndTest, CrlfEolCommentAfterDotAndLibrary) {
  static constexpr FormatterTestCase kTestCases[] = {
      // AFTER_DOT.
      {"module m;\r\n"
       "  initial a. // c\r\n"
       " b = 1;\r\n"
       "endmodule\r\n",
       "module m;\r\n"
       "  initial\r\n"
       "    a.  // c\r\n"
       "    b = 1;\r\n"
       "endmodule\r\n"},
      // LIBRARY_EXPECT_ID.
      {"library // c\r\n"
       " foolib *.v;\r\n",
       "library  // c\r\n"
       "foolib *.v;\r\n"},
      // LF control: these paths already passed lexical verification.
      {"module m;\n"
       "  initial a. // c\n"
       " b = 1;\n"
       "endmodule\n",
       "module m;\n"
       "  initial\n"
       "    a.  // c\n"
       "    b = 1;\n"
       "endmodule\n"},
  };
  FormatStyle style;
  style.line_terminator = verible::LineTerminatorOptionStyle::kAuto;
  RunFormatterTestCases(style, kTestCases);
}

// A `define whose body ends in a line continuation right before EOF used to
// leave the `\r` of a CRLF terminator in the PP_define_body token, and the
// formatter wrote "\r\r\n".
TEST(FormatterEndToEndTest, CrlfDefineLineContinuationAtEof) {
  static constexpr FormatterTestCase kTestCases[] = {
      {"`define X a \\\r\n", "`define X a \\\r\n"},
      // LF control.
      {"`define X a \\\n", "`define X a \\\n"},
  };
  FormatStyle style;
  style.line_terminator = verible::LineTerminatorOptionStyle::kAuto;
  RunFormatterTestCases(style, kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2542:
// Continuation EOL comments after a wrapped assign must keep a stable column
// across re-format (convergence).
TEST(FormatterEndToEndTest, ContinuationCommentAfterWrappedAssignConverges) {
  static constexpr FormatterTestCase kTestCases[] = {
      {// Comments originally column-aligned after a wrapped assign
       "module m;\n"
       "  assign status_ur = !(status_sc || status_ca ||\n"
       "    status_crs);      // Completions with a Reserved Completion\n"
       "                      // Status value are treated as UR\n"
       "endmodule\n",
       "module m;\n"
       "  assign status_ur =\n"
       "      !(status_sc || status_ca || status_crs);  // Completions with a "
       "Reserved Completion\n"
       "                                                // Status value are "
       "treated as UR\n"
       "endmodule\n"},
      {// Previously mis-aligned continuation is not treated as a continuation
       // (column delta > 1) and must still converge
       "module m;\n"
       "  assign status_ur = !(status_sc || status_ca ||\n"
       "    status_crs);      // Completions with a Reserved Completion\n"
       "                                                                       "
       "// Status value are treated as UR\n"
       "endmodule\n",
       "module m;\n"
       "  assign status_ur =\n"
       "      !(status_sc || status_ca || status_crs);  // Completions with a "
       "Reserved Completion\n"
       "  // Status value are treated as UR\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default column_limit (100)
  for (const auto &test_case : kTestCases) {
    VLOG(1) << "code-to-format:\n" << test_case.input << "<EOF>";
    std::ostringstream stream;
    const auto status =
        FormatVerilog(test_case.input, "<filename>", style, stream);
    EXPECT_OK(status) << status.message();
    EXPECT_EQ(stream.str(), test_case.expected) << "code:\n" << test_case.input;
  }
}

// Regression for https://github.com/chipsalliance/verible/issues/886:
// Packed dimensions with $clog2()/$bits() used to split the function header
// so ReshapeFittingSubpartitions dropped the port list.
TEST(FormatterEndToEndTest, FunctionHeaderPackedDimSystemCallKeepsPorts) {
  static constexpr FormatterTestCase kTestCases[] = {
      {// Original issue sample (default column_limit 100)
       "package foo;\n"
       "  function some_large_return_type "
       "[$clog2(some_large_contant_name)-1:0] "
       "f_some_long_function( input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n",
       "package foo;\n"
       "  function some_large_return_type "
       "[$clog2(some_large_contant_name)-1:0] "
       "f_some_long_function(\n"
       "      input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n"},
      {// Short names still keep ports and stay on one line
       "package foo;\n"
       "  function logic [$clog2(N)-1:0] f(input int a, input int b);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n",
       "package foo;\n"
       "  function logic [$clog2(N)-1:0] f(input int a, input int b);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n"},
      {// $bits() in packed dimensions
       "package foo;\n"
       "  function some_large_return_type [$bits(some_large_contant_name)-1:0] "
       "f_some_long_function(input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n",
       "package foo;\n"
       "  function some_large_return_type [$bits(some_large_contant_name)-1:0] "
       "f_some_long_function(\n"
       "      input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n"},
      {// Multi-argument system function in packed dimensions
       "package foo;\n"
       "  function some_large_return_type "
       "[$clog2(some_large_contant_name, WIDTH)-1:0] "
       "f_some_long_function(input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n",
       "package foo;\n"
       "  function some_large_return_type "
       "[$clog2(some_large_contant_name, WIDTH)-1:0] "
       "f_some_long_function(\n"
       "      input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n"},
      {// extern prototype
       "class c;\n"
       "  extern function some_large_return_type "
       "[$clog2(some_large_contant_name)-1:0] "
       "f_some_long_function(input int parameter_1, input int parameter_2);\n"
       "endclass\n",
       "class c;\n"
       "  extern function some_large_return_type "
       "[$clog2(some_large_contant_name)-1:0] "
       "f_some_long_function(\n"
       "      input int parameter_1, input int parameter_2);\n"
       "endclass\n"},
  };
  FormatStyle style;  // default column_limit (100)
  RunFormatterTestCases(style, kTestCases);
}

TEST(FormatterEndToEndTest, FunctionHeaderPackedDimSystemCallWrapsArgs) {
  // Tight column limit still keeps the ports (the original bug dropped them).
  // The header itself is longer than 40 columns, so it wraps.
  static constexpr FormatterTestCase kTestCases[] = {
      {"package foo;\n"
       "  function some_large_return_type "
       "[$clog2(some_large_contant_name)-1:0] "
       "f_some_long_function( input int parameter_1, input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n",
       "package foo;\n"
       "  function\n"
       "      some_large_return_type [$clog2(some_large_contant_name)-1\n"
       "      :0] f_some_long_function(\n"
       "      input int parameter_1,\n"
       "      input int parameter_2);\n"
       "    return 1;\n"
       "  endfunction\n"
       "endpackage\n"},
  };
  RunFormatterTestCases40(kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2540:
// Trailing EOL comment after `end` before `else if` must not change whether
// the else-if assignment stays on one line across re-format (convergence).
TEST(FormatterEndToEndTest, EndElseIfWithEOLCommentConverges) {
  static constexpr FormatterTestCase kTestCases[] = {
      {// Comment on its own line between end and else if
       "module m;\n"
       "  always_comb begin\n"
       "    case (state)\n"
       "      STATE_A: begin\n"
       "        if (cond_aaaa) next_state_value = STATE_B;\n"
       "        else if (cond_bbbb) begin\n"
       "          next_state_value = STATE_B;\n"
       "        end\n"
       "        // xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n"
       "        else if (cond_cccc) next_state_value = STATE_C;\n"
       "      end\n"
       "    endcase\n"
       "  end\n"
       "endmodule\n",
       "module m;\n"
       "  always_comb begin\n"
       "    case (state)\n"
       "      STATE_A: begin\n"
       "        if (cond_aaaa) next_state_value = STATE_B;\n"
       "        else if (cond_bbbb) begin\n"
       "          next_state_value = STATE_B;\n"
       "        end  // xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n"
       "        else if (cond_cccc) next_state_value = STATE_C;\n"
       "      end\n"
       "    endcase\n"
       "  end\n"
       "endmodule\n"},
      {// Same construct with comment already on the end line
       "module m;\n"
       "  always_comb begin\n"
       "    case (state)\n"
       "      STATE_A: begin\n"
       "        if (cond_aaaa) next_state_value = STATE_B;\n"
       "        else if (cond_bbbb) begin\n"
       "          next_state_value = STATE_B;\n"
       "        end  // xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n"
       "        else if (cond_cccc) next_state_value = STATE_C;\n"
       "      end\n"
       "    endcase\n"
       "  end\n"
       "endmodule\n",
       "module m;\n"
       "  always_comb begin\n"
       "    case (state)\n"
       "      STATE_A: begin\n"
       "        if (cond_aaaa) next_state_value = STATE_B;\n"
       "        else if (cond_bbbb) begin\n"
       "          next_state_value = STATE_B;\n"
       "        end  // xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n"
       "        else if (cond_cccc) next_state_value = STATE_C;\n"
       "      end\n"
       "    endcase\n"
       "  end\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default column_limit (100)
  for (const auto &test_case : kTestCases) {
    VLOG(1) << "code-to-format:\n" << test_case.input << "<EOF>";
    std::ostringstream stream;
    const auto status =
        FormatVerilog(test_case.input, "<filename>", style, stream);
    EXPECT_OK(status) << status.message();
    EXPECT_EQ(stream.str(), test_case.expected) << "code:\n" << test_case.input;
  }
}

// Regression for https://github.com/chipsalliance/verible/issues/2352:
// '/' between identifiers in a macro argument is a path separator and must
// not be spaced as a division operator (that breaks compiles).
TEST(FormatterEndToEndTest, MacroArgPathSeparatorsKeepNoSpace) {
  static constexpr FormatterTestCase kTestCases[] = {
      {// Original issue sample
       "`PROJECT_INCLUDE(`PATH_MY_MODULE/src/config_class.sv)\n",
       "`PROJECT_INCLUDE(`PATH_MY_MODULE/src/config_class.sv)\n"},
      {// Extra spaces around '/' are removed in macro args
       "`PROJECT_INCLUDE(`PATH_MY_MODULE / src / config_class.sv)\n",
       "`PROJECT_INCLUDE(`PATH_MY_MODULE/src/config_class.sv)\n"},
      {// Nested directories
       "`INCLUDE(foo/bar/baz.svh)\n", "`INCLUDE(foo/bar/baz.svh)\n"},
      {// Path as a later argument
       "`LOAD(cfg, `ROOT/hw/ip/file.sv)\n",
       "`LOAD(cfg, `ROOT/hw/ip/file.sv)\n"},
      {// Division between identifiers outside macros still gets spaces
       "module m;\n"
       "  assign x = a/b;\n"
       "endmodule\n",
       "module m;\n"
       "  assign x = a / b;\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default column_limit (100)
  RunFormatterTestCases(style, kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2008
// (also https://github.com/chipsalliance/verible/issues/2474 and
// https://github.com/chipsalliance/verible/issues/2063):
// Non-ANSI "input wire signed" used to abort in the tree-unwrapper because
// the CST visited "signed" before "wire", which is the reverse of source
// order.
TEST(FormatterEndToEndTest, NonAnsiWireSignedModulePortDoesNotAbort) {
  static constexpr FormatterTestCase kTestCases[] = {
      {// Original issue #2008 sample
       "module uut( sig1 );\n"
       "\n"
       "input wire signed [15:0] sig1;\n"
       "\n"
       "endmodule\n",
       "module uut (\n"
       "    sig1\n"
       ");\n"
       "\n"
       "  input wire signed [15:0] sig1;\n"
       "\n"
       "endmodule\n"},
      {// Issue #2474 sample
       "module myModule (\n"
       "    myinput\n"
       ");\n"
       "input wire signed [7:0] myInput;\n"
       "endmodule\n",
       "module myModule (\n"
       "    myinput\n"
       ");\n"
       "  input wire signed [7:0] myInput;\n"
       "endmodule\n"},
      {// Issue #2063 sample: signed wire with no packed dimensions
       "module top(a);\n"
       "    input wire signed a;\n"
       "endmodule\n",
       "module top (\n"
       "    a\n"
       ");\n"
       "  input wire signed a;\n"
       "endmodule\n"},
      {// Same production with logic instead of wire
       "module uut(sig1);\n"
       "input logic signed [15:0] sig1;\n"
       "endmodule\n",
       "module uut (\n"
       "    sig1\n"
       ");\n"
       "  input logic signed [15:0] sig1;\n"
       "endmodule\n"},
      {// output / inout net types
       "module uut(sig1, sig2);\n"
       "output wire signed [15:0] sig1;\n"
       "inout wire signed [7:0] sig2;\n"
       "endmodule\n",
       "module uut (\n"
       "    sig1,\n"
       "    sig2\n"
       ");\n"
       "  output wire signed [15:0] sig1;\n"
       "  inout wire signed [7:0] sig2;\n"
       "endmodule\n"},
      {// unsigned is the same production
       "module uut(sig1);\n"
       "input wire unsigned [15:0] sig1;\n"
       "endmodule\n",
       "module uut (\n"
       "    sig1\n"
       ");\n"
       "  input wire unsigned [15:0] sig1;\n"
       "endmodule\n"},
      {// ANSI form already worked; keep as a regression
       "module uut(input wire signed [15:0] sig1);\n"
       "endmodule\n",
       "module uut (\n"
       "    input wire signed [15:0] sig1\n"
       ");\n"
       "endmodule\n"},
      {// Non-ANSI without signed still works
       "module uut(sig1);\n"
       "input wire [15:0] sig1;\n"
       "endmodule\n",
       "module uut (\n"
       "    sig1\n"
       ");\n"
       "  input wire [15:0] sig1;\n"
       "endmodule\n"},
      {// Non-ANSI signed without net type still works
       "module uut(sig1);\n"
       "input signed [15:0] sig1;\n"
       "endmodule\n",
       "module uut (\n"
       "    sig1\n"
       ");\n"
       "  input signed [15:0] sig1;\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default column_limit (100)
  for (const auto &test_case : kTestCases) {
    VLOG(1) << "code-to-format:\n" << test_case.input << "<EOF>";
    std::ostringstream stream;
    const auto status =
        FormatVerilog(test_case.input, "<filename>", style, stream);
    EXPECT_OK(status) << status.message();
    EXPECT_EQ(stream.str(), test_case.expected) << "code:\n" << test_case.input;
  }
}

// Regression for https://github.com/chipsalliance/verible/issues/2243:
// A `\` at the end of a // comment is lexer TK_LINE_CONT, not a macro
// continuation.  Do not hang-indent the following comment or declaration.
TEST(FormatterEndToEndTest, CommentTrailingBackslashDoesNotOverIndent) {
  static constexpr FormatterTestCase kTestCases[] = {
      {"module test;\n"
       "    //  __     __         _       _     _\n"
       "    //  \\ \\   / /_ _ _ __(_) __ _| |__ | | ___  ___\n"
       "    //   \\ \\ / / _` | '__| |/ _` | '_ \\| |/ _ \\/ __|\n"
       "    //    \\ V / (_| | |  | | (_| | |_) | |  __/\\__ \\\n"
       "    //     \\_/ \\__,_|_|  |_|\\__,_|_.__/|_|\\___||___/\n"
       "    logic [7:0] data;\n"
       "    logic [7:0] data2;\n"
       "    //   / ___ \\\\__ \\__ \\ | (_| | | | | (_| | \\__ \\\n"
       "    //  /_/   \\_\\___/___/_|\\__, |_| |_|\\__,_|\\__|\n"
       "    assign data_o = data;\n"
       "endmodule\n",
       "module test;\n"
       "  //  __     __         _       _     _\n"
       "  //  \\ \\   / /_ _ _ __(_) __ _| |__ | | ___  ___\n"
       "  //   \\ \\ / / _` | '__| |/ _` | '_ \\| |/ _ \\/ __|\n"
       "  //    \\ V / (_| | |  | | (_| | |_) | |  __/\\__ \\\n"
       "  //     \\_/ \\__,_|_|  |_|\\__,_|_.__/|_|\\___||___/\n"
       "  logic [7:0] data;\n"
       "  logic [7:0] data2;\n"
       "  //   / ___ \\\\__ \\__ \\ | (_| | | | | (_| | \\__ \\\n"
       "  //  /_/   \\_\\___/___/_|\\__, |_| |_|\\__,_|\\__|\n"
       "  assign data_o = data;\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default indent 2 / wrap 4
  RunFormatterTestCases(style, kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2539:
// A // comment followed by a line-continuation `\` before aligned ports must
// not abort in align.h, and must keep the comment on its own line.
TEST(FormatterEndToEndTest, PortListCommentWithLineContinuationDoesNotAbort) {
  static constexpr FormatterTestCase kTestCases[] = {
      {"module m (\n"
       "//\\\n"
       "input a\n"
       ",input b\n"
       ");\n"
       "endmodule\n",
       "module m (\n"
       "    //\\\n"
       "      input a\n"
       "    , input b\n"
       ");\n"
       "endmodule\n"},
  };
  FormatStyle style;  // default column_limit (100)
  RunFormatterTestCases(style, kTestCases);
}

// Regression for https://github.com/chipsalliance/verible/issues/2359:
// Unary minus after a binary minus must not fuse into `--`.
TEST(FormatterEndToEndTest, UnaryMinusInsideIndexDoesNotFuse) {
  static constexpr FormatterTestCase kTestCases[] = {
      {"module module_0 ();\n"
       "  assign id_9[-1 - -1] = 0;\n"
       "endmodule\n",
       "module module_0 ();\n"
       "  assign id_9[-1- -1] = 0;\n"
       "endmodule\n"},
      // Outside [] binary operators already get spaces; keep `-1 - -1` from
      // collapsing to the `--` token.
      {"module m;\n"
       "  assign foo = -1 - -1;\n"
       "endmodule\n",
       "module m;\n"
       "  assign foo = -1 - -1;\n"
       "endmodule\n"},
  };
  FormatStyle style;
  RunFormatterTestCases(style, kTestCases);
}
}  // namespace
}  // namespace formatter
}  // namespace verilog
