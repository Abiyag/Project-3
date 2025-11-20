#include "Leaderboard.hpp"
#include <algorithm>
#include <chrono>
#include <functional>

/**
 * @brief Constructor for RankingResult with top players, cutoffs, and elapsed time.
 *
 * @param top Vector of top-ranked Player objects, in sorted order.
 * @param cutoffs Map of player count thresholds to minimum level cutoffs.
 *   NOTE: This is only ever non-empty for Online::rankIncoming().
 *         This parameter & the corresponding member should be empty
 *         for all Offline algorithms.
 * @param elapsed Time taken to calculate the ranking, in seconds.
 */
RankingResult::RankingResult(const std::vector<Player>& top, const std::unordered_map<size_t, size_t>& cutoffs, double elapsed)
    : top_ { top }
    , cutoffs_ { cutoffs }
    , elapsed_ { elapsed }
{
}

//  OFFLINE NAMESPACE

namespace Offline {

RankingResult heapRank(std::vector<Player>& players)
{
    // Start timer
    auto start = std::chrono::high_resolution_clock::now();

    size_t n = players.size();

    // Compute top 10% count (floor)
    size_t K = n / 10;          // floor(n * 0.10)
    if (K == 0) {               // edge case: fewer than 10 players
        auto end = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();
        return RankingResult({}, {}, elapsed);
    }
    std::make_heap(players.begin(), players.end()); // buil heap

    // Extract top K largest players
    std::vector<Player> top;
    top.reserve(K);

    for (size_t i = 0; i < K; i++) {
        std::pop_heap(players.begin(), players.end() - i); 
        top.push_back(players[(players.size() - 1) - i]);
    }

    // Sort the K extracted players in ascending order
    std::sort(top.begin(), top.end());

    // Stop timer
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    return RankingResult(top, {}, elapsed);
    }  

//Helper functions for QuickSelectRank

int partition(std::vector<Player>& arr, int left, int right)
{
    Player pivot = arr[right];
    int i = left;

    for (int j = left; j < right; j++) {
        if (arr[j] < pivot) {
            std::swap(arr[i], arr[j]);
            i++;
        }
    }

    std::swap(arr[i], arr[right]);
    return i;
}

void quickselect(std::vector<Player>& arr, int left, int right, int k)
{
    if (left >= right) return;

    int pivotIndex = partition(arr, left, right);

    if (pivotIndex == k) return;

    if (k < pivotIndex)
        quickselect(arr, left, pivotIndex - 1, k);
    else
        quickselect(arr, pivotIndex + 1, right, k);
}

void quicksort(std::vector<Player>& arr, int left, int right)
{
    if (left >= right) return;

    int pivotIndex = partition(arr, left, right);
    quicksort(arr, left, pivotIndex - 1);
    quicksort(arr, pivotIndex + 1, right);
}

RankingResult quickSelectRank(std::vector<Player>& players)
{
    auto start = std::chrono::high_resolution_clock::now();

    int n = players.size();
    int K = n / 10;
    if (K == 0) {
        auto end = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();
        return RankingResult({}, {}, elapsed);
    }

    int targetIndex = n - K; // starting index of the top 10%

    // isolate top 10% 
    quickselect(players, 0, n - 1, targetIndex);

    // sort only top 10%
    quicksort(players, targetIndex, n - 1);

    // extract
    std::vector<Player> top;
    for (int i = targetIndex; i < n; i++)
        top.push_back(players[i]);

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

    return RankingResult(top, {}, elapsed);
}
}

//  ONLINE NAMESPACE

namespace Online {

//  Part B: replaceMin helper

void replaceMin(PlayerIt first, PlayerIt last, Player& target)
{
    size_t heapSize = last - first;
    if (heapSize == 0) return;

    // Replace root with target
    first[0] = target;

    size_t index = 0;

    while (true) {
        size_t left  = 2 * index + 1;
        size_t right = 2 * index + 2;

        // If no left child, we're at a leaf => done
        if (left >= heapSize) break;

        // Choose the smaller child
        size_t smallest = left;
        if (right < heapSize && first[right] < first[left]) {
            smallest = right;
        }

        if (!(first[smallest] < first[index])) break;  // If parent <= children, heap property satisfied => done

        std::swap(first[index], first[smallest]);  // Swap parent with smaller child
        index = smallest;
    }
}

//  Part C: rankIncoming
RankingResult rankIncoming(PlayerStream& stream, const size_t& reporting_interval)
{
    using namespace std;  // no need to use std:: repeatedly

    vector<Player> heap;
    heap.reserve(reporting_interval);

    unordered_map<size_t, size_t> cutoffs;
    size_t count = 0;

    auto start = chrono::high_resolution_clock::now();

    // Fill initial heap
    while (stream.remaining() > 0 && heap.size() < reporting_interval) {
        Player p = stream.nextPlayer();
        count++;

        heap.push_back(p);
        if (heap.size() == reporting_interval)
            make_heap(heap.begin(), heap.end(), greater<Player>());
    }

    if (heap.size() < reporting_interval) {
        sort(heap.begin(), heap.end());
        auto end = chrono::high_resolution_clock::now();
        double elapsed = chrono::duration<double>(end - start).count();
        return RankingResult(heap, {}, elapsed);
    }

    // Process rest of stream
    while (stream.remaining() > 0) {
        Player p = stream.nextPlayer();
        count++;

        if (p > heap.front()) {
            replaceMin(heap.begin(), heap.end(), p);
        }

        if (count % reporting_interval == 0)
            cutoffs[count] = heap.front().level_;
    }

    // Final cutoff
    cutoffs[count] = heap.front().level_;

    // Sort final top players
    sort(heap.begin(), heap.end());

    auto end = chrono::high_resolution_clock::now();
    double elapsed = chrono::duration<double>(end - start).count();

    return RankingResult(heap, cutoffs, elapsed);
}

}