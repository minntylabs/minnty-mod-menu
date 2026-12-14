// The game's own script functions ("natives") that the menu uses, under their
// official names. Each is called by its identifier through Script Hook V.
// Identifiers are from ScriptHookVDotNet: see THIRD_PARTY_NOTICES.md.
#pragma once

#include "core/script_hook.h"

#include <cstdint>
#include <cstring>
#include <type_traits>

using Hash = std::uint32_t;
using Entity = int;
using Ped = Entity;
using Vehicle = Entity;
using Player = int;

// The game gives each number 8 bytes.
struct Vector3
{
	alignas(8) float x;
	alignas(8) float y;
	alignas(8) float z;
};

namespace native {

namespace detail {

template <typename T>
void push(T value)
{
	static_assert(sizeof(T) <= sizeof(UINT64), "an argument must fit in 64 bits");
	UINT64 slot = 0;
	std::memcpy(&slot, &value, sizeof value);
	shv::nativePush(slot);
}

template <typename Result, typename... Arguments>
Result call(UINT64 identifier, Arguments... arguments)
{
	shv::nativeInit(identifier);
	(push(arguments), ...);
	const UINT64 *returned = shv::nativeCall();
	if constexpr (std::is_same_v<Result, bool>)
		return (*returned & 0xFF) != 0; // the rest can be leftovers
	else if constexpr (!std::is_void_v<Result>)
	{
		Result result;
		std::memcpy(&result, returned, sizeof result);
		return result;
	}
}

} // namespace detail

// Player
inline Player PLAYER_ID() { return detail::call<Player>(0x4F8644AF03D0E0D6); }
inline Ped PLAYER_PED_ID() { return detail::call<Ped>(0xD80958FC74E988A6); }
inline bool IS_PLAYER_CONTROL_ON(Player player) { return detail::call<bool>(0x49C32D60007AFA47, player); }
inline void SET_PLAYER_INVINCIBLE(Player player, bool on) { detail::call<void>(0x239528EACDC3E7DE, player, on); }
inline int GET_PLAYER_WANTED_LEVEL(Player player) { return detail::call<int>(0xE28E54788CE8F12D, player); }
inline void SET_PLAYER_WANTED_LEVEL(Player player, int stars, bool notInMissions) { detail::call<void>(0x39FF19C64EF7DA5B, player, stars, notInMissions); }
inline void SET_PLAYER_WANTED_LEVEL_NOW(Player player, bool notInMissions) { detail::call<void>(0xE0A7D1E497FFCD6F, player, notInMissions); }
inline void CLEAR_PLAYER_WANTED_LEVEL(Player player) { detail::call<void>(0xB302540597885499, player); }
inline void SET_POLICE_IGNORE_PLAYER(Player player, bool ignore) { detail::call<void>(0x32C62AA929C2DA6A, player, ignore); }
inline void RESET_PLAYER_STAMINA(Player player) { detail::call<void>(0xA6F312FCCE9C1DFE, player); }

// People
inline bool IS_PED_IN_ANY_VEHICLE(Ped ped, bool countGettingIn) { return detail::call<bool>(0x997ABD671D25CA0B, ped, countGettingIn); }
inline Vehicle GET_VEHICLE_PED_IS_IN(Ped ped, bool lastOne) { return detail::call<Vehicle>(0x9A9112A0FE9A4713, ped, lastOne); }
inline Vehicle GET_VEHICLE_PED_IS_TRYING_TO_ENTER(Ped ped) { return detail::call<Vehicle>(0x814FA8BE5449445D, ped); }
inline Ped GET_PED_IN_VEHICLE_SEAT(Vehicle vehicle, int seat) { return detail::call<Ped>(0xBB40DD2270B65366, vehicle, seat, false); }
inline void SET_PED_INTO_VEHICLE(Ped ped, Vehicle vehicle, int seat) { detail::call<void>(0xF75B0D629E1C063D, ped, vehicle, seat); }
inline void SET_PED_CONFIG_FLAG(Ped ped, int flag, bool on) { detail::call<void>(0x1913FE4CBF41C463, ped, flag, on); }
inline void SET_PED_HELMET(Ped ped, bool allowed) { detail::call<void>(0x560A43136EB58105, ped, allowed); }
inline bool IS_PED_WEARING_HELMET(Ped ped) { return detail::call<bool>(0xF33BDFE19B309B19, ped); }
inline void REMOVE_PED_HELMET(Ped ped, bool atOnce) { detail::call<void>(0xA7B2458D0AD6DED8, ped, atOnce); }
inline void SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(Ped ped, int when) { detail::call<void>(0x7A6535691B477C48, ped, when); }

inline void SET_PED_RESET_FLAG(Ped ped, int flag, bool on) { detail::call<void>(0xC1E8A365BF3B29F2, ped, flag, on); } // for one frame
inline bool GET_IS_TASK_ACTIVE(Ped ped, int task) { return detail::call<bool>(0xB0760331C7AA4155, ped, task); }
inline void DISABLE_PED_PAIN_AUDIO(Ped ped, bool disable) { detail::call<void>(0xA9A41C1E940FB0E8, ped, disable); }
inline bool GET_PED_CONFIG_FLAG(Ped ped, int flag) { return detail::call<bool>(0x7EE53118C892B513, ped, flag, true); }
inline bool SET_PED_TO_RAGDOLL(Ped ped, int least, int most, int kind) { return detail::call<bool>(0xAE99FB955581844A, ped, least, most, kind, false, false, false); }
inline void SET_PED_CAN_RAGDOLL(Ped ped, bool can) { detail::call<void>(0xB128377056A54E2A, ped, can); }
inline bool IS_PED_CLIMBING(Ped ped) { return detail::call<bool>(0x53E8CB4F48BFE623, ped); }
inline bool IS_PED_VAULTING(Ped ped) { return detail::call<bool>(0x117C70D1F5730B5E, ped); }
inline int GET_PED_PARACHUTE_STATE(Ped ped) { return detail::call<int>(0x79CFD9827CC979B6, ped); }
inline bool IS_PED_IN_PARACHUTE_FREE_FALL(Ped ped) { return detail::call<bool>(0x7DCE8BDA0F1C1200, ped); }
inline bool IS_PED_SPRINTING(Ped ped) { return detail::call<bool>(0x57E457CD2C0FC168, ped); }
inline void SET_PED_MOVE_RATE_OVERRIDE(Ped ped, float rate) { detail::call<void>(0x085BF80FA50A39D1, ped, rate); } // for one frame
inline bool IS_PED_RAGDOLL(Ped ped) { return detail::call<bool>(0x47E4E977581C5B55, ped); }
inline bool IS_PED_SWIMMING(Ped ped) { return detail::call<bool>(0x9DE327631295B4C2, ped); }
inline void CLEAR_PED_TASKS_IMMEDIATELY(Ped ped) { detail::call<void>(0xAAA34F8A7CB32098, ped); }

// Animations, which come in named sets
inline void REQUEST_ANIM_DICT(const char *set) { detail::call<void>(0xD3BD40951412FEF6, set); }
inline bool HAS_ANIM_DICT_LOADED(const char *set) { return detail::call<bool>(0xD031A9162D01088C, set); }
inline bool IS_ENTITY_PLAYING_ANIM(Entity entity, const char *set, const char *name) { return detail::call<bool>(0x1F0B79228E461EC9, entity, set, name, 3); }
inline void TASK_PLAY_ANIM(Ped ped, const char *set, const char *name, int flags)
{
	constexpr float kBlend = 8.0f, kNormalRate = 1.0f;
	constexpr int kNoTimeLimit = -1;
	detail::call<void>(0xEA47FE3719165B94, ped, set, name, kBlend, -kBlend, kNoTimeLimit, flags, kNormalRate, false, false, false);
}
inline void STOP_ANIM_TASK(Ped ped, const char *set, const char *name) { detail::call<void>(0x97FF36A1D40EA00A, ped, set, name, -8.0f); }

// Weapons
inline Hash GET_SELECTED_PED_WEAPON(Ped ped) { return detail::call<Hash>(0x0A6DB4965674D243, ped); }
inline void SET_CURRENT_PED_WEAPON(Ped ped, Hash weapon, bool atOnce) { detail::call<void>(0xADF692B254977C0C, ped, weapon, atOnce); }
inline Entity GET_CURRENT_PED_WEAPON_ENTITY_INDEX(Ped ped) { return detail::call<Entity>(0x3B390A939AF0B5FC, ped, false); }
inline bool IS_PED_SHOOTING(Ped ped) { return detail::call<bool>(0x34616828CD07F1A1, ped); }
inline bool IS_WEAPON_VALID(Hash weapon) { return detail::call<bool>(0x937C71165CF334B3, weapon); }
inline bool HAS_PED_GOT_WEAPON(Ped ped, Hash weapon) { return detail::call<bool>(0x8DECB02F88F428BC, ped, weapon, false); }
inline void GIVE_WEAPON_TO_PED(Ped ped, Hash weapon, int ammo, bool hidden, bool inHand) { detail::call<void>(0xBF0FD6E56C964FCB, ped, weapon, ammo, hidden, inHand); }
inline void REMOVE_WEAPON_FROM_PED(Ped ped, Hash weapon) { detail::call<void>(0x4899CB088EDF59B8, ped, weapon); }
// Fires what the weapon does, seen and heard, at its normal speed.
inline void SHOOT_SINGLE_BULLET_BETWEEN_COORDS(const Vector3 &from, const Vector3 &to, int damage, Hash weapon, Ped owner)
{
	constexpr float kNormalSpeed = -1.0f;
	detail::call<void>(0x867654CBC7606F2C, from.x, from.y, from.z, to.x, to.y, to.z, damage, true, weapon, owner, true, false, kNormalSpeed);
}

// Anything in the world
inline bool DOES_ENTITY_EXIST(Entity entity) { return detail::call<bool>(0x7239B21A38F536BA, entity); }
inline bool IS_ENTITY_IN_AIR(Entity entity) { return detail::call<bool>(0x886E37EC497200B6, entity); }
inline bool IS_ENTITY_IN_WATER(Entity entity) { return detail::call<bool>(0xCFB0A0D8EDD145A3, entity); }
inline bool HAS_ENTITY_COLLIDED_WITH_ANYTHING(Entity entity) { return detail::call<bool>(0x8BAD02F0368D9E14, entity); }
inline bool IS_ENTITY_TOUCHING_ENTITY(Entity entity, Entity other) { return detail::call<bool>(0x17FFC1B2BA35A494, entity, other); }
inline bool IS_ENTITY_A_VEHICLE(Entity entity) { return detail::call<bool>(0x6AC7003FA6E5575E, entity); }
inline bool IS_ENTITY_A_PED(Entity entity) { return detail::call<bool>(0x524AC5ECEA15343E, entity); }
inline bool IS_ENTITY_DEAD(Entity entity) { return detail::call<bool>(0x5F9532F3B5CC2551, entity, false); }
inline int GET_ENTITY_BONE_INDEX_BY_NAME(Entity entity, const char *name) { return detail::call<int>(0xFB71170B7E76ACBA, entity, name); }
inline Vector3 GET_WORLD_POSITION_OF_ENTITY_BONE(Entity entity, int bone) { return detail::call<Vector3>(0x44A8FCB8ED227738, entity, bone); }
inline Hash GET_ENTITY_MODEL(Entity entity) { return detail::call<Hash>(0x9F47B058362C84B5, entity); }
inline Vector3 GET_ENTITY_COORDS(Entity entity, bool alive) { return detail::call<Vector3>(0x3FEF770D40960D5A, entity, alive); }
inline float GET_ENTITY_HEADING(Entity entity) { return detail::call<float>(0xE83D4F9BA2A38914, entity); }
inline void SET_ENTITY_HEADING(Entity entity, float heading) { detail::call<void>(0x8E2530AA8ADA980E, entity, heading); }
inline Vector3 GET_ENTITY_FORWARD_VECTOR(Entity entity) { return detail::call<Vector3>(0x0A794A5A57F8DF91, entity); }
inline Vector3 GET_ENTITY_VELOCITY(Entity entity) { return detail::call<Vector3>(0x4805D2B1D8CF94A9, entity); }
inline void SET_ENTITY_VELOCITY(Entity entity, float x, float y, float z) { detail::call<void>(0x1C99BB7B6E96D16F, entity, x, y, z); }
inline void FREEZE_ENTITY_POSITION(Entity entity, bool frozen) { detail::call<void>(0x428CA6DBD1094446, entity, frozen); }
inline void SET_ENTITY_COLLISION(Entity entity, bool on) { detail::call<void>(0x1A9205C1B9EE827F, entity, on, false); }
inline void ACTIVATE_PHYSICS(Entity entity) { detail::call<void>(0x710311ADF0E20730, entity); }
inline Vector3 GET_ENTITY_ROTATION_VELOCITY(Entity entity) { return detail::call<Vector3>(0x213B91045D09B983, entity); }
inline void SET_ENTITY_ANGULAR_VELOCITY(Entity entity, float x, float y, float z) { detail::call<void>(0x8339643499D1222E, entity, x, y, z); }
inline Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity entity, float x, float y, float z) { return detail::call<Vector3>(0x1899F328B0E12848, entity, x, y, z); }
inline Vector3 GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(Entity entity, float x, float y, float z) { return detail::call<Vector3>(0x2274BC1C4885E333, entity, x, y, z); }
inline void SET_ENTITY_INVINCIBLE(Entity entity, bool on) { detail::call<void>(0x3882114BDE571AD4, entity, on); }
inline void SET_ENTITY_PROOFS(Entity entity, bool bullets, bool fire, bool explosions, bool collisions, bool melee, bool steam, bool unknown, bool drowning)
{
	detail::call<void>(0xFAEE099C6F890BB8, entity, bullets, fire, explosions, collisions, melee, steam, unknown, drowning);
}

