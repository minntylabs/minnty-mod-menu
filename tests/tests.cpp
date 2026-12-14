#include "check.h"
#include "controller_tests.h"
#include "fake_game.h"
#include "laser/laser_synth.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

using namespace fake;

namespace {

int failures = 0;

// Goes down the page that is showing until `times` rows further on.
void down(int times)
{
	for (int i = 0; i < times; i++) press(VK_NUMPAD2);
}

void choose(int row) // from a page just opened
{
	down(row);
	press(VK_NUMPAD5);
	frames(1);
}

void open_at(int mainRow)
{
	press(VK_F9);
	press(VK_F4);
	choose(mainRow);
}

// Saves what is on the screen, for tests/preview.py.
void save_drawing(const char *name)
{
	std::ofstream out(std::string(name) + ".txt");
	for (const std::string &line : drawing) out << line << "\n";
}

float speed(const Vec &v)
{
	return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

void test_opening_and_closing()
{
	frames(1);
	CHECK(screen.empty());
	press(VK_F9);
	CHECK(screen.empty());
	press(VK_NUMPAD2); // ignored while closed
	press(VK_F4);
	CHECK(shows("MINNTY MOD MENU"));
	save_drawing("main");
	press(VK_F4); // only opens
	CHECK(shows("MINNTY MOD MENU"));
	press(VK_BACK); // does nothing here
	CHECK(shows("MINNTY MOD MENU"));
	choose(1);
	CHECK(shows("PLAYER") && shows("NEVER WANTED"));
	save_drawing("player");
	press(VK_BACK);
	CHECK(shows("MINNTY MOD MENU") && shows("PRESET RIDES"));
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("NEVER WANTED")); // the selection was remembered
	press(VK_F9);
	CHECK(!shows("PLAYER"));
}

void test_player_and_police()
{
	frames(1);
	CHECK(calls[0x239528EACDC3E7DE].size() == 1 && (calls[0x239528EACDC3E7DE][0][1] & 1));
	world.stars = 3;
	frames(5);
	CHECK(world.stars == 3); // never wanted starts off
	open_at(1);
	choose(2);
	CHECK(world.stars == 2 && shows("wanted level: 2"));
	press(VK_NUMPAD8);
	press(VK_NUMPAD5); // never wanted
	frames(2);
	CHECK(world.stars == 0);
	world.stars = 5;
	frames(2);
	CHECK(world.stars == 0);
	press(VK_NUMPAD5);
	world.stars = 1;
	frames(2);
	CHECK(world.stars == 1);
	press(VK_NUMPAD2);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(world.stars == 0);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(world.stars == 0 && shows("the police aren't after you"));
	press(VK_NUMPAD8);
	press(VK_NUMPAD8);
	press(VK_NUMPAD5); // invincible off
	frames(1);
	CHECK(calls[0x239528EACDC3E7DE].empty()); // undone once, then left alone
	press(VK_NUMPAD5);
}

void test_weapons()
{
	CHECK(world.weapons.size() > 90);
	world.weapons.clear();
	Sleep(2100);
	frames(1);
	CHECK(world.weapons.size() > 90);
	CHECK(!world.weapons.count(0xA2719263)); // bare hands
}

void test_spawning()
{
	open_at(3);
	CHECK(shows("START IN DRIVER'S SEAT"));
	save_drawing("vehicle");
	choose(0);
	CHECK(shows("COMPACTS") && !shows("TRAINS"));
	save_drawing("types");
	press(VK_NUMPAD5);
	frames(1);
	save_drawing("list");
	world.modelsLoad = false;
	press(VK_NUMPAD5);
	frames(3);
	CHECK(world.cars.empty() && !calls[0x963D27A58DF860AC].empty());
	world.modelsLoad = true;
	frames(1);
	CHECK(world.cars.size() == 1 && world.inVehicle == 100);
	press(VK_NUMPAD5); // another, while in the first
	frames(1);
	CHECK(world.cars.size() == 2 && world.inVehicle == 101);
	CHECK(world.cars[101].position.y >= 5);
	press(VK_BACK);
	press(VK_BACK);
	CHECK(shows("VEHICLE"));
	press(VK_NUMPAD2);
	press(VK_NUMPAD5); // start in driver's seat off
	press(VK_NUMPAD8);
	press(VK_NUMPAD5);
	frames(1);
	press(VK_NUMPAD5);
	frames(1);
	press(VK_NUMPAD5);
	frames(2);
	CHECK(world.cars.size() == 3 && world.inVehicle == 101);
	press(VK_F9);
}

void test_left_and_right()
{
	press(VK_F9);
	press(VK_F4);
	press(VK_NUMPAD4); // does nothing in the main menu
	CHECK(shows("MINNTY MOD MENU"));
	for (int i = 0; i < 3; i++) press(VK_NUMPAD2);
	press(VK_NUMPAD6);
	CHECK(shows("START IN DRIVER'S SEAT"));
	press(VK_NUMPAD6);
	CHECK(shows("COMPACTS"));
	press(VK_NUMPAD4);
	press(VK_NUMPAD4);
	CHECK(shows("MINNTY MOD MENU"));
	press(VK_F9);
}

// Vehicles made by the menu. The player can also be in that list, once moved.
std::vector<Car> spawned()
{
	std::vector<Car> found;
	for (const auto &each : world.cars)
		if (each.first != kPlayerPed) found.push_back(each.second);
	return found;
}

void test_preview()
{
	world.cars.clear();
	world.inVehicle = 0;
	open_at(3);
	choose(0);
	press(VK_NUMPAD9); // nothing to preview here
	CHECK(shows("COMPACTS") && !shows("SPAWN IT"));
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("PREVIEW: START + A, or number pad 9"));
	world.modelsLoad = false;
	press(VK_NUMPAD9);
	frames(1);
	CHECK(shows("SPAWN IT") && spawned().empty() && !world.ownCamera);
	world.modelsLoad = true;
	frames(2);
	CHECK(spawned().size() == 1 && world.ownCamera && world.frozen[kPlayerPed]);
	CHECK(spawned().back().position.z > 300);
	CHECK(calls[0xAC26716048436851].size() == 4); // the black wall
	save_drawing("preview");
	press(VK_NUMPAD4);
	frames(1);
	CHECK(spawned().empty() && !world.ownCamera && !world.frozen[kPlayerPed]);
	CHECK(shows("PREVIEW: START + A, or number pad 9"));

