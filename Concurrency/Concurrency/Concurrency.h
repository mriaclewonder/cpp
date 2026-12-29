// Concurrency.h: 标准系统包含文件的包含文件
// 或项目特定的包含文件。

#pragma once

#include <iostream>

#include <list>
#include <algorithm>
#include <future>

#include "ThreadPool.h"

template <typename T>
void quick_sort(T arr[], int start, int end) {
	if (start >= end) return;
	T key = arr[start];
	int left = start, right = end; 
	while (left < right) {
		while (arr[right] >= key && left < right) right--;
		while (arr[left] <= key && left < right) left++;
		std::swap(arr[left], arr[right]);
	}

	if (arr[left] < key) {
		std::swap(arr[left], arr[start]);
	}

	quick_sort(arr, start, left - 1);
	quick_sort(arr, left + 1, end);
}

template <typename T>
std::list<T> sequential_quick_sort(std::list<T> input) {
	if (input.empty()) {
		return input;
	}

	std::list<T> result;
	result.splice(result.begin(), input, input.begin());

	const T& pivot = *result.begin();
	// partition 对input做了一次分区，divide_point是第一次不满足t < pivot的点
	auto divide_point = std::partition(input.begin(), input.end(), [&](const T& t) {
		return t < pivot;
		});

	std::list<T> lower_part;
	lower_part.splice(lower_part.end(), input, input.begin(), divide_point);

	auto new_lower = sequential_quick_sort(std::move(lower_part));
	auto new_higher = sequential_quick_sort(std::move(input));

	result.splice(result.end(), new_higher);
	result.splice(result.begin(), new_lower);

	return result;
}

template<typename T>
std::list<T> parallel_quick_sort(std::list<T> input)
{
	if (input.empty()) {
		return input;
	}

	std::list<T> result;
	result.splice(result.begin(), input, input.begin());

	const T& pivot = *result.begin();
	// partition 对input做了一次分区，divide_point是第一次不满足t < pivot的点
	auto divide_point = std::partition(input.begin(), input.end(), [&](const T& t) {
		return t < pivot;
		});

	std::list<T> lower_part;
	lower_part.splice(lower_part.end(), input, input.begin(), divide_point);

	std::future<std::list<T>> new_lower(std::async(&parallel_quick_sort<T>, std::move(lower_part)));
	std::list<T> new_higher(parallel_quick_sort(std::move(input)));
	result.splice(result.end(), new_higher);
	result.splice(result.begin(), new_lower.get());
	return result;
}

template<typename T>
std::list<T> thread_pool_quick_sort(std::list<T> input)
{
	if (input.empty()) {
		return input;
	}

	std::list<T> result;
	result.splice(result.begin(), input, input.begin());

	const T& pivot = *result.begin();
	// partition 对input做了一次分区，divide_point是第一次不满足t < pivot的点
	auto divide_point = std::partition(input.begin(), input.end(), [&](const T& t) {
		return t < pivot;
		});

	std::list<T> lower_part;
	lower_part.splice(lower_part.end(), input, input.begin(), divide_point);

	std::future<std::list<T>> new_lower = ThreadPool::instance().commit(&parallel_quick_sort<T>, std::move(lower_part));
	std::list<T> new_higher(parallel_quick_sort(std::move(input)));
	result.splice(result.end(), new_higher);
	result.splice(result.begin(), new_lower.get());
	return result;
}
// TODO: 在此处引用程序需要的其他标头。