// Models
inline bool IS_MODEL_IN_CDIMAGE(Hash model) { return detail::call<bool>(0x35B9E0803292B641, model); }
inline bool IS_MODEL_A_VEHICLE(Hash model) { return detail::call<bool>(0x19AAC8F07BFEC53E, model); }
inline void REQUEST_MODEL(Hash model) { detail::call<void>(0x963D27A58DF860AC, model); }
inline bool HAS_MODEL_LOADED(Hash model) { return detail::call<bool>(0x98A4EB5D89A0C952, model); }
inline void SET_MODEL_AS_NO_LONGER_NEEDED(Hash model) { detail::call<void>(0xE532F5D78798DAAB, model); }
inline void GET_MODEL_DIMENSIONS(Hash model, Vector3 *low, Vector3 *high) { detail::call<void>(0x03E8D3D5F549087A, model, low, high); }

// Vehicles
inline Vehicle CREATE_VEHICLE(Hash model, float x, float y, float z, float heading) { return detail::call<Vehicle>(0xAF35D0D2583051B0, model, x, y, z, heading, false, false, false); }
inline void SET_VEHICLE_AS_NO_LONGER_NEEDED(Vehicle *vehicle) { detail::call<void>(0x629BFA74418D6239, vehicle); }
inline void DELETE_VEHICLE(Vehicle *vehicle) { detail::call<void>(0xEA386986E786A54F, vehicle); }
inline bool SET_VEHICLE_ON_GROUND_PROPERLY(Vehicle vehicle) { return detail::call<bool>(0x49733E92263139D1, vehicle, 5.0f); }
inline void SET_VEHICLE_ENGINE_ON(Vehicle vehicle, bool on, bool atOnce, bool noAutoStart) { detail::call<void>(0x2497C4717C8B881E, vehicle, on, atOnce, noAutoStart); }
inline void SET_VEHICLE_DIRT_LEVEL(Vehicle vehicle, float dirt) { detail::call<void>(0x79D3B596FE44EE8B, vehicle, dirt); }
inline void SET_VEHICLE_TYRES_CAN_BURST(Vehicle vehicle, bool can) { detail::call<void>(0xEB9DC3C7D8596C46, vehicle, can); }
inline void SET_VEHICLE_WHEELS_CAN_BREAK(Vehicle vehicle, bool can) { detail::call<void>(0x29B18B4FD460CA8F, vehicle, can); }
inline void SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(Vehicle vehicle, bool can) { detail::call<void>(0x4C7028F78FFD3681, vehicle, can); }
inline void SET_VEHICLE_DAMAGE(Vehicle vehicle, float x, float y, float z, float damage, float radius, bool focused) { detail::call<void>(0xA1DD317EA8FD4F29, vehicle, x, y, z, damage, radius, focused); }
inline void SMASH_VEHICLE_WINDOW(Vehicle vehicle, int window) { detail::call<void>(0x9E5B5E4D2CCD2259, vehicle, window); }
inline float GET_VEHICLE_BODY_HEALTH(Vehicle vehicle) { return detail::call<float>(0xF271147EB7B40F12, vehicle); }
inline void SET_VEHICLE_BODY_HEALTH(Vehicle vehicle, float health) { detail::call<void>(0xB77D05AC8C78AADB, vehicle, health); }
inline float GET_VEHICLE_ENGINE_HEALTH(Vehicle vehicle) { return detail::call<float>(0xC45D23BAF168AAB8, vehicle); }
inline void SET_VEHICLE_ENGINE_HEALTH(Vehicle vehicle, float health) { detail::call<void>(0x45F6D8EEF34ABEF1, vehicle, health); }
inline void SET_VEHICLE_UNDRIVEABLE(Vehicle vehicle, bool on) { detail::call<void>(0x8ABA6AF54B942B95, vehicle, on); }
inline void EXPLODE_VEHICLE(Vehicle vehicle, bool heard, bool unseen) { detail::call<void>(0xBA71116ADF5B514C, vehicle, heard, unseen); }
inline float GET_VEHICLE_MODEL_ESTIMATED_MAX_SPEED(Hash model) { return detail::call<float>(0xF417C2502FFFED43, model); }
inline int GET_VEHICLE_CLASS_FROM_NAME(Hash model) { return detail::call<int>(0xDEDF1C8BD47C2200, model); }
inline const char *GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(Hash model) { return detail::call<const char *>(0xB215AAC32D25D019, model); }
inline bool IS_THIS_MODEL_A_CAR(Hash model) { return detail::call<bool>(0x7F6DB52EEFC96DF8, model); }
inline bool IS_THIS_MODEL_A_BIKE(Hash model) { return detail::call<bool>(0xB50C0B0CEDC6CE84, model); }
inline bool IS_THIS_MODEL_A_QUADBIKE(Hash model) { return detail::call<bool>(0x39DAC362EE65FA28, model); }
inline bool IS_THIS_MODEL_A_TRAIN(Hash model) { return detail::call<bool>(0xAB935175B22E822B, model); }