	// Closing the whole menu ends it too
	press(VK_NUMPAD9);
	frames(2);
	CHECK(world.ownCamera);
	press(VK_F9);
	frames(1);
	CHECK(spawned().empty() && !world.ownCamera && !world.frozen[kPlayerPed]);

	// Spawning from it, on the ground. Then a cutscene takes the screen back.
	open_at(3);
	choose(0);
	press(VK_NUMPAD5);
	frames(1);
	press(VK_NUMPAD9);
	frames(2);
	press(VK_NUMPAD6);
	frames(2);
	CHECK(spawned().size() == 1 && spawned().back().position.z < 10 && !world.ownCamera);
	press(VK_NUMPAD9);
	frames(2);
	CHECK(world.ownCamera);
	world.cutscene = true;
	frames(2);
	CHECK(!world.ownCamera && spawned().size() == 1);
	world.cutscene = false;
	press(VK_F9);
	world.cars.clear();
	world.inVehicle = 0;
}

void test_all_cheats()
{
	constexpr UINT64 kInvincible = 0x239528EACDC3E7DE;
	press(VK_F9);
	press(VK_F4);
	press(VK_NUMPAD8); // around to the last
	press(VK_NUMPAD5);
	CHECK(shows("ALL CHEATS") && shows("OFF"));
	CHECK(calls[kInvincible].size() == 1 && !(calls[kInvincible][0][1] & 1)); // undone
	save_drawing("main");
	world.weapons.clear();
	Sleep(2100);
	frames(2);
	CHECK(world.weapons.empty() && calls[kInvincible].empty());
	press(VK_NUMPAD5);
	frames(1);
	CHECK(calls[kInvincible].size() == 1 && (calls[kInvincible][0][1] & 1));
	CHECK(world.weapons.size() > 90);
	press(VK_F9);
}

void test_vehicle_protection()
{
	world.inVehicle = 101;
	frames(1);
	auto &protection = calls[0x3882114BDE571AD4];
	CHECK(protection.size() == 1 && protection[0][0] == 101 && (protection[0][1] & 1));
	world.inVehicle = 0;
	frames(2);
	CHECK(calls[0x3882114BDE571AD4].size() == 1 && !(calls[0x3882114BDE571AD4][0][1] & 1));
}

void drive_at(float speed)
{
	world.cars.clear();
	world.cars[7] = {1, {}, {0, speed, 0}};
	world.inVehicle = 7;
	frames(2);
}

void test_jump_and_steering()
{
	drive_at(40);
	world.jumpButton = true;
	frames(1);
	world.jumpButton = false;
	world.airborne = true;
	Vec v = world.cars[7].velocity;
	CHECK(std::fabs(v.y - 60) < 0.1f);
	CHECK(std::fabs(std::atan2(v.z, v.y) * 57.2958f - 30) < 0.5f);
	world.steering = 1;
	frames(60);
	Vec turned = world.cars[7].velocity;
	CHECK(turned.x > 10); // to the right
	CHECK(std::fabs(speed(turned) - speed(v)) < 0.5f);
	world.steering = 0;
	world.airborne = false;
	Sleep(550);
	frames(2);
}

void test_boost()
{
	drive_at(50); // its top speed
	world.boostButton = true;
	frames(330); // five and a half seconds
	world.boostButton = false;
	CHECK(world.cars[7].velocity.y > 90);
}

void test_knocking_aside()
{
	drive_at(30);
	world.cars[8] = {1, {0.5f, 4, 0}, {}};
	frames(2);
	world.cars[8].touching = true;
	frames(1);
	CHECK(speed(world.cars[8].velocity) > 25);
	CHECK(std::fabs(world.cars[7].velocity.y - 27) < 0.1f);
	CHECK(world.cars[8].engine < 1000);
}

