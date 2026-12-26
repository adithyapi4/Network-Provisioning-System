#ifndef COMMON_H
#define COMMON_H

#include <string>

std::string hash_gen(const std::string &data);
std::string xor_encrypt(const std::string &data);
std::string xor_decrypt(const std::string &encrypted_data);
int generate_random_no(int digits);
bool isNumber(const std::string &str);

#endif