// Finding what is in the way of a straight line
inline int START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(float x1, float y1, float z1, float x2, float y2, float z2, int kinds, Entity ignored, int options)
{
	return detail::call<int>(0x377906D8A31E5586, x1, y1, z1, x2, y2, z2, kinds, ignored, options);
}
inline int GET_SHAPE_TEST_RESULT_INCLUDING_MATERIAL(int test, int *hit, Vector3 *where, Vector3 *facing, Hash *material, Entity *entity)
{
	return detail::call<int>(0x65287525D951F6BE, test, hit, where, facing, material, entity);
}

// Shapes, lights and particles in the world
// The triangle is only seen from the side that (b - a) x (c - a) points to.
inline void DRAW_POLY(const Vector3 &a, const Vector3 &b, const Vector3 &c, int red, int green, int blue, int alpha)
{
	detail::call<void>(0xAC26716048436851, a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z, red, green, blue, alpha);
}
inline void DRAW_LIGHT_WITH_RANGE(float x, float y, float z, int r, int g, int b, float range, float brightness) { detail::call<void>(0xF2A1B2771A01DBD4, x, y, z, r, g, b, range, brightness); }
inline void REQUEST_NAMED_PTFX_ASSET(const char *asset) { detail::call<void>(0xB80D8756B4668AB6, asset); }
inline bool HAS_NAMED_PTFX_ASSET_LOADED(const char *asset) { return detail::call<bool>(0x8702416E512EC454, asset); }
inline void USE_PARTICLE_FX_ASSET(const char *asset) { detail::call<void>(0x6C38AF3693A69A91, asset); }
inline void START_PARTICLE_FX_NON_LOOPED_AT_COORD(const char *effect, float x, float y, float z, float scale)
{
	detail::call<void>(0x25129531F77B9ED3, effect, x, y, z, 0.0f, 0.0f, 0.0f, scale, false, false, false);
}