void test_extra_chaos()
{
	open_at(3);
	choose(7);
	press(VK_F9);
	Sleep(300); // until the last collision is forgotten
	drive_at(30);
	world.cars[8] = {1, {0.5f, 4, 0}, {}};
	frames(2);
	world.cars[8].touching = true;
	frames(1);
	CHECK(speed(world.cars[8].velocity) > 55);
	CHECK(std::fabs(world.cars[7].velocity.y - 29.4f) < 0.1f);
	open_at(3);
	choose(7); // off again
	press(VK_F9);
}

// Whether every triangle drawn can be seen from the camera
bool triangles_face_camera()
{
	for (const Arguments &each : calls[0xAC26716048436851])
	{
		float p[9];
		for (int i = 0; i < 9; i++) p[i] = as_float(each[i]);
		const Vec u = {p[3] - p[0], p[4] - p[1], p[5] - p[2]}, v = {p[6] - p[0], p[7] - p[1], p[8] - p[2]};
		const Vec facing = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
		if (facing.x * (0 - p[0]) + facing.y * (-6 - p[1]) + facing.z * (2 - p[2]) <= 0) return false;
	}
	return true;
}

void test_laser()
{
	auto triangles = [] { return calls[0xAC26716048436851].size(); };
	auto explosions = [] { return calls[0xBA71116ADF5B514C].size(); };
	drive_at(10);
	world.cars[8] = {1, {0, 40, 0}, {}};
	world.inLaser = 8;
	world.laserButton = true;
	frames(1);
	CHECK(triangles() == 0 && !world.cars[8].dead); // may be a tap, for the headlights
	Sleep(250);
	frames(1);
	CHECK(world.cars[8].dead && explosions() == 1); // once, though both beams meet it
	CHECK(triangles() > 100 && triangles() < 1000 && triangles_face_camera());
	frames(5);
	CHECK(explosions() == 0 && triangles() > 0); // a wreck is left alone
	world.inLaser = 0;
	frames(1);
	CHECK(triangles() > 100 && triangles() < 1000 && triangles_face_camera());
	world.laserButton = false;
	frames(1);
	CHECK(triangles() == 0);
}

// Where the last straight line tested went to
Vec last_line_end()
{
	const Arguments &line = calls[0x377906D8A31E5586].back();
	return {as_float(line[3]), as_float(line[4]), as_float(line[5])};
}

// Lets go of the button, then holds it for long enough to fire
void fire_again()
{
	world.laserButton = false;
	frames(1);
	world.laserButton = true;
	frames(1);
	Sleep(250);
	frames(1);
}

void test_laser_aim_and_fires()
{
	drive_at(10);
	world.laserButton = true;
	world.cars[8] = {1, {30, 40, 0}, {}}; // too far to the side
	frames(1);
	Sleep(250);
	frames(1);
	CHECK(std::fabs(last_line_end().x - 0.7f) < 0.01f); // straight ahead

	world.cars[9] = {1, {10, 80, -3}, {}};
	world.cars[10] = {1, {-6, 40, 0}, {}}; // nearer
	frames(1);
	CHECK(std::fabs(last_line_end().x - 0.7f) < 0.01f); // it was aimed when fired
	world.inLaser = 10;
	fire_again();
	CHECK(last_line_end().x < -10 && world.cars[10].dead);
	Sleep(250);
	world.cars[10].position.x = 20;
	frames(1);
	CHECK(last_line_end().x < -10); // neither follows it nor moves on to another
	world.inLaser = 9;
	fire_again();
	CHECK(last_line_end().x > 10 && last_line_end().z < -3 && world.cars[9].dead);

	world.cars.erase(9);
	world.cars.erase(10);
	world.inLaser = 0;
	world.materialInLaser = 0x46CA81E8; // concrete
	frames(2);
	CHECK(world.fires == 0);
	world.materialInLaser = 0x8DD4EBB9; // a tree
	frames(5);
	CHECK(world.fires == 1);
	world.materialInLaser = 0;
	world.laserButton = false;
	frames(1);
}

void test_laser_colour()
{
	auto light = [] {
		const Arguments &last = calls[0xF2A1B2771A01DBD4].back();
		return std::vector<UINT64>{last[3], last[4], last[5]};
	};
	open_at(3);
	down(9);
	CHECK(shows("LASER COLOUR") && shows("< ORANGE >"));
	press(VK_NUMPAD4);
	CHECK(shows("< WHITE >"));
	for (int i = 0; i < 5; i++) press(VK_NUMPAD6);
	CHECK(shows("< SKY BLUE >"));
	press(VK_F9);
	drive_at(10);
	world.laserButton = true;
	frames(1);
	Sleep(250);
	frames(1);
	CHECK((light() == std::vector<UINT64>{60, 180, 255}));
	world.laserButton = false;
	frames(1);
}

