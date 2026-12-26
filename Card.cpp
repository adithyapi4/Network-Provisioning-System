#include "Card.h"

#include <iostream>
#include <string>
#include <chrono>
#include <ctime>
#include <thread>
#include <cctype>
#include <algorithm>
#include "Payment.h"

bool Card::isValidCVV(const std::string &cvv)
{
    if (cvv.length() != 3 && cvv.length() != 4)
    {
        return false;
    }

    if (!std::all_of(cvv.begin(), cvv.end(), [](unsigned char c) { return std::isdigit(c);}))
    {
        return false;
    }

    return true;
}

void Card::get_payment_details()
{
    std::cout << "Enter your card number: ";
    std::cin >> card_no;
    std::cout << "Enter the expiry: ";
    std::cin >> expiry;
    std::cout << "Enter cardholder's name: ";
    std::getline(std::cin >> std::ws, card_holder_name);

    validate_card_details();
}

void Card::validate_card_details()
{
    validity = true;
    int i{};
    unsigned int card_no_sum{};
    int card_no_int[20]{};
    const auto now = std::chrono::system_clock::now();
    const std::time_t currentTime = std::chrono::system_clock::to_time_t(now);
    const std::tm *localTime = std::localtime(&currentTime);
    const int MM = localTime->tm_mon + 1;
    const int YY = (localTime->tm_year + 1900) % 100;

    if ((card_no.length() > 19) || (card_no.length() < 12))
    {
        validity = false;
        return;
    }

    if (expiry.length() != 5 || expiry[2] != '/')
    {
        validity = false;
        return;
    }

    if (!(std::isdigit(static_cast<unsigned char>(expiry[0])) && 
          std::isdigit(static_cast<unsigned char>(expiry[1])) && 
          std::isdigit(static_cast<unsigned char>(expiry[3])) && 
          std::isdigit(static_cast<unsigned char>(expiry[4]))))
    {
        validity = false;
        return;
    }

    const int card_MM = ((expiry[0] - '0') * 10) + (expiry[1] - '0');
    const int card_YY = ((expiry[3] - '0') * 10) + (expiry[4] - '0');

    if (!((card_MM > 0) && (card_MM < 13)))
    {
        validity = false;
        return;
    }

    if (!((card_YY >= 0) && (card_YY < 100)))
    {
        validity = false;
        return;
    }

    if (card_YY == YY)
    {
        if (card_MM < MM)
        {
            validity = false;
            return;
        }
    }
    else if (card_YY < YY)
    {
        validity = false;
        return;
    }

    for (char c : card_no)
    {
        int digit = (c - '0');
        if (!((digit >= 0) && (digit <= 9)))
        {
            validity = false;
            return;
        }
        card_no_int[i++] = digit;
    }

    for (int j = i - 2; j >= 0; j -= 2)
    {
        card_no_int[j] *= 2;
        if (card_no_int[j] > 9)
        {
            card_no_int[j] -= 9;
        }
    }

    for (--i; i >= 0; i--)
    {
        card_no_sum += card_no_int[i];
    }

    if ((card_no_sum % 10) != 0)
    {
        validity = false;
        return;
    }
}

bool Card::make_payment()
{
    if (!validity)
    {
        return false;
    }

    std::cout << "Enter the CVV: ";
    std::cin >> cvv;

    if (!isValidCVV(cvv))
    {
        std::cout << "Invalid CVV!" << std::endl;
        return false;
    }

    std::cout << "Please wait while we process your transaction..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(2));
    std::cout << "Transaction Successful!" << std::endl;
    return true;
}
