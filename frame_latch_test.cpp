#include "frame_latch.h"
int main(){
 FrameLatch latch; int calls=0;
 auto consume=[&](auto* cursor,auto* frame){++calls; ++*cursor;frame->begin(); PenSample s{};s.valid=1;s.contact=calls==1;frame->consume(s);return true;};
 if(!latch.begin(10,consume)||!latch.frame.down||calls!=1)return 1;
 if(!latch.begin(10,consume)||!latch.frame.down||calls!=1)return 2;
 if(!latch.begin(11,consume)||!latch.frame.up||calls!=2)return 3;
 latch.reset();if(latch.active||latch.cursor)return 4;
 return 0;
}
