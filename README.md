# Travelling Salesman Problem - Genetic Algorithm

(requires raylib)

A genetic algorithm evolves ordered routes visiting every point once, optimizing for shortest total distance. Each route is a permutation, starting and ending at index 0.

Details

- Generates random cities on the map (most red, one green being the home city).
- Generates a randomized population of paths visiting every point once.
- Population evolves increasingly shorter paths.
- Global variables may be tuned.

Evolution

- Tournament selection.
- One-cut permutation crossover.
- Random index swap mutation + 2opt mutation + translocation mutation + cyclic shift mutation, random chance of either.
- Elitism, best route always copied each generation.
