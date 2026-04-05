#pragma once
#include <iostream>
#include "parametrs.h"

using namespace usingData;

struct Result {
	cpp_int resultI;
	cpp_int resulrJ;
};

class Buffer
{
private:
	BabyStepsTable table{ static_cast<size_t>(m) };
	Result result;
	mutable std::mutex mtx;
	std::atomic_bool found{ false };
public:


	void add_point(const cpp_int& currAlpha, const cpp_int& index) {
		BabyStepsTable::accessor acc;
		if (table.insert(acc, currAlpha)) {
			acc->second = index;
		}
	}

	bool check_point(const cpp_int& currGamma, const cpp_int& index) {
		BabyStepsTable::const_accessor cacc;
		if (table.find(cacc, currGamma)) {
			std::lock_guard<std::mutex> lock(mtx);
			if (!is_done()) {
				result.resulrJ = cacc->second;
				result.resultI = index;
				found.store(true, std::memory_order_release);
				return true;
			}
		}
		return false;
	}

	bool is_done() const {
		return found.load(std::memory_order_relaxed);
	}

	Result get_result() const {
		std::lock_guard<std::mutex> lock(mtx);
		return result;
	}

	void printTable() const {
		for (auto& record : table) {
			std::cout << "alpha = " << record.second << " j = " << record.first << "\n";
		}
	}
};

