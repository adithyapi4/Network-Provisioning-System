#include "common.h"

#include <iostream>
#include <string>
#include <random>
#include <cmath>
#include <cctype>
#include <stdexcept>

static std::string get_key()
{
    static std::string key{};

    if (!key.empty())
        return key;

    std::cout << "Enter key: ";
    std::getline(std::cin >> std::ws, key);

    if (key.empty())
    {
        throw "Empty key not allowed!";
    }

    return key;
}

std::string hash_gen(const std::string &data)
{
    unsigned long hash = 5381;
    for (char c : data)
        hash = ((hash << 5) + hash) + c;
    return std::to_string(hash);
}

std::string xor_encrypt(const std::string &data)
{
    std::string key = get_key();
    std::string encrypted_data{};
    unsigned int i{0};

    for (char c : data)
    {
        encrypted_data += c ^ key[i % key.size()];
        i++;
    }

    return encrypted_data;
}

std::string xor_decrypt(const std::string &encrypted_data)
{
    std::string key = get_key();
    std::string data{};
    unsigned int i{0};

    for (char c : encrypted_data)
    {
        data += c ^ key[i % key.size()];
        i++;
    }

    return data;
}

int generate_random_no(int digits)
{
    if (digits <= 0)
    {
        throw std::logic_error("Digits cannot be negative or zero!");
    }

    int start = 1;
    for (int i = 1; i < digits; ++i)
    {
        start *= 10;
    }
    int end = start * 10 - 1;

    std::random_device rd;
    static std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<> distrib(start, end);
    int random_number = distrib(gen);

    return random_number;
}

bool isNumber(const std::string &str)
{
    if (str.empty())
    {
        return false;
    }

    for (char c : str)
    {
        if (std::isdigit(static_cast<unsigned char>(c)) == 0)
        {
            return false;
        }
    }
    return true;
}
