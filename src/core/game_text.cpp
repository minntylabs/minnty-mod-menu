#include "core/game_text.h"

#include "core/natives.h"

std::string game_text(const char *label, const std::string &otherwise)
{
	if (!label || !native::DOES_TEXT_LABEL_EXIST(label)) return otherwise;
	const char *text = native::GET_FILENAME_FOR_AUDIO_CONVERSATION(label);
	return text && *text && std::string(text) != "NULL" ? text : otherwise;
}
