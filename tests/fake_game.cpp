#include "fake_game.h"

#include <cstdio>

namespace fake {

World world;
std::vector<std::string> screen, drawing;
std::map<UINT64, std::vector<Arguments>> calls;

namespace {

using Script = void (*)();
using KeyHandler = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);

Script script;
KeyHandler keyHandler;
void *testFiber, *scriptFiber;
UINT64 identifier;
Arguments arguments;
UINT64 result[3];
bool lineGoesDown; // the last straight line, as when looking for the ground

// What SET_TEXT_... has set up
std::string style, pendingText;

void return_float(float value)
{
	std::memcpy(result, &value, sizeof value);
}

void return_vector(const Vec &v)
{
	std::memcpy(&result[0], &v.x, 4);
	std::memcpy(&result[1], &v.y, 4);
	std::memcpy(&result[2], &v.z, 4);
}

void return_text(const char *text)
{
	result[0] = reinterpret_cast<UINT64>(text);
}

const char *text_argument(int index)
{
	return reinterpret_cast<const char *>(arguments[index]);
}

Car &car(int index = 0)
{
	return world.cars[static_cast<int>(arguments[index])];
}

void write_vector(int index, const Vec &v)
{
	auto *out = reinterpret_cast<UINT64 *>(arguments[index]);
	std::memcpy(&out[0], &v.x, 4);
	std::memcpy(&out[1], &v.y, 4);
	std::memcpy(&out[2], &v.z, 4);
}

Vec position_of(int entity)
{
	return entity == kPlayerPed ? Vec{} : world.cars[entity].position;
}

Vec argument_vector(int first)
{
	return {as_float(arguments[first]), as_float(arguments[first + 1]), as_float(arguments[first + 2])};
}

// Everything faces along y, so the entity's own axes are the world's.
Vec moved(const Vec &a, const Vec &b, float by)
{
	return {a.x + by * b.x, a.y + by * b.y, a.z + by * b.z};
}

void answer()
{
	char line[256];
	switch (identifier)
	{
	case 0xD80958FC74E988A6: result[0] = kPlayerPed; break;               // PLAYER_PED_ID
	case 0x4F8644AF03D0E0D6: result[0] = kPlayer; break;                  // PLAYER_ID
	case 0x49C32D60007AFA47: result[0] = 1; break;                        // IS_PLAYER_CONTROL_ON
	case 0xE28E54788CE8F12D: result[0] = world.stars; break;              // GET_PLAYER_WANTED_LEVEL
	case 0x39FF19C64EF7DA5B: world.stars = static_cast<int>(arguments[1]); break;
	case 0xB302540597885499: world.stars = 0; break;                      // CLEAR_PLAYER_WANTED_LEVEL
	case 0x997ABD671D25CA0B: result[0] = 0xAB00 | (arguments[0] == kPlayerPed && world.inVehicle != 0); break; // with leftovers
	case 0x9A9112A0FE9A4713: result[0] = world.inVehicle; break;          // GET_VEHICLE_PED_IS_IN
	case 0xBB40DD2270B65366: result[0] = kPlayerPed; break;               // GET_PED_IN_VEHICLE_SEAT
	case 0xF75B0D629E1C063D: world.inVehicle = static_cast<int>(arguments[1]); break;
	case 0x937C71165CF334B3: result[0] = 1; break;                        // IS_WEAPON_VALID
	case 0x8DECB02F88F428BC: result[0] = world.weapons.count(arguments[1]); break;
	case 0xBF0FD6E56C964FCB: world.weapons[arguments[1]] = static_cast<int>(arguments[2]); break;
	case 0x4899CB088EDF59B8: world.weapons.erase(arguments[1]); break;     // REMOVE_WEAPON_FROM_PED
	case 0x7DCE8BDA0F1C1200: result[0] = world.skydiving; break;          // IS_PED_IN_PARACHUTE_FREE_FALL
	case 0xB0760331C7AA4155: result[0] = world.falling && arguments[1] == 423; break; // GET_IS_TASK_ACTIVE
	case 0x57E457CD2C0FC168: result[0] = world.sprinting; break;          // IS_PED_SPRINTING
	case 0x7239B21A38F536BA: result[0] = 1; break;                        // DOES_ENTITY_EXIST
	case 0x886E37EC497200B6: result[0] = world.airborne; break;           // IS_ENTITY_IN_AIR
	case 0x17FFC1B2BA35A494: result[0] = car(1).touching; break;          // IS_ENTITY_TOUCHING_ENTITY
	case 0x9F47B058362C84B5: result[0] = car().model; break;              // GET_ENTITY_MODEL
	case 0x3FEF770D40960D5A: return_vector(position_of(static_cast<int>(arguments[0]))); break;
	case 0x0A794A5A57F8DF91: return_vector({0, 1, 0}); break;             // GET_ENTITY_FORWARD_VECTOR
	case 0x4805D2B1D8CF94A9: return_vector(car().velocity); break;
	case 0x1C99BB7B6E96D16F: car().velocity = argument_vector(1); break;  // SET_ENTITY_VELOCITY
	case 0x1899F328B0E12848: return_vector(moved(position_of(static_cast<int>(arguments[0])), argument_vector(1), 1)); break;
	case 0x2274BC1C4885E333: return_vector(moved(argument_vector(1), position_of(static_cast<int>(arguments[0])), -1)); break;
	case 0x35B9E0803292B641: case 0x19AAC8F07BFEC53E: result[0] = arguments[0] != 0xB779A091; break; // the Adder is missing
	case 0x98A4EB5D89A0C952: result[0] = world.modelsLoad; break;         // HAS_MODEL_LOADED
	case 0x03E8D3D5F549087A: write_vector(1, {-1, -2, -0.5f}); write_vector(2, {1, 2, 1}); break;
	case 0xAF35D0D2583051B0:                                              // CREATE_VEHICLE
		result[0] = world.nextCar;
		world.cars[world.nextCar++] = {arguments[0], argument_vector(1), {}};
		break;
	case 0xEA386986E786A54F:                                              // DELETE_VEHICLE
		world.cars.erase(*reinterpret_cast<int *>(arguments[0]));
		*reinterpret_cast<int *>(arguments[0]) = 0;
		break;
	case 0xB51194800B257161: result[0] = 55; break;                       // CREATE_CAM_WITH_PARAMS
	case 0x07E5B515DB0636FC: world.ownCamera = arguments[0] & 1; break;   // RENDER_SCRIPT_CAMS
	case 0x428CA6DBD1094446: world.frozen[static_cast<int>(arguments[0])] = arguments[1] & 1; break;
	case 0x629BFA74418D6239: *reinterpret_cast<int *>(arguments[0]) = 0; break;
	case 0xF271147EB7B40F12: return_float(1000); break;
	case 0xC45D23BAF168AAB8: return_float(car().engine); break;
	case 0x45F6D8EEF34ABEF1: car().engine = as_float(arguments[1]); break;
	case 0xF417C2502FFFED43: return_float(50); break;                     // top speed
	case 0xDEDF1C8BD47C2200: result[0] = arguments[0] % 23; break;        // class
	case 0xB215AAC32D25D019: return_text(arguments[0] % 2 ? "SHARED" : "MISSING"); break;
	case 0xAC09CA973C564252: result[0] = strcmp(text_argument(0), "SHARED") == 0; break;
	case 0x7B5280EBA9840C72: return_text("Shared Name"); break;
	case 0x7F6DB52EEFC96DF8: result[0] = 1; break;                        // IS_THIS_MODEL_A_CAR
	case 0xE2587F8CBBD87B1D: result[0] = arguments[1] == 74 ? world.laserButton : arguments[1] == 24 ? world.trigger : arguments[1] == 22 ? world.jumpButton : world.boostButton; break;
	case 0x6AC7003FA6E5575E: result[0] = world.cars.count(static_cast<int>(arguments[0])) && !car().person; break; // IS_ENTITY_A_VEHICLE
	case 0x524AC5ECEA15343E: result[0] = arguments[0] == kPlayerPed || (world.cars.count(static_cast<int>(arguments[0])) && car().person); break; // IS_ENTITY_A_PED
	case 0xAAA34F8A7CB32098: world.falling = false; break;                // CLEAR_PED_TASKS_IMMEDIATELY
	case 0x560A43136EB58105: world.helmetAllowed = arguments[1] & 1; break; // SET_PED_HELMET
	case 0xF33BDFE19B309B19: result[0] = world.helmet; break;             // IS_PED_WEARING_HELMET
	case 0xA7B2458D0AD6DED8: world.helmet = false; break;                 // REMOVE_PED_HELMET
	case 0x47E4E977581C5B55: result[0] = car().limp; break;               // IS_PED_RAGDOLL
	case 0xAE99FB955581844A: car().limp = true; break;                    // SET_PED_TO_RAGDOLL
	case 0xADF692B254977C0C: if (world.weapons.count(arguments[1])) world.gun = arguments[1]; break; // SET_CURRENT_PED_WEAPON
	case 0x0A6DB4965674D243: result[0] = world.gun; break;                // GET_SELECTED_PED_WEAPON
	case 0x7EE53118C892B513: result[0] = world.aiming; break;             // GET_PED_CONFIG_FLAG
	case 0x34616828CD07F1A1: result[0] = world.shooting; break;           // IS_PED_SHOOTING
	case 0x5F9532F3B5CC2551: result[0] = arguments[0] != kPlayerPed && car().dead; break;               // IS_ENTITY_DEAD
	case 0xBA71116ADF5B514C: car().dead = true; break;                    // EXPLODE_VEHICLE
	case 0xFB71170B7E76ACBA: result[0] = strcmp(text_argument(1), "headlight_l") == 0 ? 3 : 4; break;
	case 0x44A8FCB8ED227738: return_vector(moved(position_of(static_cast<int>(arguments[0])), {arguments[1] == 3 ? -0.7f : 0.7f, 2, 0}, 1)); break;
	case 0xA200EB1EE790F448: return_vector({0, -6, 2}); break;            // GET_FINAL_RENDERED_CAM_COORD
	case 0x377906D8A31E5586:                                              // a straight line
		result[0] = 1;
		lineGoesDown = arguments[0] == arguments[3] && arguments[1] == arguments[4];
		break;
	case 0x65287525D951F6BE:                                              // and what it met
		result[0] = 2;
		if (lineGoesDown)
		{
			*reinterpret_cast<int *>(arguments[1]) = !world.airborne;
			write_vector(2, {0, 0, -1});
			break;
		}
		*reinterpret_cast<int *>(arguments[1]) = world.inLaser || world.materialInLaser;
		write_vector(2, world.cars.count(world.inLaser) ? world.cars[world.inLaser].position : Vec{0, 30, 0});
		write_vector(3, {0, -1, 0});
		*reinterpret_cast<std::uint32_t *>(arguments[4]) = static_cast<std::uint32_t>(world.materialInLaser);
		*reinterpret_cast<int *>(arguments[5]) = world.inLaser;
		break;
	case 0x6B83617E04503888: result[0] = ++world.fires; break;            // START_SCRIPT_FIRE
	case 0x8702416E512EC454: result[0] = 1; break;                        // HAS_NAMED_PTFX_ASSET_LOADED
	case 0x91AEF906BCA88877: result[0] = arguments[1] == 45 ? world.diveButton : world.jumpButton; break; // IS_DISABLED_CONTROL_JUST_PRESSED
	case 0xD031A9162D01088C: result[0] = 1; break;                        // HAS_ANIM_DICT_LOADED
	case 0x11E65974A982637C: return_float(arguments[1] == 31 ? -world.stickAhead : world.steering); break;
	case 0x79CFD9827CC979B6: result[0] = static_cast<UINT64>(-1); break;  // GET_PED_PARACHUTE_STATE
	case 0x15C40837039FFAF7: return_float(1 / 60.0f); break;              // GET_FRAME_TIME
	case 0x109697E2FFBAC8A1: result[0] = world.vehicleRadio; break;       // DOES_PLAYER_VEH_HAVE_RADIO
	case 0xF6D733C32076AD03: return_text(world.station.c_str()); break;   // GET_PLAYER_RADIO_STATION_NAME
	case 0xC69EDA28699D5107: world.station = text_argument(0); break;     // SET_RADIO_TO_STATION_NAME
	case 0xF1620ECB50E01DE7: result[0] = 3; break;                        // GET_NUM_UNLOCKED_RADIO_STATIONS
	case 0xB28ECA15046CA8B9: return_text(arguments[0] == 0 ? "RADIO_02_POP" : arguments[0] == 1 ? "RADIO_03_HIPHOP_NEW" : "RADIO_19_USER"); break; // GET_RADIO_STATION_NAME
	case 0xBF286C554784F3DF: world.phoneRadio = arguments[0] & 1; break;  // SET_MOBILE_PHONE_RADIO_STATE
	case 0xD3C2E180A40F031E: result[0] = world.cutscene; break;           // IS_CUTSCENE_PLAYING
	case 0x25223CA6B4D20B7F: result[0] = world.clock / 3600; break;
	case 0x13D2B8ADD79640F2: result[0] = world.clock / 60 % 60; break;
	case 0x494E97C2EF27C470: result[0] = world.clock % 60; break;
	case 0x47C3B5848C3E45D8: world.clock = static_cast<int>(arguments[0] * 3600 + arguments[1] * 60 + arguments[2]); break;
	case 0xD716F30D8C8980E2: world.clock = static_cast<int>(world.clock + arguments[0] * 3600 + arguments[1] * 60 + arguments[2]) % 86400; break;
	case 0xED712CA327900C8A: world.weather = text_argument(0); break;
	case 0xA43D5C6FE51ADBEF: world.keptWeather = text_argument(0); break;
	case 0x338D2E3477711050: world.keptWeather.clear(); break;
	case 0xDB88A37483346780: return_float(as_float(arguments[0]) * 0.0555f); break;
	case 0x3A618A217E5154F0:                                              // DRAW_RECT
		snprintf(line, sizeof line, "rect %f %f %f %f %d %d %d %d", as_float(arguments[0]), as_float(arguments[1]), as_float(arguments[2]),
		         as_float(arguments[3]), int(arguments[4]), int(arguments[5]), int(arguments[6]), int(arguments[7]));
		drawing.push_back(line);
		break;
	case 0x66E0276CC5F6B9DA: style = "font " + std::to_string(arguments[0]); break;
	case 0x07C837F9A01C34C9: style += " " + std::to_string(as_float(arguments[1])); break;
	case 0xBE6B23FFA53FB442: for (int i = 0; i < 3; i++) style += " " + std::to_string(arguments[i]); break;
	case 0xC02F4DBFB51D988B: case 0x6B3C4650BC8BEE47: style += " " + std::to_string(arguments[0] & 1); break;
	case 0x6C188BE134E074AA: pendingText = text_argument(0); break;
	case 0xCD015E5BB0D96A57:                                              // END_TEXT_COMMAND_DISPLAY_TEXT
		snprintf(line, sizeof line, " %f %f ", as_float(arguments[0]), as_float(arguments[1]));
		drawing.push_back(style + line + pendingText);
		screen.push_back(pendingText);
		break;
	}
}

void CALLBACK script_fiber(void *)
{
	script();
}

} // namespace

