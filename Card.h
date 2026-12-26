#ifndef CARD_H
#define CARD_H

#include <string>
#include "Payment.h"

class Card : public Payment
{
private:
    std::string card_no;
    std::string expiry;
    std::string card_holder_name;
    std::string cvv;
    bool validity{true};

    void validate_card_details();
    static bool isValidCVV(const std::string &cvv);

public:
    void get_payment_details() override;
    bool make_payment() override;
};

#endif