inline int START_SCRIPT_FIRE(float x, float y, float z, int spreadsTo, bool gas) { return detail::call<int>(0x6B83617E04503888, x, y, z, spreadsTo, gas); }
inline int START_ENTITY_FIRE(Entity entity) { return detail::call<int>(0xF6A9D9708F6F23DF, entity); }
inline void REMOVE_SCRIPT_FIRE(int fire) { detail::call<void>(0x7FF548385680673F, fire); }

// Controls and camera
inline void DISABLE_CONTROL_ACTION(int group, int control, bool disable) { detail::call<void>(0xFE99B66D079CF6BC, group, control, disable); }
inline void DISABLE_ALL_CONTROL_ACTIONS(int group) { detail::call<void>(0x5F4B6931816E599B, group); } // for one frame
inline bool IS_DISABLED_CONTROL_PRESSED(int group, int control) { return detail::call<bool>(0xE2587F8CBBD87B1D, group, control); }
inline bool IS_DISABLED_CONTROL_JUST_PRESSED(int group, int control) { return detail::call<bool>(0x91AEF906BCA88877, group, control); }
inline bool IS_USING_KEYBOARD_AND_MOUSE() { return detail::call<bool>(0xA571D46727E2B718, 0); }
inline float GET_DISABLED_CONTROL_NORMAL(int group, int control) { return detail::call<float>(0x11E65974A982637C, group, control); }
inline void SET_CONTROL_VALUE_NEXT_FRAME(int group, int control, float value) { detail::call<void>(0xE8A25867FBA3B05E, group, control, value); }
// In degrees: x is up and down, z is around
inline Vector3 GET_FINAL_RENDERED_CAM_ROT() { return detail::call<Vector3>(0x5B4E4C817FCC2DFB, 2); }
inline Vector3 GET_FINAL_RENDERED_CAM_COORD() { return detail::call<Vector3>(0xA200EB1EE790F448); }
inline void SET_CAM_VIEW_MODE_FOR_CONTEXT(int situation, int view) { detail::call<void>(0x2A2173E46DAECD12, situation, view); }

