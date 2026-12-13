// Works the menu from the controller. The game's own reading of the controller
// passes through here, so a press meant for the menu never reaches the game.
#pragma once

// Called once, from the script: earlier, the game may not be ready for it.
void start_controller();

// Called once a frame.
void update_controller(bool menuOpen);
