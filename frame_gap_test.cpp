#include "frame_samples.h"
int main(){FrameSamples f;PenSample s{};s.valid=1;s.contact=1;f.consume(s);if(!f.down||!f.held)return 1;f.begin();f.gap();if(!f.up||f.held||!f.discontinuity)return 2;f.consume(s);if(!f.down||!f.held)return 3;return 0;}