void test_laser_gun()
{
	constexpr UINT64 kEntityFire = 0xF6A9D9708F6F23DF, kTriangle = 0xAC26716048436851;
	world.cars.clear();
	world.inVehicle = 0;
	world.gun = 0x476BF155;
	world.cars[20] = {1, {0, 20, 0}, {}};
	world.cars[20].person = true;
	world.inLaser = 20;
	frames(1);
	CHECK(calls[kTriangle].empty());
	world.trigger = true;
	frames(1);
	CHECK(calls[kTriangle].empty() && !calls[0xE8A25867FBA3B05E].empty()); // raising it
	world.aiming = true;
	frames(1);
	CHECK(calls[kTriangle].size() > 100 && calls[kEntityFire].size() == 1);
	frames(3);
	CHECK(calls[kEntityFire].empty());
	CHECK(world.cars[20].velocity.y > 5 && world.cars[20].velocity.z > 2); // away from the player
	world.cars[21] = {1, {0, 30, 0}, {}};
	world.inLaser = 21;
	frames(1);
	CHECK(world.cars[21].dead);
	world.cars[22] = {1, {0, 900, 0}, {}}; // far away
	world.inLaser = 22;
	frames(1);
	CHECK(last_line_end().y > 1000 && world.cars[22].dead);
	CHECK(world.cars[22].velocity.y > 15 && world.cars[22].velocity.z > 3); // thrown back too
	world.cars.clear();
	world.inLaser = 0; // the game's own test misses these
	world.cars[23] = {1, {0, 60, 0}, {}};
	world.cars[24] = {1, {0, 90, 0}, {}}; // behind it
	world.cars[25] = {1, {8, 40, 0}, {}}; // to the side
	frames(1);
	CHECK(world.cars[23].dead && !world.cars[24].dead && !world.cars[25].dead);
	world.cars[26] = {1, {0, 50, 0}, {}};
	world.cars[26].person = true;
	frames(1);
	CHECK(calls[kEntityFire].size() == 1);
	CHECK(calls[kTriangle].size() < 1000);
	world.trigger = world.aiming = false;
	frames(1);
	CHECK(calls[kTriangle].empty());
}

// Thrown away from the player, who is at the origin, and off the ground
bool thrown_away(const Vec &velocity, float expected)
{
	return velocity.y > -0.01f && velocity.z > expected * 0.17f && std::fabs(speed(velocity) - expected) < 0.1f;
}

void test_levitating_gun()
{
	auto shots = [] { return calls[0x867654CBC7606F2C].size(); };
	world.cars.clear();
	world.gun = 0xAF3696A1;
	world.cars[20] = {1, {0, 20, 0}, {}};
	world.cars[20].person = true;
	world.cars[21] = {1, {0, 30, 0}, {0, 5, 0}};
	world.inLaser = 20;
	world.trigger = true; // a quick pull, let go before the gun is up
	frames(1);
	world.trigger = false;
	CHECK(shots() == 0);
	world.aiming = true;
	frames(3);
	CHECK(shots() == 1 && thrown_away(world.cars[20].velocity, 30));
	world.inLaser = 21;
	bool left = false, right = false;
	for (int i = 0; i < 40; i++) // with no wait between them
	{
		world.trigger = true;
		frames(1);
		CHECK(shots() == 1 && thrown_away(world.cars[21].velocity, 45) && !world.cars[21].dead);
		(world.cars[21].velocity.x < 0 ? left : right) = true;
		world.trigger = false;
		frames(1);
		CHECK(shots() == 0);
	}
	CHECK(left && right);
	world.trigger = true;
	frames(1);
	Sleep(250);
	frames(3);
	CHECK(shots() == 1); // again, as it is still held
	world.trigger = false;

	world.cars[7] = {1, {}, {}}; // from a vehicle, with the gun's own shots
	world.inVehicle = 7;
	world.cars[21].velocity = {};
	world.shooting = true;
	frames(2);
	CHECK(shots() == 0 && thrown_away(world.cars[21].velocity, 45));
	world.shooting = false;
	world.inVehicle = 0;

	open_at(2);
	save_drawing("weapon");
	choose(3); // off
	press(VK_F9);
	world.cars[21].velocity = {};
	world.trigger = true;
	frames(2);
	CHECK(shots() == 0 && speed(world.cars[21].velocity) == 0);
	world.trigger = world.aiming = false;
	world.gun = 0;
	world.inLaser = 0;
	frames(1);
}

