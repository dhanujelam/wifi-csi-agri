// ============================================================
//  rgb.h – RGB light show API (Section 8A of the spec)
// ============================================================
#pragma once
#include "types.h"

void rgbBegin();
void rgbBootSweep();
void rgbButtonBlink();
void rgbTareComplete();
void rgbNoiseZeroed();
void rgbUpdateLevel(const SysView& s);
void rgbTick(const SysView& s, uint32_t t);
