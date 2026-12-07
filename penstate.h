#pragma once
// Packet-driven state, not a Unity frame clock.
enum class PenPhase { Hover, TipDown, Drawing, TipUp };
struct PenState {
 PenPhase phase=PenPhase::Hover;
 PenPhase update(bool contact) {
  const bool held=phase==PenPhase::TipDown || phase==PenPhase::Drawing;
  return phase=contact?(held?PenPhase::Drawing:PenPhase::TipDown):(held?PenPhase::TipUp:PenPhase::Hover);
 }
 void reset(){phase=PenPhase::Hover;}
};