void test_super_jump()
{
	constexpr UINT64 kFrameFlag = 0xC1E8A365BF3B29F2;
	constexpr UINT64 kCanGoLimp = 0xB128377056A54E2A, kPlayAnimation = 0xEA47FE3719165B94, kClearTasks = 0xAAA34F8A7CB32098;
	world.cars.clear();
	world.inVehicle = 0;
	Vec &velocity = world.cars[kPlayerPed].velocity;
	auto tap = [] {
		world.jumpButton = true;
		frames(1);
		world.jumpButton = false;
	};
	world.airborne = true;
	tap();
	CHECK(speed(velocity) == 0); // starts off
	world.airborne = false;
	open_at(1);
	choose(3);
	CHECK(shows("SUPER JUMP (X)"));
	save_drawing("player");
	press(VK_F9);

	tap(); // from the ground, without waiting for the game's own jump
	CHECK(std::fabs(velocity.z - 24.2f) < 0.5f); // 30 m high
	CHECK(calls[kPlayAnimation].size() == 1);
	CHECK(calls[kCanGoLimp].size() == 1 && !(calls[kCanGoLimp][0][1] & 1));
	world.airborne = true;
	world.stickAhead = 1;
	frames(30);
	CHECK(std::fabs(velocity.y - 15) < 0.5f && std::fabs(velocity.x) < 0.1f);
	frames(120);
	CHECK(std::fabs(velocity.y - 40) < 0.5f); // the fastest
	world.stickAhead = 0;
	world.steering = 1;
	frames(30);
	CHECK(velocity.x > 5 && speed({velocity.x, velocity.y, 0}) < 40.5f);
	world.steering = 0;
	Sleep(200);
	const float rising = velocity.z;
	frames(60);
	CHECK(std::fabs(rising - velocity.z - 9.8f) < 0.1f); // gravity, for a second
	tap();
	CHECK(velocity.z > 23 && velocity.y > 20); // another, in the air
	Sleep(200);
	frames(180); // until falling
	CHECK(velocity.z < -4 && calls[kClearTasks].empty());
	CHECK(calls[kFrameFlag].size() == 180 && calls[kFrameFlag][0][1] == 150); // the game's own falling is blocked
	world.falling = true; // all the same
	frames(1);
	CHECK(!world.falling && velocity.z < -4 && calls[kPlayAnimation].size() == 1);
	tap();
	CHECK(velocity.z > 23); // another, while coming down
	Sleep(200);
	frames(180);
	world.airborne = false;
	frames(1);
	CHECK(speed(velocity) < 0.01f && calls[kClearTasks].size() == 1); // stops dead
	tap();
	CHECK(velocity.z > 23); // again, at once
	Sleep(200);
	frames(180);
	CHECK(speed(velocity) < 0.01f);
	Sleep(550);
	frames(1);
	CHECK(calls[kCanGoLimp].size() == 1 && (calls[kCanGoLimp][0][1] & 1)); // as before
	velocity = {};
	frames(2);
	CHECK(speed(velocity) == 0); // landed
	open_at(1);
	choose(3); // off again
	press(VK_F9);
	world.cars.clear();
}

void test_super_jump_dive_and_parachute()
{
	constexpr UINT64 kParachute = 0xFBAB5776, kClearTasks = 0xAAA34F8A7CB32098, kPlayAnimation = 0xEA47FE3719165B94;
	world.cars.clear();
	world.inVehicle = 0;
	Vec &velocity = world.cars[kPlayerPed].velocity;
	auto tap = [](bool &button) {
		button = true;
		frames(1);
		button = false;
	};
	world.weapons[kParachute] = 1;
	open_at(1);
	choose(3);
	press(VK_F9);
	frames(1);
	CHECK(world.weapons.count(kParachute));
	world.stickAhead = 1;
	tap(world.jumpButton);
	world.airborne = true;
	frames(30);
	CHECK(velocity.y > 10 && velocity.z > 0);
	Sleep(2100); // past the next check for missing weapons
	frames(2);
	CHECK(!world.weapons.count(kParachute));
	world.skydiving = true; // all the same
	frames(1);
	CHECK(calls[kClearTasks].size() == 1 && calls[kPlayAnimation].size() == 1);
	world.skydiving = false;

	tap(world.diveButton); // while still rising
	CHECK(velocity.x == 0 && velocity.y == 0 && velocity.z == -60);
	frames(30);
	CHECK(velocity.y == 0 && velocity.z == -60); // after letting go
	tap(world.jumpButton);
	CHECK(velocity.z > 23); // a jump ends it
	tap(world.diveButton); // just after taking off
	CHECK(velocity.z == -60);
	world.airborne = false;
	frames(1);
	CHECK(speed(velocity) < 0.01f && world.weapons.count(kParachute));
	world.stickAhead = 0;
	frames(1);
	tap(world.diveButton);
	CHECK(speed(velocity) < 0.01f); // nothing on the ground

	tap(world.jumpButton);
	CHECK(!world.weapons.count(kParachute));
	world.cars[7] = {1, {}, {}};
	world.inVehicle = 7; // given up
	frames(1);
	CHECK(world.weapons.count(kParachute));
	world.inVehicle = 0;
	open_at(1);
	choose(3); // off again
	press(VK_F9);
	Sleep(550);
	frames(1);
	world.cars.clear();
}

