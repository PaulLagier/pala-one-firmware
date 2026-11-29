#pragma once
inline unsigned readerErrors=0;
inline void drawCenter(const char*,const char*){++readerErrors;}

#include "src/hal/display.h"
inline void prepareMenuFrame(){beginPageCanvas();}
inline int drawSectionHeader(const char* text){u8g2.setCursor(0,20);u8g2.print(text);return 42;}

inline void drawBatteryBottomLeft() {}
