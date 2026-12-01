#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <queue>
#include <utility>
#include <vector>

namespace lab4 {

template <typename RandomIt, typename Compare>
void bubble_sort(RandomIt first, RandomIt last, Compare comp) {
    if (first == last) {
        return;
    }
    for (RandomIt end = last; end != first;) {
        bool swapped = false;
        RandomIt previous = first;
        RandomIt current = first;
        ++current;

        for (; current != end; ++previous, ++current) {
            if (comp(*current, *previous)) {
                std::iter_swap(previous, current);
                swapped = true;
            }
        }

        if (!swapped) {
            break;  // массив уже отсортирован — дальше проверять нечего
        }
        end = previous;
    }
}

// Перегрузка с компаратором по умолчанию.
template <typename RandomIt>
void bubble_sort(RandomIt first, RandomIt last) {
    using value_type = typename std::iterator_traits<RandomIt>::value_type;
    bubble_sort(first, last, std::less<value_type>());
}

// Перегрузка для C-массива с компаратором. SFINAE-ограничение не даёт
// спутать её с версией для пары итераторов при вызове вида
// bubble_sort(array, array + N): указатель компаратором не является.
template <typename T, std::size_t N, typename Compare,
          typename = decltype(std::declval<Compare&>()(std::declval<T&>(), std::declval<T&>()))>
void bubble_sort(T (&array)[N], Compare comp) {
    bubble_sort(array, array + N, comp);
}

// Перегрузка для C-массива с компаратором по умолчанию.
template <typename T, std::size_t N>
void bubble_sort(T (&array)[N]) {
    bubble_sort(array, array + N, std::less<T>());
}

// Перегрузка для std::vector с компаратором.
template <typename T, typename Allocator, typename Compare>
void bubble_sort(std::vector<T, Allocator>& values, Compare comp) {
    bubble_sort(values.begin(), values.end(), comp);
}

// Перегрузка для std::vector с компаратором по умолчанию.
template <typename T, typename Allocator>
void bubble_sort(std::vector<T, Allocator>& values) {
    bubble_sort(values.begin(), values.end());
}

// ----------------------------------------------------------------------------
// Сортировка терпением (patience sorting).
//
// Идея: элементы раскладываются на стопки так, будто раскладываются карты
// в пасьянсе. Новый элемент кладётся на самую левую стопку, верхний элемент
// которой строго больше нового (по компаратору comp); если такой стопки нет,
// создаётся новая. Затем элементы извлекаются из стопок по возрастанию
// верхних карт с помощью очереди с приоритетом.
//
// Сложность O(n log n), дополнительная память O(n). Сортировка устойчива:
// при равных ключах раньше извлекается элемент из более левой стопки.
// ----------------------------------------------------------------------------
template <typename Iterator, typename Compare>
void patience_sort(Iterator first, Iterator last, Compare comp) {
    using value_type = typename std::iterator_traits<Iterator>::value_type;
    using size_type = std::size_t;

    if (first == last) {
        return;
    }

    // piles[i] — стопка; back() — её верхняя карта.
    std::vector<std::vector<value_type>> piles;

    for (Iterator it = first; it != last; ++it) {
        const value_type& value = *it;

        // Бинарный поиск самой левой стопки, верх которой СТРОГО больше
        // value (по компаратору comp). Строгое неравенство важно для
        // устойчивости: равные элементы попадают в разные стопки, и более
        // ранний из них оказывается в стопке с меньшим индексом.
        size_type low = 0;
        size_type high = piles.size();
        while (low < high) {
            const size_type middle = low + (high - low) / 2;
            if (comp(value, piles[middle].back())) {
                high = middle;
            } else {
                low = middle + 1;
            }
        }

        if (low == piles.size()) {
            piles.push_back(std::vector<value_type>(1, value));
        } else {
            piles[low].push_back(value);
        }
    }

    // Компаратор для очереди с приоритетом: наверху должна оказаться
    // стопка с минимальной (по comp) верхней картой. При равных картах
    // приоритет у стопки с меньшим индексом — это обеспечивает устойчивость.
    struct heap_compare {
        const std::vector<std::vector<value_type>>* piles_ptr;
        const Compare* comp_ptr;

        bool operator()(size_type lhs, size_type rhs) const {
            const value_type& left = (*piles_ptr)[lhs].back();
            const value_type& right = (*piles_ptr)[rhs].back();
            if ((*comp_ptr)(right, left)) {
                return true;  // lhs "больше" rhs
            }
            if ((*comp_ptr)(left, right)) {
                return false;  // lhs "меньше" rhs
            }
            return lhs > rhs;  // равные карты: меньший индекс важнее
        }
    };

    const heap_compare compare_piles{&piles, &comp};
    std::priority_queue<size_type, std::vector<size_type>, heap_compare> heap(compare_piles);

    for (size_type i = 0; i < piles.size(); ++i) {
        heap.push(i);
    }

    std::vector<value_type> result;
    while (!heap.empty()) {
        const size_type pile_index = heap.top();
        heap.pop();

        result.push_back(piles[pile_index].back());
        piles[pile_index].pop_back();

        if (!piles[pile_index].empty()) {
            heap.push(pile_index);
        }
    }

    std::copy(result.begin(), result.end(), first);
}

// Перегрузка с компаратором по умолчанию.
template <typename Iterator>
void patience_sort(Iterator first, Iterator last) {
    using value_type = typename std::iterator_traits<Iterator>::value_type;
    patience_sort(first, last, std::less<value_type>());
}

// Перегрузка для C-массива с компаратором. SFINAE-ограничение не даёт
// спутать её с версией для пары итераторов при вызове вида
// patience_sort(array, array + N): указатель компаратором не является.
template <typename T, std::size_t N, typename Compare,
          typename = decltype(std::declval<Compare&>()(std::declval<T&>(), std::declval<T&>()))>
void patience_sort(T (&array)[N], Compare comp) {
    patience_sort(array, array + N, comp);
}

// Перегрузка для C-массива с компаратором по умолчанию.
template <typename T, std::size_t N>
void patience_sort(T (&array)[N]) {
    patience_sort(array, array + N, std::less<T>());
}

// Перегрузка для std::vector с компаратором.
template <typename T, typename Allocator, typename Compare>
void patience_sort(std::vector<T, Allocator>& values, Compare comp) {
    patience_sort(values.begin(), values.end(), comp);
}

// Перегрузка для std::vector с компаратором по умолчанию.
template <typename T, typename Allocator>
void patience_sort(std::vector<T, Allocator>& values) {
    patience_sort(values.begin(), values.end());
}

}  // namespace lab4
