#include <sstream>
#include "../include/Action.h"

Action::Action() = default;

Action::Action(eActionNames name, eActionTypes type)
    : m_name(name), m_type(type) {
}

Action::Action(eActionNames name, vec2 pos)
    : m_name(name), m_pos(pos) {
}

Action::Action(eActionNames name, eActionTypes type, vec2 pos)
    : m_name(name), m_type(type), m_pos(pos) {
}

eActionNames Action::name() const {
    return m_name;
}

eActionTypes Action::type() const {
    return m_type;
}

const vec2& Action::pos() const {
    return m_pos;
}

std::string Action::toString() const {
    std::stringstream ss;
    ss << static_cast<int>(name()) << " " << static_cast<int>(type()) << " "
        << static_cast<int>(pos().x) << " " << static_cast<int>(pos().y);
    return ss.str();
}