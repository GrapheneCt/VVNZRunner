#pragma once

int freeCdramMemblock(void *vaddr);
void *allocCdramMemblock(unsigned int size);