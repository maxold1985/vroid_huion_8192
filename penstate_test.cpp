#include "penstate.h"
#include <cassert>
int main(){PenState s; assert(s.update(false)==PenPhase::Hover);assert(s.update(true)==PenPhase::TipDown);assert(s.update(true)==PenPhase::Drawing);assert(s.update(false)==PenPhase::TipUp);assert(s.update(false)==PenPhase::Hover);assert(s.update(true)==PenPhase::TipDown);s.reset();assert(s.update(false)==PenPhase::Hover);}
