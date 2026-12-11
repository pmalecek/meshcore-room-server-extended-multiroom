#pragma once

// Room server status screens (overview, sub-room activity) for the shared server UITask.
// Built only for targets with a display whose UITask supports screen providers.

#include <helpers/ui/UIScreenProvider.h>

class MyMesh;

class RoomUI : public UIScreenProvider {
  MyMesh* _mesh;
  bool _started = false;
  uint16_t _last_num_posted = 0;

  void renderOverview(DisplayDriver* d);
  void renderRooms(DisplayDriver* d);
public:
  RoomUI(MyMesh* mesh) : _mesh(mesh) { }

  int  getNumScreens() override { return 2; }
  void renderScreen(int idx, DisplayDriver* display) override;
  int  checkWake() override;   // new post -> show room activity (if 'room.wake on')
};
