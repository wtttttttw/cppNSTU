#include "MapGenerator.cpp"
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

static int readInt(const string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= minVal && value <= maxVal)
            return value;
        cout << "Ошибка! Введите целое число от " << minVal
             << " до " << maxVal << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

int main() {
    cout << "=== Генератор карты мира (шум Перлина) ===\n\n";

    int width  = readInt("Ширина карты (10..200): ", 10, 200);
    int height = readInt("Высота карты (10..100): ", 10, 100);

    cout << "\n1 — случайный seed\n2 — задать seed вручную\n";
    int mode = readInt("Выбор: ", 1, 2);

    unsigned seed;
    auto& gen = MapGenerator::getInstance();
    if (mode == 1) {
        seed = gen.randomSeed();
        cout << "Сгенерирован seed: " << seed << '\n';
    } else {
        cout << "Введите seed: ";
        cin >> seed;
    }

    auto map = gen.createMap(width, height, seed);
    map->draw();
    map->printLegend();
    map->printStatistics();

    cout << "\n=== Демонстрация полиморфизма ===\n";
    vector<shared_ptr<Terrain>> demos = {
        make_shared<Water>(),
        make_shared<Forest>(),
        make_shared<Mountain>(),
        make_shared<Desert>(),
        make_shared<Plain>(),
        make_shared<Swamp>()
    };
    for (auto& t : demos) {
        cout << "  '" << t->getSymbol() << "' -> "
             << t->getDescription()
             << (t->isWater() ? " [вода]" : "") << '\n';
    }

    return 0;
}
