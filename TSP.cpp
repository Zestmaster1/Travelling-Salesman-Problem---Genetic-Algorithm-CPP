#include <raylib.h>
#include <cstdint>
#include <random>
#include <vector>
#include <cmath>
#include <iostream>
#include <utility>
#include <algorithm>
#include <string>

const int worldWidth = 500;
const int worldHeight = 500;
const int worldMargin = 25;

const int cityCount = 40;
const int popSize = 250;

const uint8_t k = 3; // tournament size
const float mutationRate = 0.5;

const int stepsPerSec = 30; // 0 for max speed
const bool drawAll = true; // draw population vs just the best individual
const bool logStats = true; // log best individual & stagnation
const float opacity = 0.015f; // opacity of paths

static std::random_device rd;
static uint64_t seed = (uint64_t(rd()) << 32) + rd();

uint64_t xorshift64() {
  static uint64_t state = seed == 0 ? 1 : seed;
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return state;
}

float getRandom() {
  static float maxV = static_cast<float>(1ULL << 24);
  return static_cast<float>(xorshift64() >> 40) / maxV;
}

int randomPos(int length) {
  return static_cast<int>(getRandom() * length);
}

// precomputed distances
float distances[cityCount][cityCount];

struct City {
  float x = worldMargin + getRandom() * (worldWidth - 2 * worldMargin);
  float y = worldMargin + getRandom() * (worldHeight - 2 * worldMargin);
};

struct Path {
  float totalDist = 0;
  uint16_t order[cityCount + 1];

  Path(uint16_t initOrder[cityCount + 1]) {
    for (uint16_t i = 0; i < cityCount + 1; i++) {
      this->order[i] = initOrder[i];
    }

    this->getTotalDist();
  }

  void getTotalDist() {
    this->totalDist = 0;
    for (uint16_t i = 1; i < cityCount + 1; i++) {
      this->totalDist += distances
        [this->order[i - 1]][this->order[i]];
    }
  }
};

std::vector<City> cities;
std::vector<Path> population;
std::vector<Path> newPop;

Path *tournament() {
  Path *best = &population[randomPos(population.size())];

  for (int i = 0; i < k - 1; i++) {
    Path &ind = population[randomPos(population.size())];
    if (best->totalDist > ind.totalDist) best = &ind;
  }

  return best;
}

int stagnation = 0;
Path *lastBest; // track last best individual
float bestDist;
// reused array to check for repeats on crossover
bool has[cityCount];

void step() {
  while (newPop.size() < popSize - 1) {
    // clear has vector
    for (int i = 0; i < cityCount; i ++) has[i] = false;

    // crossover
    Path *parent1 = tournament();
    Path *parent2 = tournament();

    uint16_t childOrder[cityCount + 1];
    childOrder[cityCount] = 0;

    uint16_t crossoverPoint = 1 + randomPos(cityCount);

    for (uint16_t i = 0; i < crossoverPoint; i++) {
      childOrder[i] = parent1->order[i];
      has[parent1->order[i]] = true;
    }

    uint16_t pos = crossoverPoint;

    for (uint16_t i = 1; i < cityCount; i++) {
      if (!has[parent2->order[i]]) {
        childOrder[pos] = parent2->order[i];
        pos++;
      }
    }

    if (getRandom() < mutationRate) {
      switch (randomPos(4)) {
        uint16_t a, b;

        case 0: {
            // swap mutation
            a = 1 + randomPos(cityCount - 1);
            b = 1 + randomPos(cityCount - 1);
            std::swap(childOrder[a], childOrder[b]);
          }
          break;

        case 1: {
            // inversion mutation
            a = 1 + randomPos(cityCount - 1);
            b = 1 + randomPos(cityCount - 1);

            if (b < a) std::swap(a, b);

            // std::vector<int> reversedPath;

            // for (int i = b; i >= a; i--) {
            //   reversedPath.push_back(child.order[i]);
            // }

            // for (int i = a; i <= b; i++) {
            //   child.order[i] = reversedPath[i - a];
            // }

            std::reverse(childOrder + a, childOrder + b + 1);
          }
          break;

        case 2: {
            // translocation mutation
            uint16_t c = 1 + randomPos(cityCount - 1);
            uint16_t loc = 1 + randomPos(cityCount - 1);

            if (loc > c) {
              std::rotate(
                childOrder + c,
                childOrder + c + 1,
                childOrder + loc + 1
              );
            } else if (loc < c) {
              std::rotate(
                childOrder + loc,
                childOrder + c,
                childOrder + c + 1
              );
            }
          }
          break;

        case 3: {
            // cyclic shift mutation
            uint16_t shiftSize = 1 + randomPos(cityCount - 2);
            uint16_t segment[cityCount];

            // load segment
            for (uint16_t i = 0; i < shiftSize; i++) {
              segment[i] = childOrder[i + 1];
            }

            // shift order
            for (uint16_t i = shiftSize + 1; i < cityCount; i++) {
              childOrder[i - shiftSize] = childOrder[i];
            }

            // add segment back
            for (uint16_t i = 0; i < shiftSize; i++) {
              childOrder[cityCount - shiftSize + i] = segment[i];
            }
          }
          break;
      }
    }

    newPop.emplace_back(childOrder);
  }

  // find best
  lastBest = &population.back();
  bool changed = false;
  for (Path &p : population) {
    if (p.totalDist < lastBest->totalDist) {
      lastBest = &p;
      changed = true;
    }
  }

  bestDist = lastBest->totalDist;

  newPop.push_back(std::move(*lastBest));
  population = std::move(newPop);
  newPop.clear();

  if (changed) {
    stagnation = 0;
  } else stagnation++;
}

