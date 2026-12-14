#include "player/player.h"

#include "core/natives.h"
#include "core/switches.h"
#include "core/while_on.h"
#include "menu/message.h"
#include "vehicle/showroom.h"

#include <string>

static WhileOn invincible;

void lose_a_star()
{
	Player player = native::PLAYER_ID();
	int stars = native::GET_PLAYER_WANTED_LEVEL(player);
	if (stars <= 0)
	{
		show_message("the police aren't after you");
		return;
	}
	stars--;
	if (stars == 0)
		native::CLEAR_PLAYER_WANTED_LEVEL(player);
	else
	{
		native::SET_PLAYER_WANTED_LEVEL(player, stars, false);
		native::SET_PLAYER_WANTED_LEVEL_NOW(player, false);
	}
	show_message("wanted level: " + std::to_string(stars));
}

void update_player()
{
	Player player = native::PLAYER_ID();
	invincible.update(active(switches::playerInvincible) || showroom_open(), [player](bool on) { native::SET_PLAYER_INVINCIBLE(player, on); });
	if (active(switches::neverWanted) && native::GET_PLAYER_WANTED_LEVEL(player) > 0) native::CLEAR_PLAYER_WANTED_LEVEL(player);
}
