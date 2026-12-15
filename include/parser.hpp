#pragma once
#include "types.hpp"
#include <string>
#include <vector>

// Lit instances_*.csv et items_*.csv et renvoie toutes les instances.
std::vector<NamedInstance> parseDataset(const std::string& instancesCsv,
                                        const std::string& itemsCsv);

// Raccourci : donne le dossier (ex: data/knapsack_dataset_students/knapsack_n0010)
// et le n (ex: "n0010"). Les noms des deux CSV sont construits automatiquement.
std::vector<NamedInstance> parseFolder(const std::string& folder,
                                       const std::string& tag);