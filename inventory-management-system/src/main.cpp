#include "inventory.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>

namespace {

int ask_int(const std::string& label, int minimum = 0) {
    for (;;) {
        std::cout << label;
        std::string text;

        if (!std::getline(std::cin, text)) {
            throw std::runtime_error("Input closed");
        }

        std::istringstream stream(text);
        long long value;
        char extra;

        if (
            stream >> value
            && !(stream >> extra)
            && value >= minimum
            && value <= std::numeric_limits<int>::max()
        ) {
            return static_cast<int>(value);
        }

        std::cout << "Please enter a valid whole number.\n";
    }
}

std::string ask_text(const std::string& label) {
    std::cout << label;
    std::string text;

    if (!std::getline(std::cin, text)) {
        throw std::runtime_error("Input closed");
    }

    return text;
}

std::int64_t ask_price() {
    for (;;) {
        std::string text = ask_text("Price in GBP (e.g. 12.50): ");
        auto dot = text.find('.');
        auto pounds = dot == std::string::npos ? text : text.substr(0, dot);
        auto pennies =
            dot == std::string::npos ? "" : text.substr(dot + 1);

        if (
            pounds.empty()
            || pounds.size() > 12
            || (
                dot != std::string::npos
                && (pennies.empty() || pennies.size() > 2)
            )
        ) {
            std::cout
                << "Enter a non-negative price with up to two decimal places.\n";
            continue;
        }

        auto digits = [](const std::string& s) {
            for (unsigned char c : s) {
                if (c < '0' || c > '9') {
                    return false;
                }
            }

            return true;
        };

        if (!digits(pounds) || !digits(pennies)) {
            std::cout << "Invalid price.\n";
            continue;
        }

        try {
            auto whole = std::stoll(pounds);
            return whole * 100
                + (
                    pennies.empty()
                        ? 0
                        : (
                            pennies.size() == 1
                                ? (pennies[0] - '0') * 10
                                : std::stoi(pennies)
                        )
                );
        } catch (...) {
            std::cout << "Price is too large.\n";
        }
    }
}

void print_products(const std::vector<Product>& products) {
    if (products.empty()) {
        std::cout << "No matching products.\n";
        return;
    }

    std::cout
        << std::left
        << std::setw(8) << "ID"
        << std::setw(28) << "Name"
        << std::setw(12) << "Quantity"
        << std::setw(13) << "Price GBP"
        << "Reorder at\n";

    for (const auto& p : products) {
        std::cout
            << std::left
            << std::setw(8) << p.id
            << std::setw(28) << p.name.substr(0, 26)
            << std::setw(12) << p.quantity
            << std::setw(13)
            << (
                std::to_string(p.price_pence / 100)
                + "."
                + (p.price_pence % 100 < 10 ? "0" : "")
                + std::to_string(p.price_pence % 100)
            )
            << p.reorder_level << '\n';
    }
}

}

int main() {
    const std::filesystem::path data = "inventory.tsv";
    Inventory inventory;

    try {
        inventory.load(data);
    } catch (const std::exception& e) {
        std::cerr
            << "Could not load inventory: " << e.what()
            << "\nNo changes will be made.\n";
        return 1;
    }

    std::cout << "\n=== Inventory Management System ===\n";

    try {
        for (;;) {
            std::cout
                << "\n1. Add product\n2. View products\n"
                << "3. Search products\n4. Restock product\n"
                << "5. Sell product\n6. Edit product\n"
                << "7. Remove product\n8. Low-stock report\n"
                << "9. Inventory value\n0. Exit\n";

            int choice = ask_int("Choose (0-9): ");

            if (choice == 0) {
                break;
            }

            bool changed = false;

            if (choice == 1) {
                int id = ask_int("Product ID: ", 1);
                auto name = ask_text("Product name: ");
                auto qty = ask_int("Starting quantity: ");
                auto price = ask_price();
                auto reorder = ask_int("Low-stock threshold: ");
                changed = inventory.add({id, name, qty, price, reorder});
            } else if (choice == 2) {
                print_products(inventory.all());
            } else if (choice == 3) {
                print_products(inventory.search(ask_text("Search name: ")));
            } else if (choice == 4) {
                changed = inventory.restock(
                    ask_int("Product ID: ", 1),
                    ask_int("Units to add: ", 1)
                );
            } else if (choice == 5) {
                changed = inventory.sell(
                    ask_int("Product ID: ", 1),
                    ask_int("Units to sell: ", 1)
                );
            } else if (choice == 6) {
                int id = ask_int("Product ID: ", 1);
                auto name = ask_text("New name: ");
                auto price = ask_price();
                auto reorder = ask_int("New low-stock threshold: ");
                changed = inventory.update(id, name, price, reorder);
            } else if (choice == 7) {
                changed = inventory.remove(ask_int("Product ID: ", 1));
            } else if (choice == 8) {
                print_products(inventory.low_stock());
            } else if (choice == 9) {
                auto pennies = inventory.total_value_pence();
                std::cout
                    << "Inventory value: GBP "
                    << pennies / 100 << '.'
                    << std::setfill('0') << std::setw(2) << pennies % 100
                    << std::setfill(' ') << '\n';
            } else {
                std::cout << "Unknown option.\n";
                continue;
            }

            if (
                choice == 1
                || choice == 4
                || choice == 5
                || choice == 6
                || choice == 7
            ) {
                if (changed) {
                    inventory.save(data);
                    std::cout << "Success! Inventory saved.\n";
                } else {
                    std::cout
                        << "No changes made "
                        << "(check ID, values or stock availability).\n";
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    std::cout << "Goodbye!\n";
}
