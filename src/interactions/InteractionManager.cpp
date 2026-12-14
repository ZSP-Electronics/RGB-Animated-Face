#include "InteractionManager.h"
#include <string.h>

InteractionManager::~InteractionManager() {
  clear();
}

bool InteractionManager::add(InteractionBase &i) {
  if (i._owner) return false;
  i._owner = this;
  i._face = &_face;
  i._next = nullptr;
  InteractionBase **slot = &_head;
  while (*slot) slot = &(*slot)->_next;
  *slot = &i;
  i.onAttach();
  return true;
}

bool InteractionManager::remove(InteractionBase &i) {
  if (i._owner != this) return false;
  for (InteractionBase **slot = &_head; *slot; slot = &(*slot)->_next) {
    if (*slot != &i) continue;
    i.onDetach();
    *slot = i._next;
    if (_captured == &i) _captured = nullptr;
    i._next = nullptr;
    i._face = nullptr;
    i._owner = nullptr;
    return true;
  }
  return false;
}

void InteractionManager::clear() {
  while (_head) remove(*_head);
}

uint8_t InteractionManager::count() const {
  uint8_t n = 0;
  for (InteractionBase *i = _head; i; i = i->_next) n++;
  return n;
}

InteractionBase *InteractionManager::at(uint8_t index) const {
  InteractionBase *i = _head;
  while (i && index--) i = i->_next;
  return i;
}

InteractionBase *InteractionManager::find(const char *name) const {
  if (!name) return nullptr;
  for (InteractionBase *i = _head; i; i = i->_next)
    if (i->_name && strcmp(i->_name, name) == 0) return i;
  return nullptr;
}

bool InteractionManager::touch(const TouchInput &t) {
  if (t.type != TouchInput::Down && _captured) {
    InteractionBase *c = _captured;
    if (t.type == TouchInput::Up) _captured = nullptr;
    if (c->_enabled) c->onTouch(t);
    return true;
  }
  _captured = nullptr;
  for (InteractionBase *i = _head; i; i = i->_next) {
    if (!i->_enabled || !i->onTouch(t)) continue;
    if (t.type == TouchInput::Down) _captured = i;
    return true;
  }
  return false;
}

void InteractionManager::update(uint32_t nowMs) {
  for (InteractionBase *i = _head; i; i = i->_next)
    if (i->_enabled) i->onUpdate(nowMs);
}

bool InteractionManager::activate(const char *name, int arg) {
  InteractionBase *i = find(name);
  return i && i->activate(arg);
}
