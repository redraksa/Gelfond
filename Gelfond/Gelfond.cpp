#include <tbb/concurrent_hash_map.h>
#include <iostream>
//#include <boost/multiprecision/cpp_int.hpp>
#include "parametrs.h"
#include <thread>
#include <boost/integer/mod_inverse.hpp>
#include "Buffer.h"
#include <future>
#include <optional>
#include <chrono>
#include <windows.h>
#include <psapi.h>

using namespace usingData;

void babySteps(std::stop_token stoken, Buffer& buffer, const size_t& lowerBound, const size_t& blockSize) {
    BigInt currA = powm(alpha, lowerBound, p);
    for (size_t i = 0; i < blockSize; ++i) {
        if (stoken.stop_requested()) {
            return;
        }
        buffer.add_point(currA, lowerBound + i);
        currA = (currA * alpha) % p;
    }
}

void giantSteps(std::stop_token stoken, Buffer& buffer, const size_t& lower_bound, const size_t& blockSize,
    std::shared_ptr<std::promise<std::optional<Result>>> res, std::atomic<size_t>& active_threads) {
    BigInt currGamma = (beta * powm(gamma, lower_bound, p)) % p;
    for (size_t i = 0; i < blockSize && !buffer.is_done(); ++i) {
        if (stoken.stop_requested()) {
            return;
        }
        if (buffer.check_point(currGamma, lower_bound + i)) {
            res->set_value(buffer.get_result());
            return;
        }
        currGamma = (currGamma * gamma) % p;
    }

    if (active_threads.fetch_sub(1, std::memory_order_acq_rel) == 1) {
        if (!buffer.is_done()) {
            res->set_value(std::nullopt);
        }
    }
}

void printMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc));
    size_t physMemUsedByMe = pmc.WorkingSetSize;
    size_t privateMemUsedByMe = pmc.PrivateUsage;

    std::cout << "\n[Memory Usage] Physical: " << physMemUsedByMe / 1024 / 1024 << " MB";
    std::cout << " | Private (Commit): " << privateMemUsedByMe / 1024 / 1024 << " MB\n";
}

int main(int argc, char* argv[])
{

    if (argc == 4) {
        try {
            alpha = BigInt(argv[1]);
            beta = BigInt(argv[2]);
            p = BigInt(argv[3]);
            root = sqrt(p - 1);
            m = (root * root < p ? root + 1 : root).convert_to<size_t>();
        }
        catch (const std::exception& e) {
            std::cerr << "Error parsing arguments: " << e.what() << "\n";
            return 1;
        }
    }

    Buffer buffer;
    size_t num_threads = std::thread::hardware_concurrency();
    if (num_threads > m) {
        num_threads = 1;
    }

    std::vector<std::jthread> workers;

    size_t blockSize;
    if (m % num_threads == 0) {
        blockSize = m / num_threads;
    }
    else {
        blockSize = m / num_threads + 1;
    }

    std::cout << "BABYSTEPS\n";
    std::cout << "m = " << m << "\n";

    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < num_threads; ++i) {
        size_t currentBlockSize = (i + 1) * blockSize < m ? blockSize : m - i * blockSize;
        std::cout << "start thread with blockSize = " << currentBlockSize << " from position = " << i * blockSize << "\n";
        workers.emplace_back(babySteps, std::ref(buffer), i * blockSize, currentBlockSize);
    }

    for (auto& t : workers) {
        if (t.joinable()) {
            t.join();
        }
    }

    workers.clear();

    buffer.sort_table();



    BigInt alphaInverse = powm(alpha, p - 2, p);
    if (!alphaInverse) {
        return 1;
    }

    gamma = powm(alphaInverse, m, p);
    std::cout << "gamma = " << gamma << "\n";
    auto resPromise = std::make_shared<std::promise<std::optional<Result>>>();
    std::future<std::optional<Result>> resFuture = resPromise->get_future();

    std::cout << "GIANTSTEPS\n";

    std::atomic<size_t> active_threads{ num_threads };

    for (size_t i = 0; i < num_threads; ++i) {
        size_t currentBlockSize = (i + 1) * blockSize < m ? blockSize : m - i * blockSize;
        std::cout << "start thread with blockSize = " << currentBlockSize << " from position = " << i * blockSize << "\n";
        workers.emplace_back(giantSteps, std::ref(buffer), i * blockSize, currentBlockSize, resPromise, std::ref(active_threads));
    }

    std::optional<Result> resOpt = resFuture.get();

    for (auto& work : workers) {
        work.request_stop();
    }

    for (auto& t : workers) {
        if (t.joinable()) {
            t.join();
        }
    }

    auto end = std::chrono::high_resolution_clock::now();

    if (resOpt.has_value()) {
        Result res = resOpt.value();
        BigInt x = res.resultI * m + res.resulrJ;
        std::cout << "i = " << res.resultI << "\nj = " << res.resulrJ << "\n";
        std::cout << alpha << "^" << x << " = " << powm(alpha, x, p) << " (mod " << p << ")\n";
        std::cout << beta << "\n";
        std::cout << "Working time: " << std::chrono::duration<double>(end - start).count() << " seconds\n";
        //buffer.printTable();
        printMemoryUsage();
    }
    else {
        std::cout << "error";
    }



    return 0;
}
