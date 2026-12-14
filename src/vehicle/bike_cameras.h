// Finds the game's settings for its first-person motorbike views in memory, and
// changes how far up each one looks. No script function does this.
#pragma once

#include <cstdint>
#include <vector>

class BikeCameras
{
public:
	// Starts looking for any that aren't known yet. They are normally all near each
	// other, so it stops soon after the first, unless told to look everywhere.
	void start_search(bool everywhere);
	bool searching() const { return !buffer.empty(); }

	// Looks through a few megabytes. Call once a frame while searching.
	void search_further();

	bool found_any() const { return !cameras.empty(); }

	// Makes each look this many degrees higher than it did originally.
	void raise_by(float degrees);

private:
	struct Camera
	{
		uintptr_t settings;
		float originalPitch;
	};

	bool known(uintptr_t settings) const;
	void look_in_buffer(uintptr_t address, size_t size);

	std::vector<Camera> cameras;
	std::vector<uint8_t> buffer; // empty unless searching
	uintptr_t next = 0, stopAt = 0;
	bool everywhere = false;
};