void render() {
  BeginDrawing();
  ClearBackground(BLACK);

  static uint16_t start = drawAll ? 0 : popSize - 1;
  static Color pathColor = drawAll ? Fade(WHITE, opacity) : WHITE;

  // draw paths
  for (uint16_t i = start; i < popSize; i++) {
    const Path &p = population[i];

    for (uint16_t j = 1; j < cityCount + 1; j++) {
      DrawLine(
        cities[p.order[j]].x,
        cities[p.order[j]].y,
        cities[p.order[j - 1]].x,
        cities[p.order[j - 1]].y,
        pathColor
      );
    }
  }

  // draw cities
  for (int16_t i = cityCount - 1; i >= 0; i--) {
    Color cityColor = i == 0 ? GREEN : RED;
    DrawCircle(cities[i].x, cities[i].y, 5, cityColor);
  }

  EndDrawing();
}

void initDistances() {
  for (uint16_t i = 0; i < cityCount; i++) {
    for (uint16_t j = i + 1; j < cityCount; j++) {
      float dx = cities[i].x - cities[j].x;
      float dy = cities[i].y - cities[j].y;
      float dist = std::sqrt(dx * dx + dy * dy);

      distances[i][j] = dist;
      distances[j][i] = dist;
    }
  }
}

int main() {
  // reserve memory for global vectors
  cities.reserve(cityCount);
  population.reserve(popSize);
  newPop.reserve(popSize);

  // initialize cities
  for (uint16_t i = 0; i < cityCount; i++) {
    cities.push_back(City());
  }

  // precompute city distances
  initDistances();

  // initialize population
  for (uint16_t i = 0; i < popSize; i++) {
    uint16_t order[cityCount + 1];
    order[cityCount] = 0;
    for (uint16_t j = 0; j < cityCount; j++) order[j] = j;

    // shuffle order
    for (uint16_t j = 1; j < cityCount; j++) {
      int a = 1 + randomPos(j);
      std::swap(order[a], order[j]);
    }

    population.emplace_back(order);
  }

  InitWindow(worldWidth, worldHeight, "");
  SetTargetFPS(stepsPerSec);

  uint16_t counter = 0;
  std::string output;

  // sim loop
  while(!WindowShouldClose()) {
    step();
    render();
    
    // log stats to terminal
    if (logStats) {
      counter++;
      output += "Best distance: " + std::to_string(bestDist) + "\t";
      output += "Stagnation: " + std::to_string(stagnation) + "\n";

      if (counter >= 10) {
        counter = 0;

        std::cout << output;
        output = "";
      }
    }

    // if (stagnation >= 2500) CloseWindow();
  }

  CloseWindow();
  std::cout << "\n" << "Seed: " << std::to_string(seed) << "\n\n";
  return 0;
}
