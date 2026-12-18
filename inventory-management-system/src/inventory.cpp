#include "inventory.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <sstream>

namespace {

bool valid(const Product& p) {
    return p.id > 0
        && !p.name.empty()
        && p.name.size() <= 100
        && p.quantity >= 0
        && p.price_pence >= 0
        && p.reorder_level >= 0
        && p.name.find('\t') == std::string::npos
        && p.name.find('\n') == std::string::npos
        && p.name.find('\r') == std::string::npos;
}

std::string lower(std::string value) {
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    return value;
}

}

bool Inventory::add(const Product& p) {
    if (!valid(p) || find(p.id)) {
        return false;
    }

    products_.push_back(p);
    return true;
}

bool Inventory::remove(int id) {
    auto it = std::find_if(
        products_.begin(),
        products_.end(),
        [id](const Product& p) {
            return p.id == id;
        }
    );

    if (it == products_.end()) {
        return false;
    }

    products_.erase(it);
    return true;
}

bool Inventory::update(
    int id,
    const std::string& name,
    std::int64_t price,
    int reorder
) {
    for (auto& p : products_) {
        if (p.id == id) {
            Product candidate = p;
            candidate.name = name;
            candidate.price_pence = price;
            candidate.reorder_level = reorder;

            if (!valid(candidate)) {
                return false;
            }

            p = candidate;
            return true;
        }
    }

    return false;
}

bool Inventory::restock(int id, int quantity) {
    if (quantity <= 0) {
        return false;
    }

    for (auto& p : products_) {
        if (p.id == id) {
            if (p.quantity > std::numeric_limits<int>::max() - quantity) {
                return false;
            }

            p.quantity += quantity;
            return true;
        }
    }

    return false;
}

bool Inventory::sell(int id, int quantity) {
    if (quantity <= 0) {
        return false;
    }

    for (auto& p : products_) {
        if (p.id == id) {
            if (p.quantity < quantity) {
                return false;
            }

            p.quantity -= quantity;
            return true;
        }
    }

    return false;
}

const Product* Inventory::find(int id) const {
    for (const auto& p : products_) {
        if (p.id == id) {
            return &p;
        }
    }

    return nullptr;
}

std::vector<Product> Inventory::search(const std::string& query) const {
    std::vector<Product> result;
    const auto needle = lower(query);

    for (const auto& p : products_) {
        if (lower(p.name).find(needle) != std::string::npos) {
            result.push_back(p);
        }
    }

    return result;
}

std::vector<Product> Inventory::low_stock() const {
    std::vector<Product> result;

    for (const auto& p : products_) {
        if (p.quantity <= p.reorder_level) {
            result.push_back(p);
        }
    }

    return result;
}

std::int64_t Inventory::total_value_pence() const {
    std::int64_t total = 0;

    for (const auto& p : products_) {
        if (
            p.quantity
            && p.price_pence
                > (std::numeric_limits<std::int64_t>::max() - total)
                    / p.quantity
        ) {
            throw std::overflow_error("Inventory value is too large");
        }

        total += p.price_pence * p.quantity;
    }

    return total;
}

void Inventory::save(const std::filesystem::path& path) const {
    std::ofstream out(path, std::ios::trunc);

    if (!out) {
        throw std::runtime_error("Could not open data file for writing");
    }

    out << "INVENTORY_V1\n";

    for (const auto& p : products_) {
        out
            << p.id << '\t'
            << p.name << '\t'
            << p.quantity << '\t'
            << p.price_pence << '\t'
            << p.reorder_level << '\n';
    }

    out.flush();

    if (!out) {
        throw std::runtime_error("Failed to save inventory");
    }
}

void Inventory::load(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        products_.clear();
        return;
    }

    std::ifstream in(path);

    if (!in) {
        throw std::runtime_error("Could not open inventory data file");
    }

    std::string line;

    if (!std::getline(in, line) || line != "INVENTORY_V1") {
        throw std::runtime_error("Invalid inventory file header");
    }

    Inventory loaded;

    while (std::getline(in, line)) {
        std::istringstream row(line);
        std::string fields[5];

        for (auto& field : fields) {
            if (!std::getline(row, field, '\t')) {
                throw std::runtime_error("Invalid inventory row");
            }
        }

        if (row.rdbuf()->in_avail() != 0) {
            throw std::runtime_error("Unexpected inventory fields");
        }

        try {
            std::size_t pos = 0;
            auto number = [&](const std::string& s) -> long long {
                auto n = std::stoll(s, &pos);

                if (pos != s.size()) {
                    throw std::runtime_error("Invalid numeric field");
                }

                return n;
            };
            auto id = number(fields[0]);
            auto qty = number(fields[2]);
            auto price = number(fields[3]);
            auto reorder = number(fields[4]);

            if (
                id > std::numeric_limits<int>::max()
                || qty > std::numeric_limits<int>::max()
                || reorder > std::numeric_limits<int>::max()
                || id < 1
                || qty < 0
                || price < 0
                || reorder < 0
                || !loaded.add({
                    static_cast<int>(id),
                    fields[1],
                    static_cast<int>(qty),
                    price,
                    static_cast<int>(reorder),
                })
            ) {
                throw std::runtime_error("Invalid or duplicate product");
            }
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid inventory data row");
        }
    }

    if (!in.eof()) {
        throw std::runtime_error("Error reading inventory file");
    }

    products_ = std::move(loaded.products_);
}
