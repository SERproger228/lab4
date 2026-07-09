#pragma once
#include <string>
#include "Stack.h"
#include "Sequence.h"
#include "ArraySequence.h"
#include "exceptions.h"


struct Disk {
    int size;
    std::string color;
    std::string shape;

    Disk() : size(0), color(""), shape("кольцо") {}
    explicit Disk(int size, std::string color = "", std::string shape = "кольцо")
        : size(size), color(color), shape(shape) {}
};

struct Move {
    int from;
    int to;
    Move() : from(0), to(0) {}
    Move(int from, int to) : from(from), to(to) {}
};

class HanoiTower {
    Stack<Disk> rods[3];
    Sequence<Move>* moves;
    int total;

    void moveOne(int from, int to);

    void solveRec(int n, int from, int to, int aux);

public:
    HanoiTower(const Disk* disks, int count, int startRod = 0,
               typename Stack<Disk>::Backing backing = Stack<Disk>::Backing::List);
    ~HanoiTower();

    HanoiTower(const HanoiTower&) = delete;
    HanoiTower& operator=(const HanoiTower&) = delete;

    int Solve(int targetRod);

    int MovesCount() const;
    const Sequence<Move>* MovesLog() const { return moves; }

    const Stack<Disk>& Rod(int i) const;
    int RodHeight(int i) const;
    bool IsSolved(int targetRod) const;
};