// A camera of our own. `lens` is how much it sees from top to bottom, in degrees.
inline int CREATE_CAM_WITH_PARAMS(const Vector3 &place, float lens)
{
	constexpr int kUsualOrder = 2; // of turning
	return detail::call<int>(0xB51194800B257161, "DEFAULT_SCRIPTED_CAMERA", place.x, place.y, place.z, 0.0f, 0.0f, 0.0f, lens, true, kUsualOrder);
}
inline void POINT_CAM_AT_COORD(int camera, const Vector3 &at) { detail::call<void>(0xF75497BB865F0803, camera, at.x, at.y, at.z); }
inline void DESTROY_CAM(int camera) { detail::call<void>(0x865908C81A2C22E9, camera, false); }
inline void RENDER_SCRIPT_CAMS(bool on) { detail::call<void>(0x07E5B515DB0636FC, on, false, 0, true, false, 0); }

// Radio and sound
inline const char *GET_PLAYER_RADIO_STATION_NAME() { return detail::call<const char *>(0xF6D733C32076AD03); }
inline int GET_NUM_UNLOCKED_RADIO_STATIONS() { return detail::call<int>(0xF1620ECB50E01DE7); }
inline const char *GET_RADIO_STATION_NAME(int index) { return detail::call<const char *>(0xB28ECA15046CA8B9, index); }
inline void SET_VEH_RADIO_STATION(Vehicle vehicle, const char *station) { detail::call<void>(0x1B9C0099CB942AC6, vehicle, station); }
inline void SET_RADIO_TO_STATION_NAME(const char *station) { detail::call<void>(0xC69EDA28699D5107, station); }
// Both are needed for the radio to play outside vehicles.
inline void SET_MOBILE_RADIO_ENABLED_DURING_GAMEPLAY(bool on) { detail::call<void>(0x1098355A16064BB3, on); }
inline void SET_MOBILE_PHONE_RADIO_STATE(bool on) { detail::call<void>(0xBF286C554784F3DF, on); }
inline bool IS_CUTSCENE_PLAYING() { return detail::call<bool>(0xD3C2E180A40F031E); }
inline bool IS_RADIO_RETUNING() { return detail::call<bool>(0xA151A7394A214E65); }
inline bool DOES_PLAYER_VEH_HAVE_RADIO() { return detail::call<bool>(0x109697E2FFBAC8A1); }
inline void PLAY_SOUND_FRONTEND(int id, const char *name, const char *set) { detail::call<void>(0x67C540AA08E4A6F5, id, name, set, true); }

