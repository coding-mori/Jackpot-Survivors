#ifndef ACTION_H
#define ACTION_H

#include <string>
#include "vec2.h"


enum class eActionNames {
  NONE,
  PAUSE,
  QUIT,
  PLAY,
  MUTE,
  TOGGLE_TEXTURE,
  TOGGLE_COLLISION,
  TOGGLE_GRID,
  UP,
  DOWN,
  LEFT,
  RIGHT,
  ATTACK,
  LEFT_CLICK,
  MIDDLE_CLICK,
  RIGHT_CLICK,
  MOUSE_MOVE,
  MENU_PREVIOUS,
  MENU_NEXT
};

enum class eActionTypes {
  NONE,
  START,
  END
};

class Action {
  eActionNames m_name = eActionNames::NONE;
  eActionTypes m_type = eActionTypes::NONE;
  vec2 m_pos = vec2(0, 0);

public:
    Action();
    Action(eActionNames name, eActionTypes type);
    Action(eActionNames name, vec2 pos);
    Action(eActionNames name, eActionTypes type, vec2 pos);

    eActionNames name() const;
    eActionTypes type() const;
    const vec2& pos() const;
    std::string toString() const;
};

#endif //ACTION_H