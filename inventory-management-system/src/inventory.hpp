#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>

struct Product {
    int id;
    std::string name;
    int quantity;
    std::int64_t price_pence;
    int reorder_level;
};

class Inventory {
public:
    bool add(const Product& product);
    bool remove(int id);
    bool update(int id, const std::string& name, std::int64_t price_pence, int reorder_level);
    bool restock(int id, int quantity);
    bool sell(int id, int quantity);
    const Product* find(int id) const;
    std::vector<Product> search(const std::string& query) const;
    std::vector<Product> low_stock() const;
    const std::vector<Product>& all() const { return products_; }
    std::int64_t total_value_pence() const;
    void save(const std::filesystem::path& path) const;
    void load(const std::filesystem::path& path);
private:
    std::vector<Product> products_;
};
