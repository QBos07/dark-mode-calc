#include "helper.h"
#include "ubc.h"
#include <algorithm>
#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <sdk/calc/calc.h>
#include <sdk/os/debug.h>
#include <sdk/os/file.h>
#include <sdk/os/input.h>
#include <sdk/os/lcd.h>
#include <sys/_types.h>
// static int file;
/*
extern std::uint8_t _executable_start[8];
static auto _executable_start_ptr = &_executable_start[0];
*/
static const auto launcher_ptr = reinterpret_cast<std::uint8_t *>(0x8cfe0000);

/*enum Mode { GEO, REG, WRITE };

unsigned int xstart;
unsigned int xend;
unsigned int ystart;
unsigned int yend;
Mode mode = GEO;
unsigned int to_be_written_counter;*/

__attribute__((noinline)) static void bankblockswitch() {
  std::uint32_t sr;
  __asm__("stc sr, %0" : "=r"(sr));
  sr ^= 1u << 29 | 1u << 28;
  __asm__ volatile("ldc %0, sr" : : "r"(sr));
}

static void disable() {
  Debug_SetCursorPosition(0, 0);
  Debug_PrintString("Disabled!", true);
  LCD_Refresh();
  Debug_WaitKey();
}

/*static void capture_reg_switch(unsigned int arg0) {
  Debug_Printf(0, 0, true, 0, "%02x", arg0);
  //if (arg0 != LCD_Command::COMMAND_PREPARE_FOR_DRAW_DATA) {
    mode = Mode::GEO;
    *UBC_CAR1 = reinterpret_cast<void *>(LCD_SetDrawingBounds);
    return;
  //}

  to_be_written_counter = (yend - ystart + 1) * (xend - xstart + 1);

  AS_STRUCT_SET(UBC_CBR1, {.etbe = true,
                           .id = ubc_cbr1_t::UBC_CBR1_ID_OPERAND_ACCESS_CYCLE,
                           .rw = ubc_cbr1_t::UBC_CBR1_RW_BUS_WRITE_CYCLE,
                           .ce = false});

  auto to_be_written =
      static_cast<uint16_t>(std::min(to_be_written_counter, (1u << 12) - 1));
  to_be_written_counter -= to_be_written;
  AS_STRUCT_SET(UBC_CETR1, {.cet = to_be_written});
  *UBC_CAR1 = lcd_data_port;
}

static void capture_geo(unsigned int arg0, unsigned int arg1, unsigned int arg2,
                        unsigned int arg3) {
  xstart = arg0;
  xend = arg1;
  ystart = arg2;
  yend = arg3;

  mode = Mode::REG;
  *UBC_CAR1 = reinterpret_cast<void *>(LCD_SendCommandU);
}

static void handle_write() {
  if (to_be_written_counter != 0) {
    auto to_be_written =
        static_cast<uint16_t>(std::min(to_be_written_counter, (2u << 12) - 1));
    to_be_written_counter -= to_be_written;
    AS_STRUCT_SET(UBC_CETR1, {.cet = to_be_written});
    return;
  }

  LCD_SendCommand(LCD_Command::COMMAND_PREPARE_FOR_DRAW_DATA);
  for(auto y = ystart; y <= yend; y++)
    for(auto x = xstart; x <= xend; x++)
      *lcd_data_port = ~(vram[y * width + x]);

  mode = Mode::GEO;
  AS_STRUCT_SET(
      UBC_CBR1,
      {.id = ubc_cbr1_t::UBC_CBR1_ID_INSTRUCTION_FETCH_CYCLE, .ce = false});
  *UBC_CAR1 = reinterpret_cast<void *>(LCD_SetDrawingBounds);
}*/

static void do_inverse(unsigned int arg0, unsigned int arg1, unsigned int h, unsigned int w) {
  auto data_port = reinterpret_cast<uint16_t *>(arg0);
  auto ptr_start = reinterpret_cast<uint16_t *>(arg1);

  for (auto ptr = ptr_start; ptr < ptr_start + h * width + w; ptr += width - w) {
    for (decltype(w) i = 0; i < w; i++) {
      *data_port = ~*ptr++;
      __builtin_prefetch(ptr);
    }
  }
}

