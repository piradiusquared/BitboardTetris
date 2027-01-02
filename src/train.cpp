#include "engine.h"

#include <iostream>

int main() {
    constexpr uint64_t seed = 1;
    GameState state;
    state.bagRng.init(seed);
    fill_bag_tetrio(state);

    for (PieceType piece : state.bag) {
        std::cout << piece << '\n';
    }
}
