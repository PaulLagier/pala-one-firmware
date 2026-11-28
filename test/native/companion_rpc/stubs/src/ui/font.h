#pragma once
namespace Font {
inline int size=10,gap=0;
inline bool bionic=false,half=false;
inline int currentBodySize(){return size;}
inline int currentLineGap(){return gap;}
inline bool bionicEnabled(){return bionic;}
inline bool halfParagraphGapsEnabled(){return half;}
inline void setBodySize(int value){size=value;}
inline void setLineGap(int value){gap=value;}
inline void setBionic(bool value){bionic=value;}
inline void setHalfParagraphGaps(bool value){half=value;}
}
