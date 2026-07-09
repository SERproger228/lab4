#include "Hanoi.h"

HanoiTower::HanoiTower(const Disk* disks, int count, int startRod,
                       typename Stack<Disk>::Backing backing)
    : moves(nullptr), total(count) {
    if (count < 0)
        throw InvalidArgument("HanoiTower: count cannot be negative");
    if (count > 0 && disks == nullptr)
        throw InvalidArgument("HanoiTower: disks must not be null when count > 0");
    if (startRod < 0 || startRod > 2)
        throw InvalidArgument("HanoiTower: startRod must be 0..2");

    for (int i = 0; i < 3; i++)
        rods[i] = Stack<Disk>(backing);
    moves = new MutableArraySequence<Move>();

    Disk* sorted = count > 0 ? new Disk[count] : nullptr;
    for (int i = 0; i < count; i++)
        sorted[i] = disks[i];
    for (int i = 0; i < count - 1; i++) {
        int maxAt = i;
        for (int j = i + 1; j < count; j++)
            if (sorted[j].size > sorted[maxAt].size)
                maxAt = j;
        if (maxAt != i) {
            Disk tmp = sorted[i];
            sorted[i] = sorted[maxAt];
            sorted[maxAt] = tmp;
        }
    }
    for (int i = 0; i < count; i++)
        rods[startRod].Push(sorted[i]);
    delete[] sorted;
}

HanoiTower::~HanoiTower() {
    delete moves;
}

void HanoiTower::moveOne(int from, int to) {
    if (from < 0 || from > 2 || to < 0 || to > 2)
        throw InvalidArgument("HanoiTower: rod index must be 0..2");
    if (rods[from].IsEmpty())
        throw IndexOutOfRange("HanoiTower: source rod is empty");

    Disk top = rods[from].Top();
    if (!rods[to].IsEmpty() && top.size > rods[to].Top().size)
        throw InvalidArgument("HanoiTower: cannot place larger disk on smaller");

    rods[from].Pop();
    rods[to].Push(top);
    moves->Append(Move(from, to));
}

void HanoiTower::solveRec(int n, int from, int to, int aux) {
    if (n <= 0) return;
    solveRec(n - 1, from, aux, to);
    moveOne(from, to);
    solveRec(n - 1, aux, to, from);
}

int HanoiTower::Solve(int targetRod) {
    if (targetRod < 0 || targetRod > 2)
        throw InvalidArgument("HanoiTower: targetRod must be 0..2");

    int from = -1;
    for (int i = 0; i < 3; i++)
        if (rods[i].GetLength() == total) from = i;
    if (total > 0 && from == -1)
        throw InvalidArgument("HanoiTower: disks are scattered, cannot solve");

    int before = moves->GetLength();
    if (total > 0 && from != targetRod) {
        int aux = 3 - from - targetRod;
        solveRec(total, from, targetRod, aux);
    }
    return moves->GetLength() - before;
}

int HanoiTower::MovesCount() const {
    return moves->GetLength();
}

const Stack<Disk>& HanoiTower::Rod(int i) const {
    if (i < 0 || i > 2)
        throw InvalidArgument("HanoiTower: rod index must be 0..2");
    return rods[i];
}

int HanoiTower::RodHeight(int i) const {
    return Rod(i).GetLength();
}

bool HanoiTower::IsSolved(int targetRod) const {
    if (targetRod < 0 || targetRod > 2)
        throw InvalidArgument("HanoiTower: targetRod must be 0..2");
    for (int i = 0; i < 3; i++)
        if (i != targetRod && !rods[i].IsEmpty())
            return false;
    return rods[targetRod].GetLength() == total;
}
