#include <iostream>
#include <limits>
#include <string>
#include "Stream.h"
#include "tests.h"

static int squareInt(int x) { return x * x; }
static int timesTen(int x) { return x * 10; }
static bool isEven(int x) { return x % 2 == 0; }

static void printOrdinal(const Ordinal& value) {
    if (value.IsFinite()) {
        std::cout << value.GetFinite();
        return;
    }
    if (value.GetOmega() == 1) {
        std::cout << "omega";
    } else {
        std::cout << "omega*" << value.GetOmega();
    }
    if (value.GetFinite() > 0) {
        std::cout << "+" << value.GetFinite();
    }
}

static int readInt(const std::string& prompt) {
    while (true) {
        int value;
        std::cout << prompt;
        if (std::cin >> value) {
            return value;
        }
        if (std::cin.eof()) {
            throw InvalidArgument("Input stream ended");
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter an integer value.\n";
    }
}

static Ordinal readOrdinal(const std::string& name) {
    int omega = readInt(name + " omega coefficient: ");
    int finite = readInt(name + " finite part: ");
    if (omega < 0 || finite < 0) {
        throw InvalidArgument("Ordinal parts must be non-negative");
    }
    return Ordinal::From(omega, finite);
}

static void ordinalDemo() {
    Ordinal first = readOrdinal("First");
    Ordinal second = readOrdinal("Second");
    std::cout << "1. Add\n2. Subtract\n3. Infimum\n4. Supremum\n";
    int op = readInt("Operation: ");
    Ordinal result;
    if (op == 1) result = OrdinalAlgebra::Add(first, second);
    else if (op == 2) result = OrdinalAlgebra::Subtract(first, second);
    else if (op == 3) result = OrdinalAlgebra::Infimum(first, second);
    else if (op == 4) result = OrdinalAlgebra::Supremum(first, second);
    else throw InvalidArgument("Unknown ordinal operation");
    std::cout << "Result: ";
    printOrdinal(result);
    std::cout << "\n";
}

static void lazySequenceDemo() {
    int start = readInt("Arithmetic sequence start: ");
    int step = readInt("Arithmetic sequence step: ");
    int index = readInt("Get index: ");
    int takeCount = readInt("Take count: ");
    int skipCount = readInt("Skip count: ");
    if (index < 0) {
        throw InvalidArgument("Get index must be non-negative");
    }
    if (takeCount < 0) {
        throw InvalidArgument("Take count must be non-negative");
    }
    if (skipCount < 0) {
        throw InvalidArgument("Skip count must be non-negative");
    }

    LazySequence<int> sequence(new ArithmeticGenerator<int>(start, step), Ordinal::Omega());
    std::cout << "Materialized before Get: " << sequence.GetMaterializedCount() << "\n";
    std::cout << "Get(" << index << ") = " << sequence.Get(index) << "\n";
    std::cout << "Materialized after Get: " << sequence.GetMaterializedCount() << "\n";

    LazySequence<int>* taken = sequence.Take(takeCount);
    std::cout << "Take(" << takeCount << "): ";
    for (int i = 0; i < taken->GetLength(); i++) {
        std::cout << taken->Get(i) << " ";
    }
    std::cout << "\n";
    delete taken;

    LazySequence<int>* skipped = sequence.Skip(skipCount);
    std::cout << "Skip(" << skipCount << ").Get(0) = " << skipped->Get(0) << "\n";
    delete skipped;
}

static void lazyOperationsDemo() {
    int sourceData[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    LazySequence<int> source(sourceData, 11);
    LazySequence<int>* evens = source.Where(isEven);
    LazySequence<int>* squares = evens->Map<int>(squareInt);
    LazySequence<int>* firstFive = squares->Take(5);

    std::cout << "First five even squares: ";
    for (int i = 0; i < 5; i++) {
        std::cout << firstFive->Get(i) << " ";
    }
    std::cout << "\n";

    int data[] = {100, 200};
    LazySequence<int> finite(data, 2);
    LazySequence<int>* concat = firstFive->Concat(&finite);
    std::cout << "Concat first seven values: ";
    for (int i = 0; i < 7; i++) {
        std::cout << concat->Get(i) << " ";
    }
    std::cout << "\n";

    delete concat;
    delete firstFive;
    delete squares;
    delete evens;
}

static void streamDemo() {
    int data[] = {1, 2, 3};
    LazySequence<int> finite(data, 3);
    ReadOnlyStream<int> input(&finite);
    input.Open();
    std::cout << "ReadOnlyStream: ";
    while (!input.IsEndOfStream()) {
        std::cout << input.Read() << " ";
    }
    input.Close();
    std::cout << "\n";

    WriteOnlyStream<int> output;
    output.Open();
    output.Write(10);
    output.Write(20);
    output.Close();
    std::cout << "WriteOnlyStream wrote " << output.Data()->GetLength() << " items\n";
}

static void automaticDemo() {
    LazySequence<int> naturals(new ArithmeticGenerator<int>(0, 1), Ordinal::Omega());
    std::cout << "Materialized initially: " << naturals.GetMaterializedCount() << "\n";
    std::cout << "Get(10): " << naturals.Get(10) << "\n";
    std::cout << "Materialized after Get(10): " << naturals.GetMaterializedCount() << "\n";
    std::cout << "Get(3) again: " << naturals.Get(3) << "\n";
    std::cout << "Materialized after repeated old Get: " << naturals.GetMaterializedCount() << "\n";

    int finiteFilterData[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
                              10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    LazySequence<int> finiteFilterSource(finiteFilterData, 20);
    LazySequence<int>* evens = finiteFilterSource.Where(isEven);
    LazySequence<int>* transformed = evens->Map<int>(timesTen);
    LazySequence<int>* firstTen = transformed->Take(10);
    std::cout << "Where even, Map x10, Take 10: ";
    for (int i = 0; i < 10; i++) {
        std::cout << firstTen->Get(i) << " ";
    }
    std::cout << "\n";

    std::cout << "5 + omega = ";
    printOrdinal(Ordinal::Number(5) + Ordinal::Omega());
    std::cout << "\n";
    std::cout << "omega + 5 = ";
    printOrdinal(Ordinal::Omega() + Ordinal::Number(5));
    std::cout << "\n";
    std::cout << "(omega + 5) + omega = ";
    printOrdinal(Ordinal::From(1, 5) + Ordinal::Omega());
    std::cout << "\n";

    LazySequence<int> a(new ArithmeticGenerator<int>(0, 1), Ordinal::Omega());
    LazySequence<int> b(new ArithmeticGenerator<int>(100, 1), Ordinal::Omega());
    LazySequence<int>* concat = a.Concat(&b);
    std::cout << "A = 0,1,2,...; B = 100,101,102,...; C = A + B\n";
    std::cout << "length(C) = ";
    printOrdinal(concat->GetOrdinalLength());
    std::cout << "\n";
    std::cout << "C[5] = " << concat->Get(5) << "\n";
    std::cout << "C[omega+1] = " << concat->Get(Ordinal::From(1, 1)) << "\n";
    std::cout << "C[omega+5] = " << concat->Get(Ordinal::From(1, 5)) << "\n";

    LazySequence<int>* appended = a.Append(999);
    std::cout << "A.Append(999) length = ";
    printOrdinal(appended->GetOrdinalLength());
    std::cout << "\n";
    std::cout << "A.Append(999)[omega+1] = "
              << appended->Get(Ordinal::From(1, 1)) << "\n";
    delete appended;
    delete concat;

    ReadOnlyStream<int> input(firstTen);
    input.Open();
    std::cout << "Read through stream: ";
    while (!input.IsEndOfStream()) {
        std::cout << input.Read() << " ";
    }
    input.Close();
    std::cout << "\n";

    delete firstTen;
    delete transformed;
    delete evens;
}

static void menu() {
    while (true) {
        std::cout << "\n1. Ordinal demo\n"
                  << "2. LazySequence demo\n"
                  << "3. Lazy operations demo\n"
                  << "4. Stream demo\n"
                  << "5. Automatic tests/demo\n"
                  << "0. Exit\n";
        try {
            int choice = readInt("Choice: ");
            if (choice == 0) return;
            if (choice == 1) ordinalDemo();
            else if (choice == 2) lazySequenceDemo();
            else if (choice == 3) lazyOperationsDemo();
            else if (choice == 4) streamDemo();
            else if (choice == 5) {
                RunLab4Tests();
                automaticDemo();
            } else {
                std::cout << "Unknown menu item\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
            if (std::cin.eof()) {
                return;
            }
        }
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--test") {
        return RunLab4Tests() ? 0 : 1;
    }
    menu();
    return 0;
}