#ifndef __clang__
__attribute__((interrupt_handler))
#endif
static void
handler() {
  void *caller;
  unsigned int arg0;
  unsigned int arg1;
  unsigned int arg2;
  unsigned int arg3;
  /*unsigned int r0;
  unsigned int r1;
  unsigned int r2;
  unsigned int r3;*/
  __asm__ ("sts pr, %0" : "=r"(caller));
  __asm__ volatile("stc r4_bank, %0" : "=r"(arg0));
  __asm__ volatile("stc r5_bank, %0" : "=r"(arg1));
  __asm__ volatile("stc r6_bank, %0" : "=r"(arg2));
  __asm__ volatile("stc r7_bank, %0" : "=r"(arg3));
  /*__asm__ volatile("stc r0_bank, %0" : "=r"(r0));
  __asm__ volatile("stc r1_bank, %0" : "=r"(r1));
  __asm__ volatile("stc r2_bank, %0" : "=r"(r2));
  __asm__ volatile("stc r3_bank, %0" : "=r"(r3));*/
  bankblockswitch();
  AS_STRUCT_MODIFY(UBC_CBR0, .ce = false);
  AS_STRUCT_MODIFY(UBC_CBR1, .ce = false);
  if (*launcher_ptr != 0xFF) {
    disable();
    bankblockswitch();
    return;
  }
  // Debug_Printf(0, 0, true, 0, "%u", mode);
  /*switch (mode) {
  case Mode::GEO:
    capture_geo(arg0, arg1, arg2, arg3);
    LCD_SetDrawingBounds(arg0, arg1, arg2, arg3);
    __asm__ ("sts pr, %0" : "=r"(caller));
    __asm__ volatile("ldc %0, spc" : : "r"(caller));
    break;

  case Mode::REG:
    capture_reg_switch(arg0);
    break;

  case Mode::WRITE:
    handle_write();
    break;
  }*/
  do_inverse(arg0, arg1, arg2, arg3);
  // Debug_Printf(3, 0, true, 0, "%u", mode);
  // LCD_Refresh();
  AS_STRUCT_MODIFY(UBC_CBR0, .ce = true);
  AS_STRUCT_MODIFY(UBC_CBR1, .ce = true);
  bankblockswitch();
  __asm__ volatile("ldc %0, spc" : : "r"(caller));
  /*
  __asm__ volatile("ldc %0, r0_bank" : : "r"(r0));
  __asm__ volatile("ldc %0, r1_bank" : : "r"(r1));
  __asm__ volatile("ldc %0, r2_bank" : : "r"(r2));
  __asm__ volatile("ldc %0, r3_bank" : : "r"(r3));
  __asm__ volatile("ldc %0, r4_bank" : : "r"(arg0));
  __asm__ volatile("ldc %0, r5_bank" : : "r"(arg1));
  __asm__ volatile("ldc %0, r6_bank" : : "r"(arg2));
  __asm__ volatile("ldc %0, r7_bank" : : "r"(arg3));*/
}

int main() {
  AS_STRUCT_SET(
      UBC_CBR1,
      {.id = ubc_cbr1_t::UBC_CBR1_ID_INSTRUCTION_FETCH_CYCLE, .ce = false});
  AS_STRUCT_SET(UBC_CBR0, {.id = ubc_cbr0_t::UBC_CBR0_ID_OPERAND_ACCESS_CYCLE,
                           .rw = ubc_cbr0_t::UBC_CBR0_RW_BUS_WRITE_CYCLE,
                           .ce = false});
  UBC_SetUserHandler(handler);
  AS_STRUCT_MODIFY(UBC_CBCR, .ubde = true);

  *UBC_CAR1 = reinterpret_cast<void *>(0x8002e5bc);
  *UBC_CAMR1 = 0;
  *UBC_CAR0 = launcher_ptr + 4;
  *UBC_CAMR0 = 0;

  AS_STRUCT_SET(UBC_CRR0, {.bie = true});
  AS_STRUCT_SET(UBC_CRR1, {.bie = true});

  Debug_SetCursorPosition(0, 0);

  *launcher_ptr = 0xFF;

  Debug_PrintString("Enabled!", true);
  LCD_Refresh();
  Debug_WaitKey();

  AS_STRUCT_MODIFY(UBC_CBR0, .ce = true);
  AS_STRUCT_MODIFY(UBC_CBR1, .ce = true);

  return EXIT_SUCCESS;
}