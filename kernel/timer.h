#pragma once

#include <types.h>
#include "arch/x86_64/isr.h"
#include "arch/system.h"
#include "arch/regs.h"

/* TODO: Replace PIT with HPET and just use HPET as default and PIT as fallback */

#define TIMER_IRQ 0

void pitInit();
void sleep();
unsigned int readPitCount();
