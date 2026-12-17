#include "Interactions.h"

InteractionBase::~InteractionBase() {
  InteractionList *list = _list;
  if (list) list->remove(*this);
}

InteractionList::InteractionList(RGBroboFace &face, InteractionBase **slots, uint8_t capacity)
    : _face(face), _slots(slots), _cap(capacity) {
  for (uint8_t i = 0; i < _cap; i++) _slots[i] = nullptr;
  _face.setFrameHook(this);
}

InteractionList::~InteractionList() {
  clear();
  if (_face.frameHook() == this) _face.setFrameHook(nullptr);
}

bool InteractionList::addItem(InteractionBase &i) {
  FaceLockGuard<FaceMutex> g(_mutex);
  if (i._list) return false;
  int slot = -1;
  if (_count < _cap)
    slot = _count++;
  else  // full, unless something was removed during this frame: reuse its slot
    for (uint8_t k = 0; k < _count && slot < 0; k++)
      if (!_slots[k]) slot = k;
  if (slot < 0) return false;
  i._list = this;
  i._face = &_face;
  _slots[slot] = &i;
  return true;
}

bool InteractionList::remove(InteractionBase &i) {
  FaceLockGuard<FaceMutex> g(_mutex);
  if (i._list != this) return false;
  for (uint8_t k = 0; k < _count; k++) {
    if (_slots[k] != &i) continue;
    _slots[k] = nullptr;
    _holes = true;
    break;
  }
  i._list = nullptr;
  if (!_running) compact();  // mid-frame: onFrame() closes the hole when it is done
  return true;
}

void InteractionList::clear() {
  FaceLockGuard<FaceMutex> g(_mutex);
  for (uint8_t k = 0; k < _count; k++) {
    if (!_slots[k]) continue;
    _slots[k]->_list = nullptr;
    _slots[k] = nullptr;
  }
  _holes = true;
  if (!_running) compact();
}

void InteractionList::compact() {
  if (!_holes) return;
  uint8_t n = 0;
  for (uint8_t k = 0; k < _count; k++)
    if (_slots[k]) _slots[n++] = _slots[k];
  for (uint8_t k = n; k < _count; k++) _slots[k] = nullptr;
  _count = n;
  _holes = false;
}

int InteractionList::count() const {
  FaceLockGuard<FaceMutex> g(_mutex);
  int n = 0;
  for (uint8_t k = 0; k < _count; k++)
    if (_slots[k]) n++;
  return n;
}

bool InteractionList::contains(const InteractionBase &i) const {
  FaceLockGuard<FaceMutex> g(_mutex);
  return i._list == this;
}

void InteractionList::onFrame(unsigned long now) {
  FaceLockGuard<FaceMutex> g(_mutex);
  _running = true;
  // _count is read each time round, so one added from perform() may run this frame too
  // (or next frame, if it took the slot of one removed earlier in this frame).
  for (uint8_t k = 0; k < _count; k++) {
    InteractionBase *it = _slots[k];
    if (!it || !it->isEnabled()) continue;
    it->_now = now;
    if (it->check() && _slots[k] == it) it->perform();  // unless check() removed it
  }
  _running = false;
  compact();
}
