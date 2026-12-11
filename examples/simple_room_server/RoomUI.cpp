#include "RoomUI.h"
#include "MyMesh.h"

#define RECENT_POST_SECS  60   // room row marked with '>' if it got a post within this time

// UTF-8 -> plain ASCII for the built-in display font (Czech + a few German letters, others -> '?')
static void toDisplayAscii(char* dest, const char* src, size_t dest_size) {
  static const struct { uint16_t cp; char a; } map[] = {
    {0xE1,'a'},{0x10D,'c'},{0x10F,'d'},{0xE9,'e'},{0x11B,'e'},{0xED,'i'},{0x148,'n'},{0xF3,'o'},
    {0x159,'r'},{0x161,'s'},{0x165,'t'},{0xFA,'u'},{0x16F,'u'},{0xFD,'y'},{0x17E,'z'},
    {0xC1,'A'},{0x10C,'C'},{0x10E,'D'},{0xC9,'E'},{0x11A,'E'},{0xCD,'I'},{0x147,'N'},{0xD3,'O'},
    {0x158,'R'},{0x160,'S'},{0x164,'T'},{0xDA,'U'},{0x16E,'U'},{0xDD,'Y'},{0x17D,'Z'},
    {0xE4,'a'},{0xF6,'o'},{0xFC,'u'},{0xC4,'A'},{0xD6,'O'},{0xDC,'U'},{0xDF,'s'},
  };
  size_t j = 0;
  for (size_t i = 0; src[i] && j < dest_size - 1; ) {
    unsigned char c = (unsigned char)src[i];
    if (c < 0x80) {
      dest[j++] = (c >= 32 && c <= 126) ? c : '?';
      i++;
      continue;
    }
    // decode UTF-8 sequence
    uint32_t cp = 0;
    int extra = 0;
    if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
    i++;
    while (extra-- > 0 && src[i] && ((unsigned char)src[i] & 0xC0) == 0x80) {
      cp = (cp << 6) | ((unsigned char)src[i] & 0x3F);
      i++;
    }
    char a = '?';
    for (size_t k = 0; k < sizeof(map)/sizeof(map[0]); k++) {
      if (map[k].cp == cp) { a = map[k].a; break; }
    }
    dest[j++] = a;
  }
  dest[j] = 0;
}

// "-", "12s", "5m", "3h", "2d"
static void formatAge(char* out, size_t size, uint32_t now, uint32_t ts) {
  if (ts == 0) { snprintf(out, size, "-"); return; }
  uint32_t d = now > ts ? now - ts : 0;
  if (d < 60) snprintf(out, size, "%us", (unsigned)d);
  else if (d < 3600) snprintf(out, size, "%um", (unsigned)(d / 60));
  else if (d < 86400) snprintf(out, size, "%uh", (unsigned)(d / 3600));
  else snprintf(out, size, "%ud", (unsigned)(d / 86400));
}

void RoomUI::renderOverview(DisplayDriver* d) {
  char tmp[40], name[24];

  toDisplayAscii(name, _mesh->getNodeName(), sizeof(name));
  d->setCursor(0, 0);
  d->print(name);

  if (_mesh == NULL) return;
  uint32_t now = _mesh->getCurrentTime();

  d->setCursor(0, 14);
  snprintf(tmp, sizeof(tmp), "Online: %d", _mesh->getNumOnlineClients());
  d->print(tmp);

  d->setCursor(0, 24);
  snprintf(tmp, sizeof(tmp), "Zpravy: %d/%d", _mesh->getNumBufferedPosts(), _mesh->getMaxPosts());
  d->print(tmp);

  // newest post over all rooms
  SubRoomStats st;
  uint32_t newest = 0;
  int newest_room = -1, n_rooms = 0;
  for (int i = 0; i < MAX_SUBROOMS; i++) {
    _mesh->getRoomStats(i, st);
    if (!st.active) continue;
    n_rooms++;
    if (st.last_post > newest) { newest = st.last_post; newest_room = i; }
  }
  char age[8];
  formatAge(age, sizeof(age), now, newest);
  d->setCursor(0, 34);
  if (newest_room >= 0) {
    _mesh->getRoomStats(newest_room, st);
    toDisplayAscii(name, st.name, 8);   // max 7 chars, line fits 21 chars
    snprintf(tmp, sizeof(tmp), "Posledni: %s %s", age, name);
  } else {
    snprintf(tmp, sizeof(tmp), "Posledni: -");
  }
  d->print(tmp);

  d->setCursor(0, 44);
  snprintf(tmp, sizeof(tmp), "Rooms: %d", n_rooms);
  d->print(tmp);
}

void RoomUI::renderRooms(DisplayDriver* d) {
  // columns (6px font): marker+no+name | posts | clients | age
  const int x_posts = 80, x_clients = 98, x_age = d->width();
  char tmp[24], name[12];

  d->setCursor(0, 0);
  d->print("Room");
  d->drawTextRightAlign(x_posts, 0, "zp");
  d->drawTextRightAlign(x_clients, 0, "kl");
  d->drawTextRightAlign(x_age, 0, "akt");
  d->fillRect(0, 9, d->width(), 1);

  if (_mesh == NULL) return;
  uint32_t now = _mesh->getCurrentTime();

  int y = 12;
  SubRoomStats st;
  for (int i = 0; i < MAX_SUBROOMS; i++) {
    _mesh->getRoomStats(i, st);
    if (!st.active) continue;

    bool recent = st.last_post && now >= st.last_post && now - st.last_post < RECENT_POST_SECS;
    toDisplayAscii(name, st.name, 9);    // max 8 chars, so it ends before the posts column
    snprintf(tmp, sizeof(tmp), "%c%d %s", recent ? '>' : ' ', i, name);
    d->setCursor(0, y);
    d->print(tmp);

    snprintf(tmp, sizeof(tmp), "%d", st.posts);
    d->drawTextRightAlign(x_posts, y, tmp);
    snprintf(tmp, sizeof(tmp), "%d", st.clients);
    d->drawTextRightAlign(x_clients, y, tmp);
    formatAge(tmp, sizeof(tmp), now, st.last_post);
    d->drawTextRightAlign(x_age, y, tmp);
    y += 10;
  }
}

void RoomUI::renderScreen(int idx, DisplayDriver* display) {
  if (idx == 1) renderRooms(display);
  else renderOverview(display);
}

int RoomUI::checkWake() {
  uint16_t n = _mesh->getNumPosted();
  if (!_started) {   // first call: just remember the counter
    _started = true;
    _last_num_posted = n;
    return -1;
  }
  if (n == _last_num_posted) return -1;
  _last_num_posted = n;
  return _mesh->isDisplayWakeOn() ? 1 : -1;   // 1 = room activity screen
}
