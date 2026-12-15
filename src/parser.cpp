#include "parser.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

static std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cell;
    std::stringstream ss(line);
    while (std::getline(ss, cell, ',')) {
        if (!cell.empty() && cell.back() == '\r') cell.pop_back(); // fichiers Windows
        out.push_back(cell);
    }
    if (!line.empty() && line.back() == ',') out.push_back("");
    return out;
}

std::vector<NamedInstance> parseDataset(const std::string& instancesCsv,
                                        const std::string& itemsCsv) {
    std::vector<NamedInstance> result;
    std::unordered_map<std::string, size_t> indexOf;  // id -> position dans result

    // 1) instances : instance_id,family,n,replicate,capacity
    {
        std::ifstream f(instancesCsv.c_str());
        if (!f) throw std::runtime_error("Cannot open " + instancesCsv);
        std::string line;
        std::getline(f, line);                         // en-tete
        while (std::getline(f, line)) {
            if (line.empty() || line == "\r") continue;
            std::vector<std::string> c = splitCsv(line);
            if (c.size() < 5) throw std::runtime_error("Bad line in " + instancesCsv);
            NamedInstance ni;
            ni.id = c[0];
            ni.family = c[1];
            ni.n = std::stoi(c[2]);
            ni.replicate = std::stoi(c[3]);
            ni.inst.W = std::stoi(c[4]);
            ni.inst.values.reserve(ni.n);
            ni.inst.weights.reserve(ni.n);
            indexOf[ni.id] = result.size();
            result.push_back(ni);
        }
    }

    // 2) items : instance_id,item_index,weight,profit
    {
        std::ifstream f(itemsCsv.c_str());
        if (!f) throw std::runtime_error("Cannot open " + itemsCsv);
        std::string line;
        std::getline(f, line);                         // en-tete
        while (std::getline(f, line)) {
            if (line.empty() || line == "\r") continue;
            std::vector<std::string> c = splitCsv(line);
            if (c.size() < 4) throw std::runtime_error("Bad line in " + itemsCsv);
            auto it = indexOf.find(c[0]);
            if (it == indexOf.end())
                throw std::runtime_error("Unknown instance_id " + c[0]);
            Instance& inst = result[it->second].inst;
            inst.weights.push_back(std::stoi(c[2]));   // weight
            inst.values.push_back(std::stoi(c[3]));    // profit
        }
    }

    // 3) verification : le nombre d'objets lus doit etre egal a n
    for (size_t i = 0; i < result.size(); ++i) {
        if ((int)result[i].inst.values.size() != result[i].n)
            throw std::runtime_error("Wrong item count for " + result[i].id);
    }
    return result;
}

std::vector<NamedInstance> parseFolder(const std::string& folder,
                                       const std::string& tag) {
    return parseDataset(folder + "/instances_" + tag + ".csv",
                        folder + "/items_" + tag + ".csv");
}