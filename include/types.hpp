#pragma once
#include <vector>
#include <string>

struct Instance {
    std::vector<int> values;   // = "profit" dans le CSV
    std::vector<int> weights;
    int W = 0;
};

// Une instance avec ses métadonnées (lue depuis les CSV)
struct NamedInstance {
    std::string id;       // ex: KB000001
    std::string family;   // ex: uncorrelated
    int n = 0;
    int replicate = 0;
    Instance inst;
};

struct Result01 {
    long long value = 0;
    std::vector<int> chosen;
};

struct ResultFrac {
    double value = 0.0;
    std::vector<double> fraction;
};