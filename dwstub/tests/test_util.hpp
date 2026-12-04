#pragma once

#include <cstdlib>
#include <iostream>
#include <string>

namespace test
{
	inline int failures = 0;

	inline void report(const bool ok, const std::string& expression, const char* file, const int line)
	{
		if (ok) return;
		++failures;
		std::cerr << file << ':' << line << ": check failed: " << expression << '\n';
	}

	inline int finish(const char* name)
	{
		if (failures == 0)
		{
			std::cout << name << ": all checks passed\n";
			return 0;
		}
		std::cerr << name << ": " << failures << " check(s) failed\n";
		return 1;
	}
}

#define CHECK(expr) ::test::report((expr), #expr, __FILE__, __LINE__)
#define CHECK_EQ(a, b) ::test::report((a) == (b), #a " == " #b, __FILE__, __LINE__)
