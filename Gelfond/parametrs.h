#pragma once
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_bin_float.hpp>
#include <tbb/concurrent_hash_map.h>
#include <cmath>

namespace usingData {
	using namespace boost::multiprecision;
	typedef tbb::concurrent_hash_map<cpp_int, cpp_int> BabyStepsTable;

	inline cpp_int alpha("2");
	inline cpp_int beta("2911855178613454");
	inline cpp_int p("9007199254740997");
	inline cpp_int m = ceil(sqrt(static_cast<cpp_bin_float_100>(p - 1))).convert_to<cpp_int>();
	inline cpp_int gamma("0");
}