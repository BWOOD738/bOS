#pragma once

#include "types.h"
#include "arch/x86_64/isr.h"
#include "arch/system.h"
#include "kernel/lib/kprintf.h"
#include "arch/regs.h"

#define KEYBOARD_IRQ 1
#define PS2_DATA 0x60
#define PS2_CMD 0x64

void initKeyboardPS2();

void keyboardDisablePS2();
