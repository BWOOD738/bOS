#pragma once

/* This will need an abstraction for different architectures. Also the stuff from regs.h could be moved here? */

void outb(unsigned short int port, unsigned char value); 
unsigned char inb(unsigned short int port);

void IoWait();

void Halt();