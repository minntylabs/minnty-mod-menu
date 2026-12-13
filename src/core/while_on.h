// For effects that have to be repeated while a switch is on, and undone once
// when it is turned off.
#pragma once

class WhileOn
{
public:
	// Calls apply(true) each time while `on`, then apply(false) once.
	template <typename Apply>
	void update(bool on, Apply apply)
	{
		if (on || applied) apply(on);
		applied = on;
	}

private:
	bool applied = false;
};
