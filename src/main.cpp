#include <iostream>
#include <cstring>
#include <string>
#include <vector>
#include "parser.hpp"
#include "greedy.hpp"

static void runAll(const Instance& inst, const std::string& name) {
    std::cout << "== " << name << " (n=" << inst.values.size()
              << ", W=" << inst.W << ")\n";
    std::cout << "MaxValue : " << greedyFractional(inst, Strategy::MaxValue).value << "\n";
    std::cout << "MinWeight: " << greedyFractional(inst, Strategy::MinWeight).value << "\n";
    std::cout << "MaxRatio : " << greedyFractional(inst, Strategy::MaxRatio).value << "\n";
}

int main(int argc, char** argv) {
    // Test sur les deux contre-exemples
    if (argc >= 2 && std::strcmp(argv[1], "--selftest") == 0) {
        Instance a;
        a.W = 10; a.values = {10, 6, 6}; a.weights = {10, 1, 1};
        runAll(a, "counter-example 1");
        Instance b;
        b.W = 10; b.values = {1, 100}; b.weights = {1, 10};
        runAll(b, "counter-example 2");
        return 0;
    }

    if (argc < 3) {
        std::cerr << "Usage: knapsack <dossier> <tag>\n"
                  << "  ex: knapsack data/knapsack_dataset_students/knapsack_n0010 n0010\n"
                  << "      knapsack --selftest\n";
        return 1;
    }

    std::vector<NamedInstance> all = parseFolder(argv[1], argv[2]);
    std::cout << all.size() << " instances lues\n";

    // Les 3 premieres instances en detail
    for (size_t i = 0; i < all.size() && i < 3; ++i)
        runAll(all[i].inst, all[i].id + " [" + all[i].family + "]");

    // Verification sur TOUTES les instances : MaxRatio ne doit jamais etre battu
    int bad = 0;
    double sumV = 0, sumW = 0, sumR = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        const Instance& in = all[i].inst;
        double v = greedyFractional(in, Strategy::MaxValue).value;
        double w = greedyFractional(in, Strategy::MinWeight).value;
        double r = greedyFractional(in, Strategy::MaxRatio).value;
        if (r + 1e-9 < v || r + 1e-9 < w) {
            ++bad;
            std::cout << "PROBLEME sur " << all[i].id << "\n";
        }
        sumV += v; sumW += w; sumR += r;
    }
    std::cout << "\nInstances ou MaxRatio est battu : " << bad << " (doit etre 0)\n";
    std::cout << "Moyennes -> MaxValue: " << sumV / all.size()
              << "  MinWeight: " << sumW / all.size()
              << "  MaxRatio: " << sumR / all.size() << "\n";
    return 0;
}