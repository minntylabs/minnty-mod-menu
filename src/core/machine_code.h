// Writing a few processor instructions of our own, to go beside the game's.
#pragma once

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

class MachineCode
{
public:
	MachineCode &add(std::initializer_list<uint8_t> more)
	{
		bytes.insert(bytes.end(), more);
		return *this;
	}

	MachineCode &add_address(const void *address)
	{
		uint8_t parts[sizeof address];
		std::memcpy(parts, &address, sizeof address);
		bytes.insert(bytes.end(), parts, parts + sizeof parts);
		return *this;
	}

	const std::vector<uint8_t> &all() const { return bytes; }

private:
	std::vector<uint8_t> bytes;
};
