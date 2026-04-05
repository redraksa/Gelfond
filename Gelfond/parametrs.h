#pragma once
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_bin_float.hpp>
#include <tbb/concurrent_hash_map.h>
#include <cmath>
#include <iostream>

namespace usingData {
	using namespace boost::multiprecision;
	typedef uint128_t BigInt;

	inline BigInt alpha("2");
	inline BigInt beta("2911855178613454");
	inline BigInt p("9007199254740997");
	inline BigInt root = sqrt(p - 1);
	inline size_t m = (root * root < p ? root + 1 : root).convert_to<size_t>();
	inline BigInt gamma("0");
}