#pragma once
#include <iostream>
#include "parametrs.h"
#include <tbb/parallel_sort.h>

using namespace usingData;

struct Result {
	size_t resultI;
	size_t resulrJ;
};

struct Record {
	size_t indexJ;
	BigInt currAlpha;
};

class Buffer
{
private:
	std::vector<Record> table{ static_cast<size_t>(m) };
	Result result;
	mutable std::mutex mtx;
	std::atomic_bool found{ false };
public:


	void add_point(const BigInt& currAlpha, const size_t& index) {
		table[index] = { index, currAlpha };
	}

	void sort_table() {
		tbb::parallel_sort(table.begin(), table.end(), [](const Record& a, const Record& b) {
			return a.currAlpha < b.currAlpha;
			});
	}

	bool check_point(const BigInt& currGamma, const size_t& index) {
		auto it = std::lower_bound(table.begin(), table.end(), currGamma, [](const Record& a, BigInt currAlpha) {
			return a.currAlpha < currAlpha;
			});

		if (it == table.end() || it->currAlpha != currGamma) {
			return false;
		}

		std::lock_guard<std::mutex> lock(mtx);
		if (!is_done()) {
			result.resulrJ = it->indexJ;
			result.resultI = index;
			found.store(true, std::memory_order_release);
			return true;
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
			std::cout << "alpha = " << record.indexJ << " j = " << record.currAlpha << "\n";
		}
	}
};

