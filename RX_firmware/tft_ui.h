// ============================================================
//  tft_ui.h – TFT display declarations (Section 10 of the spec)
// ============================================================
#pragma once
#include "types.h"

void tftBegin();
void tftTick(const SysView& s, uint32_t t);   // call at 10 Hz
void tftNextPage();                            // black button short press