// Time and weather
inline float GET_FRAME_TIME() { return detail::call<float>(0x15C40837039FFAF7); }
inline int GET_CLOCK_HOURS() { return detail::call<int>(0x25223CA6B4D20B7F); }
inline int GET_CLOCK_MINUTES() { return detail::call<int>(0x13D2B8ADD79640F2); }
inline int GET_CLOCK_SECONDS() { return detail::call<int>(0x494E97C2EF27C470); }
inline void SET_CLOCK_TIME(int hours, int minutes, int seconds) { detail::call<void>(0x47C3B5848C3E45D8, hours, minutes, seconds); }
inline void ADD_TO_CLOCK_TIME(int hours, int minutes, int seconds) { detail::call<void>(0xD716F30D8C8980E2, hours, minutes, seconds); }
inline void PAUSE_CLOCK(bool paused) { detail::call<void>(0x4055E40BD2DBEC1D, paused); }
inline void SET_WEATHER_TYPE_NOW_PERSIST(const char *type) { detail::call<void>(0xED712CA327900C8A, type); }
inline void CLEAR_WEATHER_TYPE_PERSIST() { detail::call<void>(0xCCC39339BEF76CF5); }
inline void SET_OVERRIDE_WEATHER(const char *type) { detail::call<void>(0xA43D5C6FE51ADBEF, type); }
inline void CLEAR_OVERRIDE_WEATHER() { detail::call<void>(0x338D2E3477711050); }

