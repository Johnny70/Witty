// MODULE: window/sdl_key_map
// RESPONSIBILITY: Implementation of virtual_key_from_sdl.
// DEPENDS ON: window/sdl_key_map.h, window/virtual_keys.h
// EXPOSES: see sdl_key_map.h
#include "window/sdl_key_map.h"

#include "window/virtual_keys.h"

namespace witty {

namespace {

struct KeyPair {
    SDL_Keycode sdl_key;
    unsigned virtual_key;
};

constexpr KeyPair kNamedKeys[] = {
    {SDLK_BACKSPACE, vk::BACK},   {SDLK_TAB, vk::TAB},           {SDLK_RETURN, vk::RETURN},
    {SDLK_KP_ENTER, vk::RETURN},  {SDLK_ESCAPE, vk::ESCAPE},     {SDLK_SPACE, vk::SPACE},
    {SDLK_PAGEUP, vk::PRIOR},     {SDLK_PAGEDOWN, vk::NEXT},     {SDLK_END, vk::END},
    {SDLK_HOME, vk::HOME},        {SDLK_LEFT, vk::LEFT},         {SDLK_UP, vk::UP},
    {SDLK_RIGHT, vk::RIGHT},      {SDLK_DOWN, vk::DOWN},         {SDLK_INSERT, vk::INSERT},
    {SDLK_DELETE, vk::DELETE_KEY}, {SDLK_COMMA, vk::OEM_COMMA},  {SDLK_PERIOD, vk::OEM_PERIOD},
    {SDLK_LEFTBRACKET, vk::OEM_OPEN_BRACKET}, {SDLK_RIGHTBRACKET, vk::OEM_CLOSE_BRACKET},
    {SDLK_F1, vk::F1},            {SDLK_F2, vk::F2},             {SDLK_F3, vk::F3},
    {SDLK_F4, vk::F4},            {SDLK_F5, vk::F5},             {SDLK_F6, vk::F6},
    {SDLK_F7, vk::F7},            {SDLK_F8, vk::F8},             {SDLK_F9, vk::F9},
    {SDLK_F10, vk::F10},          {SDLK_F11, vk::F11},           {SDLK_F12, vk::F12},
};

constexpr unsigned kCaseDistance = 'a' - 'A';

}  // namespace

unsigned virtual_key_from_sdl(SDL_Keycode key) {
    if (key >= SDLK_a && key <= SDLK_z) {
        return static_cast<unsigned>(key) - kCaseDistance;
    }
    if (key >= SDLK_0 && key <= SDLK_9) {
        return static_cast<unsigned>(key);
    }
    for (const KeyPair& pair : kNamedKeys) {
        if (pair.sdl_key == key) {
            return pair.virtual_key;
        }
    }
    return 0;
}

}  // namespace witty