float as_float(UINT64 argument)
{
	float value;
	std::memcpy(&value, &argument, sizeof value);
	return value;
}

bool load_menu()
{
	testFiber = ConvertThreadToFiber(nullptr);
	if (!LoadLibraryA("MinntyModMenu.asi") || !script || !keyHandler) return false;
	scriptFiber = CreateFiber(0, script_fiber, nullptr);
	return true;
}

void frames(int count)
{
	calls.clear();
	for (int i = 0; i < count; i++)
	{
		screen.clear();
		drawing.clear();
		SwitchToFiber(scriptFiber);
	}
}

void press(DWORD key)
{
	keyHandler(key, 1, 0, FALSE, FALSE, FALSE, FALSE);
	keyHandler(key, 1, 0, FALSE, FALSE, TRUE, TRUE);
	frames(1);
}

bool shows(const std::string &text)
{
	for (const std::string &each : screen)
		if (each == text) return true;
	return false;
}

} // namespace fake

extern "C" {
void fake_register(HMODULE, fake::Script main) { fake::script = main; }
void fake_unregister(HMODULE) {}
void fake_keyboard(fake::KeyHandler handler) { fake::keyHandler = handler; }
void fake_no_keyboard(fake::KeyHandler) {}
void fake_wait(DWORD) { SwitchToFiber(fake::testFiber); }
int fake_all_vehicles(int *handles, int capacity)
{
	int count = 0;
	for (auto &each : fake::world.cars)
		if (count < capacity && !each.second.person) handles[count++] = each.first;
	return count;
}
int fake_all_peds(int *handles, int capacity)
{
	int count = 0;
	for (auto &each : fake::world.cars)
		if (count < capacity && each.second.person) handles[count++] = each.first;
	return count;
}
void fake_init(UINT64 identifier)
{
	fake::identifier = identifier;
	fake::arguments.clear();
}
void fake_push(UINT64 value) { fake::arguments.push_back(value); }
UINT64 *fake_call()
{
	std::memset(fake::result, 0, sizeof fake::result);
	fake::calls[fake::identifier].push_back(fake::arguments);
	fake::answer();
	return fake::result;
}
}
