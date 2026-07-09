#include <iostream>
#include <limits>
#include <ctime>
#include "LazySequence.h"
#include "Stream.h"
#include "OnlineStats.h"
#include "RunningMedian.h"
#include "tests.h"

static int nextNatural(const Sequence<int>& previous) {
    return previous.GetLast() + 1;
}

static int nextFibonacci(const Sequence<int>& previous) {
    int n = previous.GetLength();
    return previous.Get(n - 1) + previous.Get(n - 2);
}

static bool isPositive(int value) {
    return value > 0;
}

static int squareInt(int value) {
    return value * value;
}

static int sumInt(int acc, int value) {
    return acc + value;
}

static int readInt(const char* prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value)
            return value;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Некорректный ввод. Повторите.\n";
    }
}

static void demoLazySequence() {
    int seedData[] = {1, 1};
    MutableArraySequence<int> seed(seedData, 2);
    LazySequence<int> fib(nextFibonacci, &seed);

    int count = readInt("Сколько чисел Фибоначчи вывести: ");
    if (count < 0) {
        std::cout << "Количество не может быть отрицательным.\n";
        return;
    }

    std::cout << "Fibonacci: ";
    for (int i = 0; i < count; i++) {
        std::cout << fib.Get(i);
        if (i + 1 < count) std::cout << ", ";
    }
    std::cout << "\nМатериализовано элементов: " << fib.GetMaterializedCount() << "\n";
}

static void demoStreamStats() {
    int count = readInt("Сколько элементов ввести: ");
    if (count < 0) {
        std::cout << "Количество не может быть отрицательным.\n";
        return;
    }

    WriteOnlyStream<int> output;
    output.Open();
    for (int i = 0; i < count; i++) {
        int value = readInt("  элемент: ");
        output.Write(value);
    }
    output.Close();

    ReadOnlyStream<int> input(const_cast<Sequence<int>*>(output.Data()));
    input.Open();
    OnlineStatsCollector<int> collector;
    Stats<int> stats = collector.Process(input, count);
    input.Close();

    std::cout << "count = " << stats.count << "\n";
    std::cout << "sum   = " << stats.sum << "\n";
    if (stats.count > 0) {
        std::cout << "min   = " << stats.min << "\n";
        std::cout << "max   = " << stats.max << "\n";
        std::cout << "mean  = " << stats.mean << "\n";
    }
}

static void demoRunningMedian() {
    int count = readInt("Сколько элементов ввести для расчёта медианы: ");
    if (count < 0) {
        std::cout << "Количество не может быть отрицательным.\n";
        return;
    }

    WriteOnlyStream<int> output;
    output.Open();
    for (int i = 0; i < count; i++) {
        int value = readInt("  элемент: ");
        output.Write(value);
    }
    output.Close();

    ReadOnlyStream<int> input(const_cast<Sequence<int>*>(output.Data()));
    input.Open();
    RunningMedian<int> median(&input);

    for (int i = 0; i < count; i++) {
        median.ProcessNext();
        std::cout << "После " << i + 1 << " элементов медиана = "
                  << median.GetMedian() << "\n";
    }
    input.Close();
}

static void demoAlgorithms() {
    int data[] = {-2, -1, 0, 1, 2, 3};
    LazySequence<int> seq(data, 6);

    LazySequence<int>* positives = seq.Where(isPositive, 6);
    LazySequence<int>* squares = seq.Map<int>(squareInt);
    int sum = seq.Reduce<int>(sumInt, 0, 6);

    std::cout << "Исходная: -2, -1, 0, 1, 2, 3\n";
    std::cout << "Where(x > 0): ";
    for (int i = 0; i < positives->GetLength().Value(); i++) {
        std::cout << positives->Get(i);
        if (i + 1 < positives->GetLength().Value()) std::cout << ", ";
    }
    std::cout << "\nMap(square): ";
    for (int i = 0; i < squares->GetLength().Value(); i++) {
        std::cout << squares->Get(i);
        if (i + 1 < squares->GetLength().Value()) std::cout << ", ";
    }
    std::cout << "\nReduce(sum) = " << sum << "\n";

    delete positives;
    delete squares;
}

static void demoNaturalStream() {
    int seedData[] = {1};
    MutableArraySequence<int> seed(seedData, 1);
    LazySequence<int> naturals(nextNatural, &seed);
    ReadOnlyStream<int> stream(&naturals);
    stream.Open();

    int count = readInt("Сколько натуральных чисел прочитать из бесконечного потока: ");
    if (count < 0) {
        std::cout << "Количество не может быть отрицательным.\n";
        stream.Close();
        return;
    }

    for (int i = 0; i < count; i++) {
        std::cout << stream.Read();
        if (i + 1 < count) std::cout << ", ";
    }
    std::cout << "\nПозиция потока: " << stream.GetPosition() << "\n";
    stream.Close();
}

static void runStressTest() {
    const int count = 1000000;
    int seedData[] = {0};
    MutableArraySequence<int> seed(seedData, 1);
    LazySequence<int> naturals(nextNatural, &seed);
    ReadOnlyStream<int> stream(&naturals);
    stream.Open();
    RunningMedian<int> median(&stream);

    std::cout << "Стресс-тест: чтение " << count
              << " элементов и расчёт медианы...\n";

    std::clock_t start = std::clock();
    for (int i = 0; i < count; i++)
        median.ProcessNext();
    std::clock_t finish = std::clock();

    stream.Close();

    double seconds = static_cast<double>(finish - start) / CLOCKS_PER_SEC;
    std::cout << "Обработано элементов: " << median.GetCount() << "\n";
    std::cout << "Медиана: " << median.GetMedian() << "\n";
    std::cout << "Время: " << seconds << " сек.\n";
}

int main() {
    while (true) {
        std::cout << "\n=== Лабораторная работа №4 ===\n";
        std::cout << "LazySequence, Stream, онлайн-статистика\n\n";
        std::cout << "1. Запустить автоматические тесты\n";
        std::cout << "2. Демо LazySequence: числа Фибоначчи\n";
        std::cout << "3. Ручной ввод потока и статистика\n";
        std::cout << "4. Потоковый расчёт медианы\n";
        std::cout << "5. Демо Map / Where / Reduce\n";
        std::cout << "6. Бесконечная LazySequence как поток\n";
        std::cout << "7. Стресс-тест: 1 000 000 элементов и медиана\n";
        std::cout << "0. Выход\n";

        int choice = readInt("Выберите: ");
        try {
            if (choice == 0) break;
            if (choice == 1) runAllTests();
            else if (choice == 2) demoLazySequence();
            else if (choice == 3) demoStreamStats();
            else if (choice == 4) demoRunningMedian();
            else if (choice == 5) demoAlgorithms();
            else if (choice == 6) demoNaturalStream();
            else if (choice == 7) runStressTest();
            else std::cout << "Нет такого пункта.\n";
        } catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << "\n";
        }
    }
    return 0;
}