void test_super_run()
{
	constexpr UINT64 kMoveRate = 0x085BF80FA50A39D1, kCanGoLimp = 0xB128377056A54E2A;
	world.inVehicle = 0;
	world.sprinting = true;
	frames(1);
	CHECK(calls[kMoveRate].empty()); // starts off
	open_at(1);
	choose(4);
	CHECK(shows("SUPER RUN (A)"));
	press(VK_F9);
	frames(1);
	CHECK(calls[kMoveRate].size() == 1 && as_float(calls[kMoveRate][0][1]) == 1.15f);
	CHECK(calls[kCanGoLimp].size() == 1 && !(calls[kCanGoLimp][0][1] & 1));
	Vec &velocity = world.cars[kPlayerPed].velocity;
	CHECK(velocity.y > 7 && velocity.y < 10);
	frames(60);
	CHECK(std::fabs(velocity.y - 24.5f) < 0.1f && velocity.z == 0); // 3.5 times as fast, level with the ground
	velocity = {};
	world.materialInLaser = 1; // a wall
	frames(1);
	CHECK(speed(velocity) == 0);
	world.materialInLaser = 0;
	world.sprinting = false;
	world.airborne = true; // off an edge
	frames(1);
	CHECK(calls[kMoveRate].empty());
	for (int i = 0; i < 3; i++)
	{
		Sleep(250);
		frames(1);
		CHECK(calls[kCanGoLimp].size() == 1 && !(calls[kCanGoLimp][0][1] & 1)); // still falling
	}
	world.airborne = false;
	Sleep(550);
	frames(1);
	CHECK(calls[kCanGoLimp].size() == 1 && (calls[kCanGoLimp][0][1] & 1));
	open_at(1);
	choose(4); // off again
	press(VK_F9);
}

void test_equipping()
{
	world.inVehicle = 0;
	world.weapons.erase(0x476BF155);
	open_at(2);
	choose(4);
	CHECK(world.gun == 0x476BF155 && shows("laser gun in hand"));
	choose(1);
	CHECK(world.gun == 0xAF3696A1);
	world.gun = 0;
	world.cars[7] = {1, {}, {}};
	world.inVehicle = 7;
	press(VK_NUMPAD5);
	frames(1);
	CHECK(world.gun == 0 && shows("get out of the vehicle first"));
	save_drawing("weapon");
	press(VK_F9);
	world.inVehicle = 0;
}

void test_laser_volume()
{
	open_at(3);
	down(10);
	CHECK(shows("LASER VOLUME") && shows("< 0% >"));
	press(VK_NUMPAD6);
	CHECK(shows("< 10% >"));
	save_drawing("vehicle");
	press(VK_NUMPAD4);
	press(VK_NUMPAD4);
	CHECK(shows("< 0% >"));
	press(VK_F9);
}

void test_laser_sound()
{
	LaserSynth synth;
	auto loudest = [&synth](bool firing, float seconds) {
		float most = 0;
		for (int i = 0; i < seconds * LaserSynth::kSampleRate; i++) most = std::max(most, std::fabs(synth.next(firing)));
		return most;
	};
	CHECK(loudest(false, 0.1f) == 0);
	CHECK(loudest(true, 0.2f) > 0.2f);
	const float later = loudest(true, 20);
	CHECK(later > 0.2f && later < 1);
	loudest(false, 0.25f);
	CHECK(synth.silent() && loudest(false, 0.1f) == 0);
}

void test_preset_rides()
{
	world.cars.clear();
	world.inVehicle = 0;
	open_at(0);
	CHECK(shows("PRESET RIDES") && shows("1: Shared Name (Bati), 6 AM/PM, RAIN"));
	save_drawing("rides");
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("PRESET RIDE 1") && shows("START") && shows("6 AM/PM"));
	press(VK_NUMPAD5);
	frames(2);
	CHECK(world.clock == 18 * 3600 && world.weather == "RAIN" && world.keptWeather.empty());
	CHECK(world.cars.size() == 1 && world.cars.begin()->second.model == 0xF9300CC5); // Bati 801
	CHECK(shows("6 PM, RAIN, Shared Name (Bati)"));
	save_drawing("ride");
	world.cars.clear();
	world.inVehicle = 0;

	choose(1); // the vehicle
	CHECK(shows("NO VEHICLE"));
	choose(1); // a type
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("PRESET RIDE 1") && world.cars.empty()); // back again, without spawning it
	choose(0);
	CHECK(shows("NO VEHICLE"));
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("PRESET RIDE 1") && shows("NO VEHICLE"));
	choose(1); // the time, with the present one selected
	press(VK_NUMPAD2);
	press(VK_NUMPAD2);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("1 AM"));
	choose(1); // the weather
	for (int i = 0; i < 7; i++) press(VK_NUMPAD8); // from RAIN to the top
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("NO CHANGE"));
	save_drawing("ride_changed");
	press(VK_BACK);
	CHECK(shows("1: NO VEHICLE, 1 AM"));
	press(VK_NUMPAD5);
	frames(1);
	press(VK_NUMPAD5);
	frames(2);
	CHECK(world.clock == 3600 && world.weather == "RAIN" && world.cars.empty() && shows("1 AM"));
	world.clock = 18 * 3600; // for the next test
	press(VK_F9);
}

