#pragma once

#include <helpers/ui/DisplayDriver.h>

// Optional extra screens for a UITask (e.g. room server status screens).
// The UITask shows the provider's screens first, then its own built-in screen,
// and cycles through them with a click of the user button.
class UIScreenProvider {
public:
  virtual int  getNumScreens() = 0;                                  // number of extra screens
  virtual void renderScreen(int idx, DisplayDriver* display) = 0;    // draw screen 'idx' (0 .. getNumScreens()-1)
  // polled from UITask::loop(): return a screen index to turn the display on and show it, or -1
  virtual int  checkWake() { return -1; }
  virtual ~UIScreenProvider() {}
};
