#include "customer_utils.h"

#include <iostream>
#include <string>
#include "Customer.h"
#include "Database.h"
#include "Payment.h"
#include "Card.h"
#include "DatabaseError.h"

void prompt_customer_details(Customer *&new_customer)
{
    std::string name;
    std::string pincode;
    std::string aadhaar;
    std::string email;

    std::cout << "Enter the following details: " << std::endl;
    std::cout << "Name as per Government ID.: ";
    std::getline(std::cin >> std::ws, name);
    std::cout << "PIN code: ";
    std::cin >> pincode;
    std::cout << "Aadhaar Number: ";
    std::cin >> aadhaar;
    std::cout << "Email Address: ";
    std::cin >> email;

    new_customer = new Customer(name, pincode, aadhaar, email);
}

void payment_failure_message(const Customer &new_customer)
{
    std::cout << "Transaction Failed! Your request will be submitted only upon successful payment\n";
    std::cout << "CRN: " << new_customer.get_crn() << "\n";
    std::cout << "You can retry the payment using the given CRN" << "\n";
}

void payment_success_message(const Customer &new_customer, Database &db)
{
    std::cout << "CRN: " << new_customer.get_crn() << "\n";
    std::cout << "To track your connection request, use the given CRN" << "\n";
    if (db.update_reason(new_customer.get_crn(), ""))
    {
        std::cout << "Connection request placed successfully!\n";
    }
    
    throw DatabaseError("Unable to update payment status!\n");
}

bool make_payment(Payment *&pay)
{
    unsigned int option{};
    std::cout << "Please pay Rs. 299 to place the connection request\n";
    std::cout << "Choose your preferred payment method: \n";
    std::cout << "1. Credit/Debit Card\n";
    std::cin >> option;

    switch (option)
    {
    case 1:
        pay = new Card;
        pay->get_payment_details();
        if (pay->make_payment())
        {
            return true;
        }
        else
        {
            std::cout << "Invalid card details" << std::endl;
            return false;
        }

    default:
        std::cout << "Invalid Option!";
        return false;
    }
}