void test_time_and_weather()
{
	open_at(4);
	press(VK_NUMPAD5);
	CHECK(world.clock == 19 * 3600);
	press(VK_NUMPAD2);
	press(VK_NUMPAD5);
	press(VK_NUMPAD5);
	CHECK(world.clock == 17 * 3600);
	open_at(5);
	save_drawing("weather");
	press(VK_NUMPAD5); // keep this weather
	frames(1);
	CHECK(world.keptWeather == "RAIN");
	choose(1);
	CHECK(world.weather == "EXTRASUNNY" && world.keptWeather == "EXTRASUNNY");
	press(VK_NUMPAD8);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(world.keptWeather.empty());
	press(VK_F9);
}

void test_skipping_adverts(unsigned char *code)
{
	unsigned char &jump = code[7], &flag = code[23 + 4096];
	CHECK(jump == 0xEB && flag == 0); // done since the start

	open_at(6);
	CHECK(shows("SKIP ADVERTS"));
	save_drawing("misc");
	down(2);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(jump == 0x72); // as the game had it
	flag = 1;
	frames(2);
	CHECK(flag == 1); // left alone while off
	press(VK_NUMPAD5);
	frames(1);
	CHECK(jump == 0xEB && flag == 0);
	CHECK(code[6] == 5 && code[8] == 0x15);
	press(VK_F9);
}

void test_always_on_radio()
{
	auto wait = [] {
		frames(1);
		Sleep(550);
		frames(1);
	};
	world.inVehicle = 0;
	world.station = "OFF";
	wait();
	CHECK(!world.phoneRadio && world.station == "OFF"); // starts off
	open_at(6);
	choose(3);
	CHECK(shows("ALWAYS-ON RADIO"));
	press(VK_F9);
	wait();
	CHECK(world.phoneRadio && world.station == "RADIO_19_USER");

	world.cars[7] = {1, {}, {}};
	world.inVehicle = 7;
	world.vehicleRadio = true;
	wait();
	CHECK(!world.phoneRadio); // the vehicle's own plays
	Sleep(1100); // until SELF RADIO FIRST leaves it alone
	frames(1);
	world.station = "RADIO_02_POP";
	wait();
	world.inVehicle = 0;
	frames(1);
	world.station = "OFF"; // as the game does on getting out
	wait();
	CHECK(world.phoneRadio && world.station == "RADIO_02_POP");
	world.cutscene = true;
	frames(1);
	CHECK(!world.phoneRadio);
	world.cutscene = false;
	wait();

	open_at(6);
	down(4);
	CHECK(shows("STATION") && shows("< RADIO_02_POP >"));
	press(VK_NUMPAD6);
	frames(1);
	CHECK(shows("< RADIO_03_HIPHOP_NEW >"));
	wait();
	CHECK(world.station == "RADIO_03_HIPHOP_NEW");
	press(VK_NUMPAD4);
	press(VK_NUMPAD4); // around to the last
	wait();
	CHECK(world.station == "RADIO_19_USER" && shows("< RADIO_19_USER >"));
	save_drawing("misc");
	world.inVehicle = 7; // SELF RADIO FIRST would go on tuning for a while
	frames(1);
	press(VK_NUMPAD5);
	CHECK(world.station == "RADIO_02_POP");
	Sleep(1100);
	frames(1);
	CHECK(world.station == "RADIO_02_POP");
	world.inVehicle = 0;
	wait();
	CHECK(world.phoneRadio && world.station == "RADIO_02_POP");

	open_at(6);
	choose(3);
	press(VK_NUMPAD2);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(shows("turn on ALWAYS-ON RADIO first"));
	press(VK_F9);
	frames(1);
	CHECK(!world.phoneRadio);
	world.vehicleRadio = false;
	world.station.clear();
	world.cars.clear();
}

void test_self_radio_rest()
{
	auto radio_loop = reinterpret_cast<void (*)(void *)>(GetProcAddress(GetModuleHandleA(nullptr), "run_radio_loop"));
	alignas(8) unsigned char stream[0x840] = {50};
	stream[0x831] = 1;
	const DWORD start = GetTickCount();
	radio_loop(stream);
	CHECK(GetTickCount() - start >= 40); // a rest each time round
	CHECK(stream[0] == 0 && stream[0x831] == 0); // and the game's own part still ran
}

void test_helmet()
{
	world.helmet = true;
	frames(1);
	CHECK(!world.helmet && !world.helmetAllowed);
	open_at(3);
	choose(11);
	CHECK(shows("NO BIKE HELMET") && world.helmetAllowed);
	world.helmet = true;
	frames(2);
	CHECK(world.helmet); // left alone while off
	press(VK_NUMPAD5);
	frames(1);
	CHECK(!world.helmet);
	press(VK_F9);
}

// What the game keeps for a first-person motorbike view, as far as the menu knows.
struct BikeCameraCopy
{
	unsigned char *settings;