// Text and drawing
inline bool DOES_TEXT_LABEL_EXIST(const char *label) { return detail::call<bool>(0xAC09CA973C564252, label); }
// The text for a label, in the player's language. Once misnamed in the community's lists.
inline const char *GET_FILENAME_FOR_AUDIO_CONVERSATION(const char *label) { return detail::call<const char *>(0x7B5280EBA9840C72, label); }
inline void HIDE_HUD_AND_RADAR_THIS_FRAME() { detail::call<void>(0x719FF505F097FD20); }
inline void DRAW_RECT(float x, float y, float width, float height, int r, int g, int b, int alpha) { detail::call<void>(0x3A618A217E5154F0, x, y, width, height, r, g, b, alpha, false); }
inline void SET_TEXT_FONT(int font) { detail::call<void>(0x66E0276CC5F6B9DA, font); }
inline void SET_TEXT_SCALE(float unused, float scale) { detail::call<void>(0x07C837F9A01C34C9, unused, scale); }
inline void SET_TEXT_COLOUR(int r, int g, int b, int alpha) { detail::call<void>(0xBE6B23FFA53FB442, r, g, b, alpha); }
inline void SET_TEXT_CENTRE(bool on) { detail::call<void>(0xC02F4DBFB51D988B, on); }
inline void SET_TEXT_RIGHT_JUSTIFY(bool on) { detail::call<void>(0x6B3C4650BC8BEE47, on); }
inline void SET_TEXT_WRAP(float left, float right) { detail::call<void>(0x63145D9C883A1A70, left, right); }
inline void SET_TEXT_DROPSHADOW(int distance, int r, int g, int b, int alpha) { detail::call<void>(0x465C84BC39F1C351, distance, r, g, b, alpha); }
inline void SET_TEXT_EDGE(int width, int r, int g, int b, int alpha) { detail::call<void>(0x441603240D202FA6, width, r, g, b, alpha); }
inline float GET_RENDERED_CHARACTER_HEIGHT(float scale, int font) { return detail::call<float>(0xDB88A37483346780, scale, font); }
inline void BEGIN_TEXT_COMMAND_DISPLAY_TEXT(const char *format) { detail::call<void>(0x25FBB336DF1804CB, format); }
inline void ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(const char *text) { detail::call<void>(0x6C188BE134E074AA, text); }
inline void END_TEXT_COMMAND_DISPLAY_TEXT(float left, float top) { detail::call<void>(0xCD015E5BB0D96A57, left, top, 0); }

} // namespace native
