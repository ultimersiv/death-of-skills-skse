#pragma once

namespace DeathOfSkills::Boxes
{
// the game's message box with buttons, through its own factory and queue, so no ESP is needed; a_onPressed gets the
// pressed button's index at the next player update, on the main thread. False when the box could not be made
bool Ask(const std::string& a_text, std::span<const std::string> a_buttons,
         std::function<void(std::size_t)> a_onPressed);

// a box with the game's own OK
bool Show(const std::string& a_text);

// one of ours is waiting to show or showing; the game is paused then, unless a mod unpauses menus
bool IsOpen();

// main thread, each frame: hands the boxes answered since to their callers
void Tick();

// the boxes and answers of the game that was left are dropped
void OnGameLoaded();
} // namespace DeathOfSkills::Boxes