	BikeCameraCopy(unsigned char *at, std::uint32_t bike, float pitch) : settings(at)
	{
		const auto inGame = reinterpret_cast<UINT64>(GetModuleHandleA(nullptr)) + 0x1000;
		const std::uint32_t firstPerson = 0xD2103606;
		VirtualAlloc(at, 4096, MEM_COMMIT, PAGE_READWRITE);
		std::memcpy(at, &inGame, sizeof inGame);
		std::memcpy(at + 0x18, &firstPerson, sizeof firstPerson);
		std::memcpy(at + 0x4C, &bike, sizeof bike);
		std::memcpy(at + 0x14C, &pitch, sizeof pitch);
	}

	float pitch() const
	{
		float value;
		std::memcpy(&value, settings + 0x14C, sizeof value);
		return value;
	}
};

struct BikeCameraCopies
{
	static constexpr std::uint32_t kBike = 0xAE692AD4;
	unsigned char *room = static_cast<unsigned char *>(VirtualAlloc(nullptr, 64 << 20, MEM_RESERVE, PAGE_READWRITE));
	BikeCameraCopy bike{room, kBike, -10}, car{room + 8192, 0, -10}, farAway{room + (40 << 20), kBike, -6};
};

void test_bike_view(const BikeCameraCopies &cameras)
{
	for (int i = 0; i < 2000 && cameras.farAway.pitch() != 6; i++) // found half a minute after the rest
	{
		frames(1);
		Sleep(20);
	}
	CHECK(cameras.bike.pitch() == 2 && cameras.farAway.pitch() == 6);
	open_at(3);
	down(12);
	CHECK(shows("BIKE VIEW ANGLE") && shows("< 12 >"));
	save_drawing("vehicle");
	press(VK_NUMPAD6);
	frames(1);
	CHECK(shows("< 13 >") && cameras.bike.pitch() == 3 && cameras.farAway.pitch() == 7);
	for (int i = 0; i < 40; i++) press(VK_NUMPAD6);
	CHECK(shows("< 45 >") && cameras.bike.pitch() == 35);
	press(VK_NUMPAD5); // around to 0
	frames(1);
	CHECK(shows("< 0 >") && cameras.bike.pitch() == -10);
	press(VK_NUMPAD6);
	frames(1);
	CHECK(cameras.bike.pitch() == -9);
	open_at(7); // all cheats off
	frames(1);
	CHECK(cameras.bike.pitch() == -10 && cameras.farAway.pitch() == -6);
	press(VK_NUMPAD5);
	frames(1);
	CHECK(cameras.bike.pitch() == -9);
	CHECK(cameras.car.pitch() == -10);
	press(VK_F9);
}

void test_saved_switches(bool secondRun)
{
	char path[MAX_PATH];
	GetFullPathNameA("MinntyModMenuSwitches.ini", MAX_PATH, path, nullptr);
	if (!secondRun)
		WritePrivateProfileStringA("Switches", "NeverWanted", "1", path);
	else
	{
		frames(1);
		world.stars = 2;
		frames(1);
		CHECK(world.stars == 0); // never wanted is still on
	}
	if (!secondRun) CHECK(GetPrivateProfileIntA("Switches", "StartInDriversSeat", 1, path) == 0);
	if (secondRun)
	{
		open_at(3);
		CHECK(shows("< 1 >"));
		open_at(2);
		CHECK(shows("< SKY BLUE >"));
		open_at(0);
		CHECK(shows("1: NO VEHICLE, 1 AM") && shows("2: Shared Name (Ze..., 12 PM, VERY SUNNY"));
	}
}

} // namespace

void check(bool passed, const char *what, const char *file, int line)
{
	if (passed) return;
	failures++;
	printf("FAILED %s line %d: %s\n", file, line, what);
}

// The second run, with "again", is a restart of the game.
extern "C" int run_tests()
{
	const bool secondRun = strstr(GetCommandLineA(), "again") != nullptr;
	auto advert_code = reinterpret_cast<unsigned char *(*)()>(GetProcAddress(GetModuleHandleA(nullptr), "advert_code"));
	unsigned char *advertCode = advert_code();
	advertCode[23 + 4096] = 1;
	const BikeCameraCopies bikeCameras;
	if (!load_menu())
	{
		printf("the menu didn't load\n");
		return 2;
	}
	if (!secondRun)
	{
		test_opening_and_closing();
		test_player_and_police();
		test_weapons();
		test_spawning();
		test_left_and_right();
		test_preview();
		test_all_cheats();
		test_vehicle_protection();
		test_jump_and_steering();
		test_boost();
		test_knocking_aside();
		test_extra_chaos();
		test_laser();
		test_laser_aim_and_fires();
		test_laser_colour();
		test_laser_gun();
		test_levitating_gun();
		test_super_jump();
		test_super_jump_dive_and_parachute();
		test_super_run();
		test_equipping();
		test_laser_volume();
		test_laser_sound();
		test_preset_rides();
		test_time_and_weather();
		test_skipping_adverts(advertCode);
		test_always_on_radio();
		test_self_radio_rest();
		test_helmet();
		test_bike_view(bikeCameras);
		test_controller();
		test_controller_volume();
	}
	test_saved_switches(secondRun);
	printf("%s run: %d failed\n", secondRun ? "second" : "first", failures);
	fflush(stdout);
	return failures != 0;
}
